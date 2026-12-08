#include "HT.h"
#include <cstdio>
#include <cstring>
#include <iostream>
#include <unordered_map>

namespace HT
{
    HTHANDLE::HTHANDLE()
        : Capacity(0), SecSnapshotInterval(0), MaxKeyLength(0), MaxPayloadLength(0),
        File(nullptr), FileMapping(nullptr), Addr(nullptr), lastsnaptime(0)
    {
        ZeroMemory(FileName, sizeof(FileName));
        ZeroMemory(LastErrorMessage, sizeof(LastErrorMessage));
    }

    HTHANDLE::HTHANDLE(int Capacity, int SecSnapshotInterval, int MaxKeyLength, int MaxPayloadLength, const char FileName[512])
        : Capacity(Capacity), SecSnapshotInterval(SecSnapshotInterval),
        MaxKeyLength(MaxKeyLength), MaxPayloadLength(MaxPayloadLength),
        File(nullptr), FileMapping(nullptr), Addr(nullptr), lastsnaptime(0)
    {
        ZeroMemory(this->FileName, sizeof(this->FileName));
        if (FileName) strncpy_s(this->FileName, sizeof(this->FileName), FileName, _TRUNCATE);
        ZeroMemory(LastErrorMessage, sizeof(LastErrorMessage));
    }

    Element::Element()
        : key(nullptr), keylength(0), payload(nullptr), payloadlength(0) {
    }

    Element::Element(const void* key, int keylength)
        : key(key), keylength(keylength), payload(nullptr), payloadlength(0) {
    }

    Element::Element(const void* key, int keylength, const void* payload, int payloadlength)
        : key(key), keylength(keylength), payload(payload), payloadlength(payloadlength) {
    }

    Element::Element(Element* oldelement, const void* newpayload, int newpayloadlength)
        : key(oldelement ? oldelement->key : nullptr),
        keylength(oldelement ? oldelement->keylength : 0),
        payload(newpayload), payloadlength(newpayloadlength) {
    }
}

namespace HTInternal
{
    struct HTHeader
    {
        int           Capacity;
        int           SecSnapshotInterval;
        int           MaxKeyLength;
        int           MaxPayloadLength;
        time_t        lastsnaptime;
        volatile LONG isActive; // 1 - активно, 0 - остановлено через STOP
    };

    enum SlotState : int
    {
        SLOT_EMPTY = 0,
        SLOT_OCCUPIED = 1,
        SLOT_DELETED = 2
    };

    struct SlotHeader
    {
        int state;
        int keyLength;
        int payloadLength;
    };

    struct RuntimeContext
    {
        HANDLE hMutex = nullptr;
        HANDLE hStopEvent = nullptr;
        HANDLE hSnapThread = nullptr;
        bool   isHost = false;
    };

    static CRITICAL_SECTION g_CtxCS;
    static bool g_CtxCSInit = false;
    static std::unordered_map<const HT::HTHANDLE*, RuntimeContext> g_Contexts;

    static void EnsureCS()
    {
        if (!g_CtxCSInit)
        {
            InitializeCriticalSection(&g_CtxCS);
            g_CtxCSInit = true;
        }
    }

    static RuntimeContext GetContext(const HT::HTHANDLE* ht)
    {
        EnsureCS();
        EnterCriticalSection(&g_CtxCS);
        RuntimeContext ctx{};
        auto it = g_Contexts.find(ht);
        if (it != g_Contexts.end()) ctx = it->second;
        LeaveCriticalSection(&g_CtxCS);
        return ctx;
    }

    static void SetError(const HT::HTHANDLE* ht, const char* msg)
    {
        if (!ht) return;
        strncpy_s(const_cast<HT::HTHANDLE*>(ht)->LastErrorMessage, 512, msg, _TRUNCATE);
    }

    static size_t HashKey(const void* key, int keyLen)
    {
        const BYTE* data = static_cast<const BYTE*>(key);
        size_t hash = 1469598103934665603ULL;
        for (int i = 0; i < keyLen; ++i)
        {
            hash ^= data[i];
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    static void BuildKernelNames(const char* fileName, char* mapName, char* mtxName, char* stopName, size_t bufSize)
    {
        char fullPath[MAX_PATH] = { 0 };
        if (GetFullPathNameA(fileName, MAX_PATH, fullPath, nullptr) == 0)
            strncpy_s(fullPath, MAX_PATH, fileName, _TRUNCATE);

        for (char* p = fullPath; *p; ++p)
            if (*p >= 'A' && *p <= 'Z') *p = *p - 'A' + 'a';

        size_t h = HashKey(fullPath, static_cast<int>(strlen(fullPath)));
        sprintf_s(mapName, bufSize, "Local\\HT_MAP_%016llX", static_cast<unsigned long long>(h));
        sprintf_s(mtxName, bufSize, "Local\\HT_MTX_%016llX", static_cast<unsigned long long>(h));
        sprintf_s(stopName, bufSize, "Local\\HT_STOP_%016llX", static_cast<unsigned long long>(h));
    }

    static size_t GetSlotSize(const HT::HTHANDLE* ht)
    {
        return sizeof(SlotHeader) + static_cast<size_t>(ht->MaxKeyLength) + static_cast<size_t>(ht->MaxPayloadLength);
    }

    static BYTE* GetSlotPtr(const HT::HTHANDLE* ht, int index)
    {
        BYTE* base = static_cast<BYTE*>(ht->Addr) + sizeof(HTHeader);
        return base + static_cast<size_t>(index) * GetSlotSize(ht);
    }

    static bool KeysEqual(const SlotHeader* slot, const BYTE* slotKey, const void* key, int keyLen)
    {
        return slot->keyLength == keyLen && memcmp(slotKey, key, keyLen) == 0;
    }

    static DWORD WINAPI SnapshotThreadProc(LPVOID lpParam)
    {
        HT::HTHANDLE* ht = static_cast<HT::HTHANDLE*>(lpParam);
        RuntimeContext ctx = GetContext(ht);
        if (!ctx.hStopEvent || ht->SecSnapshotInterval <= 0) return 0;

        DWORD intervalMs = static_cast<DWORD>(ht->SecSnapshotInterval) * 1000;
        while (WaitForSingleObject(ctx.hStopEvent, intervalMs) == WAIT_TIMEOUT)
        {
            Snap(ht);
        }
        return 0;
    }

    static bool InitRuntimeContext(HT::HTHANDLE* ht, const char* mtxName, const char* stopName, bool isHost, bool startSnapThread)
    {
        EnsureCS();
        RuntimeContext ctx{};
        ctx.isHost = isHost;
        ctx.hMutex = CreateMutexA(nullptr, FALSE, mtxName);
        ctx.hStopEvent = CreateEventA(nullptr, TRUE, FALSE, stopName);
        if (!ctx.hMutex || !ctx.hStopEvent)
        {
            if (ctx.hMutex) CloseHandle(ctx.hMutex);
            if (ctx.hStopEvent) CloseHandle(ctx.hStopEvent);
            return false;
        }

        if (isHost) ResetEvent(ctx.hStopEvent);

        EnterCriticalSection(&g_CtxCS);
        g_Contexts[ht] = ctx;
        LeaveCriticalSection(&g_CtxCS);

        if (isHost && startSnapThread && ht->SecSnapshotInterval > 0)
        {
            HANDLE hThread = CreateThread(nullptr, 0, SnapshotThreadProc, ht, 0, nullptr);
            EnterCriticalSection(&g_CtxCS);
            g_Contexts[ht].hSnapThread = hThread;
            LeaveCriticalSection(&g_CtxCS);
        }
        return true;
    }

    HT::HTHANDLE* Create(int Capacity, int SecSnapshotInterval, int MaxKeyLength, int MaxPayloadLength, const char FileName[512])
    {
        if (Capacity <= 0 || MaxKeyLength <= 0 || MaxPayloadLength <= 0 || !FileName || FileName[0] == '\0')
            return nullptr;

        HANDLE hFile = CreateFileA(
            FileName, GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr
        );
        if (hFile == INVALID_HANDLE_VALUE) return nullptr;

        size_t slotSize = sizeof(SlotHeader) + static_cast<size_t>(MaxKeyLength) + static_cast<size_t>(MaxPayloadLength);
        ULONGLONG totalSize = sizeof(HTHeader) + static_cast<ULONGLONG>(Capacity) * slotSize;

        DWORD sizeHigh = static_cast<DWORD>((totalSize >> 32) & 0xFFFFFFFF);
        DWORD sizeLow = static_cast<DWORD>(totalSize & 0xFFFFFFFF);

        HANDLE hMap = CreateFileMappingA(hFile, nullptr, PAGE_READWRITE, sizeHigh, sizeLow, nullptr);
        if (!hMap) { CloseHandle(hFile); return nullptr; }

        LPVOID addr = MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 0);
        if (!addr) { CloseHandle(hMap); CloseHandle(hFile); return nullptr; }

        ZeroMemory(addr, static_cast<size_t>(totalSize));

        HTHeader* header = static_cast<HTHeader*>(addr);
        header->Capacity = Capacity;
        header->SecSnapshotInterval = SecSnapshotInterval;
        header->MaxKeyLength = MaxKeyLength;
        header->MaxPayloadLength = MaxPayloadLength;
        header->lastsnaptime = time(nullptr);
        header->isActive = 1;

        HT::HTHANDLE* ht = new HT::HTHANDLE(Capacity, SecSnapshotInterval, MaxKeyLength, MaxPayloadLength, FileName);
        ht->File = hFile;
        ht->FileMapping = hMap;
        ht->Addr = addr;
        ht->lastsnaptime = header->lastsnaptime;

        if (!InitRuntimeContext(ht, nullptr, nullptr, true, false))
        {
            UnmapViewOfFile(addr);
            CloseHandle(hMap);
            CloseHandle(hFile);
            delete ht;
            return nullptr;
        }
        return ht;
    }

    HT::HTHANDLE* Open(const char FileName[512])
    {
        if (!FileName || FileName[0] == '\0') return nullptr;

        char mapName[128], mtxName[128], stopName[128];
        BuildKernelNames(FileName, mapName, mtxName, stopName, sizeof(mapName));

        HANDLE hFile = CreateFileA(
            FileName, GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr
        );
        if (hFile == INVALID_HANDLE_VALUE) return nullptr;

        HANDLE hMap = CreateFileMappingA(hFile, nullptr, PAGE_READWRITE, 0, 0, mapName);
        if (!hMap) { CloseHandle(hFile); return nullptr; }

        LPVOID addr = MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 0);
        if (!addr) { CloseHandle(hMap); CloseHandle(hFile); return nullptr; }

        HTHeader* header = static_cast<HTHeader*>(addr);
        if (header->Capacity <= 0 || header->MaxKeyLength <= 0 || header->MaxPayloadLength <= 0)
        {
            UnmapViewOfFile(addr);
            CloseHandle(hMap);
            CloseHandle(hFile);
            return nullptr;
        }

        InterlockedExchange(&header->isActive, 1);

        HT::HTHANDLE* ht = new HT::HTHANDLE(
            header->Capacity, header->SecSnapshotInterval,
            header->MaxKeyLength, header->MaxPayloadLength, FileName
        );
        ht->File = hFile;
        ht->FileMapping = hMap;
        ht->Addr = addr;
        ht->lastsnaptime = header->lastsnaptime;

        if (!InitRuntimeContext(ht, mtxName, stopName, true, true))
        {
            UnmapViewOfFile(addr);
            CloseHandle(hMap);
            CloseHandle(hFile);
            delete ht;
            return nullptr;
        }
        return ht;
    }

    HT::HTHANDLE* OpenShared(const char FileName[512])
    {
        if (!FileName || FileName[0] == '\0') return nullptr;

        char mapName[128], mtxName[128], stopName[128];
        BuildKernelNames(FileName, mapName, mtxName, stopName, sizeof(mapName));

        HANDLE hMap = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, mapName);
        if (!hMap) return nullptr;

        LPVOID addr = MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 0);
        if (!addr) { CloseHandle(hMap); return nullptr; }

        HTHeader* header = static_cast<HTHeader*>(addr);
        if (header->isActive == 0 || header->Capacity <= 0)
        {
            UnmapViewOfFile(addr);
            CloseHandle(hMap);
            return nullptr;
        }

        HT::HTHANDLE* ht = new HT::HTHANDLE(
            header->Capacity, header->SecSnapshotInterval,
            header->MaxKeyLength, header->MaxPayloadLength, FileName
        );
        ht->File = nullptr;
        ht->FileMapping = hMap;
        ht->Addr = addr;
        ht->lastsnaptime = header->lastsnaptime;

        if (!InitRuntimeContext(ht, mtxName, stopName, false, false))
        {
            UnmapViewOfFile(addr);
            CloseHandle(hMap);
            delete ht;
            return nullptr;
        }
        return ht;
    }

    BOOL Stop(const HT::HTHANDLE* hthandle)
    {
        if (!hthandle || !hthandle->Addr) return FALSE;

        RuntimeContext ctx = GetContext(hthandle);
        if (ctx.hMutex) WaitForSingleObject(ctx.hMutex, INFINITE);

        HTHeader* header = static_cast<HTHeader*>(hthandle->Addr);
        InterlockedExchange(&header->isActive, 0);

        if (ctx.hStopEvent) SetEvent(ctx.hStopEvent);
        if (ctx.hMutex) ReleaseMutex(ctx.hMutex);
        return TRUE;
    }

    BOOL IsStopped(const HT::HTHANDLE* hthandle)
    {
        if (!hthandle || !hthandle->Addr) return TRUE;
        HTHeader* header = static_cast<HTHeader*>(hthandle->Addr);
        return (header->isActive == 0) ? TRUE : FALSE;
    }

    BOOL Snap(const HT::HTHANDLE* hthandle)
    {
        if (!hthandle || !hthandle->Addr) return FALSE;

        RuntimeContext ctx = GetContext(hthandle);
        if (ctx.hMutex) WaitForSingleObject(ctx.hMutex, INFINITE);

        BOOL ok = FlushViewOfFile(hthandle->Addr, 0);
        if (ok)
        {
            time_t now = time(nullptr);
            const_cast<HT::HTHANDLE*>(hthandle)->lastsnaptime = now;
            static_cast<HTHeader*>(hthandle->Addr)->lastsnaptime = now;
        }
        else
        {
            SetError(hthandle, "Snap failed: FlushViewOfFile error");
        }

        if (ctx.hMutex) ReleaseMutex(ctx.hMutex);
        return ok;
    }

    BOOL Close(const HT::HTHANDLE* hthandle)
    {
        if (!hthandle) return FALSE;

        RuntimeContext ctx{};
        EnsureCS();
        EnterCriticalSection(&g_CtxCS);
        auto it = g_Contexts.find(hthandle);
        if (it != g_Contexts.end())
        {
            ctx = it->second;
            g_Contexts.erase(it);
        }
        LeaveCriticalSection(&g_CtxCS);

        if (ctx.isHost)
        {
            if (ctx.hStopEvent) SetEvent(ctx.hStopEvent);
            if (ctx.hSnapThread)
            {
                WaitForSingleObject(ctx.hSnapThread, INFINITE);
                CloseHandle(ctx.hSnapThread);
            }
        }

        if (ctx.hMutex) WaitForSingleObject(ctx.hMutex, INFINITE);

        BOOL ok = TRUE;
        if (ctx.isHost && hthandle->Addr)
        {
            InterlockedExchange(&static_cast<HTHeader*>(hthandle->Addr)->isActive, 0);
            ok &= FlushViewOfFile(hthandle->Addr, 0);
        }

        if (hthandle->Addr) ok &= UnmapViewOfFile(hthandle->Addr);
        if (hthandle->FileMapping) ok &= CloseHandle(hthandle->FileMapping);
        if (ctx.isHost && hthandle->File) ok &= CloseHandle(hthandle->File);

        if (ctx.hMutex)
        {
            ReleaseMutex(ctx.hMutex);
            CloseHandle(ctx.hMutex);
        }
        if (ctx.hStopEvent) CloseHandle(ctx.hStopEvent);

        delete hthandle;
        return ok ? TRUE : FALSE;
    }

    static bool CheckActive(const HT::HTHANDLE* ht)
    {
        HTHeader* header = static_cast<HTHeader*>(ht->Addr);
        if (header->isActive == 0)
        {
            SetError(ht, "Operation denied: HT-storage is stopped");
            return false;
        }
        return true;
    }

    static int FindSlotIndex(const HT::HTHANDLE* ht, const void* key, int keyLen)
    {
        size_t startIdx = HashKey(key, keyLen) % ht->Capacity;
        for (int i = 0; i < ht->Capacity; ++i)
        {
            int idx = static_cast<int>((startIdx + i) % ht->Capacity);
            BYTE* slotPtr = GetSlotPtr(ht, idx);
            SlotHeader* slot = reinterpret_cast<SlotHeader*>(slotPtr);
            BYTE* keyPtr = slotPtr + sizeof(SlotHeader);

            if (slot->state == SLOT_EMPTY) return -1;
            if (slot->state == SLOT_OCCUPIED && KeysEqual(slot, keyPtr, key, keyLen))
                return idx;
        }
        return -1;
    }

    BOOL Insert(const HT::HTHANDLE* hthandle, const HT::Element* element)
    {
        if (!hthandle || !hthandle->Addr || !element || !element->key)
        {
            SetError(hthandle, "Insert failed: invalid arguments");
            return FALSE;
        }
        if (element->keylength <= 0 || element->keylength > hthandle->MaxKeyLength ||
            element->payloadlength < 0 || element->payloadlength > hthandle->MaxPayloadLength)
        {
            SetError(hthandle, "Insert failed: key or payload length out of bounds");
            return FALSE;
        }

        RuntimeContext ctx = GetContext(hthandle);
        if (ctx.hMutex) WaitForSingleObject(ctx.hMutex, INFINITE);

        if (!CheckActive(hthandle)) { if (ctx.hMutex) ReleaseMutex(ctx.hMutex); return FALSE; }

        size_t startIdx = HashKey(element->key, element->keylength) % hthandle->Capacity;
        int firstDeleted = -1, targetIdx = -1;

        for (int i = 0; i < hthandle->Capacity; ++i)
        {
            int idx = static_cast<int>((startIdx + i) % hthandle->Capacity);
            BYTE* slotPtr = GetSlotPtr(hthandle, idx);
            SlotHeader* slot = reinterpret_cast<SlotHeader*>(slotPtr);
            BYTE* keyPtr = slotPtr + sizeof(SlotHeader);

            if (slot->state == SLOT_OCCUPIED)
            {
                if (KeysEqual(slot, keyPtr, element->key, element->keylength))
                {
                    SetError(hthandle, "Insert failed: duplicate key");
                    if (ctx.hMutex) ReleaseMutex(ctx.hMutex);
                    return FALSE;
                }
            }
            else if (slot->state == SLOT_DELETED)
            {
                if (firstDeleted == -1) firstDeleted = idx;
            }
            else
            {
                targetIdx = (firstDeleted != -1) ? firstDeleted : idx;
                break;
            }
        }

        if (targetIdx == -1 && firstDeleted != -1) targetIdx = firstDeleted;
        if (targetIdx == -1)
        {
            SetError(hthandle, "Insert failed: storage is full");
            if (ctx.hMutex) ReleaseMutex(ctx.hMutex);
            return FALSE;
        }

        BYTE* slotPtr = GetSlotPtr(hthandle, targetIdx);
        SlotHeader* slot = reinterpret_cast<SlotHeader*>(slotPtr);
        BYTE* keyPtr = slotPtr + sizeof(SlotHeader);
        BYTE* payloadPtr = keyPtr + hthandle->MaxKeyLength;

        slot->state = SLOT_OCCUPIED;
        slot->keyLength = element->keylength;
        slot->payloadLength = element->payloadlength;
        memcpy(keyPtr, element->key, element->keylength);
        if (element->payload && element->payloadlength > 0)
            memcpy(payloadPtr, element->payload, element->payloadlength);

        if (ctx.hMutex) ReleaseMutex(ctx.hMutex);
        return TRUE;
    }

    HT::Element* Get(const HT::HTHANDLE* hthandle, const HT::Element* element)
    {
        if (!hthandle || !hthandle->Addr || !element || !element->key || element->keylength <= 0)
        {
            SetError(hthandle, "Get failed: invalid arguments");
            return nullptr;
        }

        RuntimeContext ctx = GetContext(hthandle);
        if (ctx.hMutex) WaitForSingleObject(ctx.hMutex, INFINITE);

        if (!CheckActive(hthandle)) 
        {
            if (ctx.hMutex)
            {
                ReleaseMutex(ctx.hMutex); return nullptr;
            }
        }

        int idx = FindSlotIndex(hthandle, element->key, element->keylength);
        if (idx == -1)
        {
            SetError(hthandle, "Get failed: key not found");
            if (ctx.hMutex)
            {
                ReleaseMutex(ctx.hMutex);
            }
            return nullptr;
        }

        BYTE* slotPtr = GetSlotPtr(hthandle, idx);
        SlotHeader* slot = reinterpret_cast<SlotHeader*>(slotPtr);
        BYTE* keyPtr = slotPtr + sizeof(SlotHeader);
        BYTE* payloadPtr = keyPtr + hthandle->MaxKeyLength;

        char* keyCopy = new char[slot->keyLength];
        memcpy(keyCopy, keyPtr, slot->keyLength);

        char* payloadCopy = nullptr;
        if (slot->payloadLength > 0)
        {
            payloadCopy = new char[slot->payloadLength];
            memcpy(payloadCopy, payloadPtr, slot->payloadLength);
        }

        HT::Element* result = new HT::Element(keyCopy, slot->keyLength, payloadCopy, slot->payloadLength);
        if (ctx.hMutex)
        {
            ReleaseMutex(ctx.hMutex);
        }
        return result;
    }

    BOOL Update(const HT::HTHANDLE* hthandle, const HT::Element* oldelement, const void* newpayload, int newpayloadlength)
    {
        if (!hthandle || !hthandle->Addr || !oldelement || !oldelement->key ||
            newpayloadlength < 0 || newpayloadlength > hthandle->MaxPayloadLength)
        {
            SetError(hthandle, "Update failed: invalid arguments");
            return FALSE;
        }

        RuntimeContext ctx = GetContext(hthandle);
        if (ctx.hMutex) WaitForSingleObject(ctx.hMutex, INFINITE);

        if (!CheckActive(hthandle)) { if (ctx.hMutex) ReleaseMutex(ctx.hMutex); return FALSE; }

        int idx = FindSlotIndex(hthandle, oldelement->key, oldelement->keylength);
        if (idx == -1)
        {
            SetError(hthandle, "Update failed: key not found");
            if (ctx.hMutex) ReleaseMutex(ctx.hMutex);
            return FALSE;
        }

        BYTE* slotPtr = GetSlotPtr(hthandle, idx);
        SlotHeader* slot = reinterpret_cast<SlotHeader*>(slotPtr);
        BYTE* payloadPtr = slotPtr + sizeof(SlotHeader) + hthandle->MaxKeyLength;

        slot->payloadLength = newpayloadlength;
        ZeroMemory(payloadPtr, hthandle->MaxPayloadLength);
        if (newpayload && newpayloadlength > 0)
            memcpy(payloadPtr, newpayload, newpayloadlength);

        if (ctx.hMutex) ReleaseMutex(ctx.hMutex);
        return TRUE;
    }

    BOOL Delete(const HT::HTHANDLE* hthandle, const HT::Element* element)
    {
        if (!hthandle || !hthandle->Addr || !element || !element->key)
        {
            SetError(hthandle, "Delete failed: invalid arguments");
            return FALSE;
        }

        RuntimeContext ctx = GetContext(hthandle);
        if (ctx.hMutex) WaitForSingleObject(ctx.hMutex, INFINITE);

        if (!CheckActive(hthandle)) { if (ctx.hMutex) ReleaseMutex(ctx.hMutex); return FALSE; }

        int idx = FindSlotIndex(hthandle, element->key, element->keylength);
        if (idx == -1)
        {
            SetError(hthandle, "Delete failed: key not found");
            if (ctx.hMutex) ReleaseMutex(ctx.hMutex);
            return FALSE;
        }

        BYTE* slotPtr = GetSlotPtr(hthandle, idx);
        SlotHeader* slot = reinterpret_cast<SlotHeader*>(slotPtr);
        slot->state = SLOT_DELETED;
        slot->keyLength = 0;
        slot->payloadLength = 0;

        if (ctx.hMutex) ReleaseMutex(ctx.hMutex);
        return TRUE;
    }

    char* GetLastError(HT::HTHANDLE* ht)
    {
        return ht ? ht->LastErrorMessage : nullptr;
    }

    void Print(const HT::Element* element)
    {
        if (!element) return;
        std::cout << "Key (" << element->keylength << "): ";
        if (element->key) std::cout.write(static_cast<const char*>(element->key), element->keylength);
        std::cout << " | Payload (" << element->payloadlength << "): ";
        if (element->payload) std::cout.write(static_cast<const char*>(element->payload), element->payloadlength);
        std::cout << std::endl;
    }
}