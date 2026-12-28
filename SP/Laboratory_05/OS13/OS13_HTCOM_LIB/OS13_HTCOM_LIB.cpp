#include "HT.h"
#include <cstring>

namespace HT
{
    HTHANDLE::HTHANDLE() : Capacity(0), SecSnapshotInterval(0), MaxKeyLength(0), MaxPayloadLength(0), File(nullptr), FileMapping(nullptr), Addr(nullptr), lastsnaptime(0)
    {
        ZeroMemory(FileName, sizeof(FileName));
        ZeroMemory(LastErrorMessage, sizeof(LastErrorMessage));
    }

    HTHANDLE::HTHANDLE(int Capacity, int SecSnapshotInterval, int MaxKeyLength, int MaxPayloadLength, const char FileName[512]) : Capacity(Capacity), SecSnapshotInterval(SecSnapshotInterval), MaxKeyLength(MaxKeyLength), MaxPayloadLength(MaxPayloadLength), File(nullptr), FileMapping(nullptr), Addr(nullptr), lastsnaptime(0)
    {
        ZeroMemory(this->FileName, sizeof(this->FileName));
        if (FileName) strncpy_s(this->FileName, sizeof(this->FileName), FileName, _TRUNCATE);
        ZeroMemory(LastErrorMessage, sizeof(LastErrorMessage));
    }

    Element::Element() : key(nullptr), keylength(0), payload(nullptr), payloadlength(0) {
    }

    Element::Element(const void* key, int keylength) : key(key), keylength(keylength), payload(nullptr), payloadlength(0) {
    }

    Element::Element(const void* key, int keylength, const void* payload, int payloadlength) : key(key), keylength(keylength), payload(payload), payloadlength(payloadlength) {
    }

    Element::Element(Element* oldelement, const void* newpayload, int newpayloadlength) : key(oldelement ? oldelement->key : nullptr), keylength(oldelement ? oldelement->keylength : 0), payload(newpayload), payloadlength(newpayloadlength) {
    }

    namespace
    {
        IHT* g_pHT = nullptr;
        bool g_ComInitializedByLib = false;
        CRITICAL_SECTION g_ComCS;
        bool g_CSInit = false;

        void EnsureCS()
        {
            if (!g_CSInit)
            {
                InitializeCriticalSection(&g_ComCS);
                g_CSInit = true;
            }
        }

        IHT* GetInterface()
        {
            if (!g_pHT)
            {
                if (!Init()) return nullptr;
            }
            return g_pHT;
        }
    }

    BOOL Init()
    {
        EnsureCS();
        EnterCriticalSection(&g_ComCS);

        if (g_pHT != nullptr)
        {
            LeaveCriticalSection(&g_ComCS);
            return TRUE;
        }

        HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (SUCCEEDED(hr))
        {
            g_ComInitializedByLib = true;
        }
        else if (hr != RPC_E_CHANGED_MODE)
        {
            LeaveCriticalSection(&g_ComCS);
            return FALSE;
        }

        hr = CoCreateInstance(
            CLSID_OS13,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_IHT,
            reinterpret_cast<void**>(&g_pHT)
        );

        if (FAILED(hr) || !g_pHT)
        {
            g_pHT = nullptr;
            if (g_ComInitializedByLib)
            {
                CoUninitialize();
                g_ComInitializedByLib = false;
            }
            LeaveCriticalSection(&g_ComCS);
            return FALSE;
        }

        LeaveCriticalSection(&g_ComCS);
        return TRUE;
    }

    void Dispose()
    {
        EnsureCS();
        EnterCriticalSection(&g_ComCS);

        if (g_pHT != nullptr)
        {
            g_pHT->Release();
            g_pHT = nullptr;
        }

        if (g_ComInitializedByLib)
        {
            CoUninitialize();
            g_ComInitializedByLib = false;
        }

        LeaveCriticalSection(&g_ComCS);
    }

    HTHANDLE* Create(
        int Capacity,
        int SecSnapshotInterval,
        int MaxKeyLength,
        int MaxPayloadLength,
        const char FileName[512])
    {
        IHT* pHT = GetInterface();
        if (!pHT) return nullptr;

        HTHANDLE* result = nullptr;
        HRESULT hr = pHT->Create(Capacity, SecSnapshotInterval, MaxKeyLength, MaxPayloadLength, FileName, &result);
        return SUCCEEDED(hr) ? result : nullptr;
    }

    HTHANDLE* Open(const char FileName[512])
    {
        IHT* pHT = GetInterface();
        if (!pHT) return nullptr;

        HTHANDLE* result = nullptr;
        HRESULT hr = pHT->Open(FileName, &result);
        return SUCCEEDED(hr) ? result : nullptr;
    }

    HTHANDLE* OpenShared(const char FileName[512])
    {
        IHT* pHT = GetInterface();
        if (!pHT) return nullptr;

        HTHANDLE* result = nullptr;
        HRESULT hr = pHT->OpenShared(FileName, &result);
        return SUCCEEDED(hr) ? result : nullptr;
    }

    BOOL Snap(const HTHANDLE* hthandle)
    {
        IHT* pHT = GetInterface();
        if (!pHT) return FALSE;

        BOOL result = FALSE;
        HRESULT hr = pHT->Snap(hthandle, &result);
        return SUCCEEDED(hr) ? result : FALSE;
    }

    BOOL Close(const HTHANDLE* hthandle)
    {
        IHT* pHT = GetInterface();
        if (!pHT) return FALSE;

        BOOL result = FALSE;
        HRESULT hr = pHT->Close(hthandle, &result);
        return SUCCEEDED(hr) ? result : FALSE;
    }

    BOOL Stop(const HTHANDLE* hthandle)
    {
        IHT* pHT = GetInterface();
        if (!pHT) return FALSE;

        BOOL result = FALSE;
        HRESULT hr = pHT->Stop(hthandle, &result);
        return SUCCEEDED(hr) ? result : FALSE;
    }

    BOOL IsStopped(const HTHANDLE* hthandle)
    {
        IHT* pHT = GetInterface();
        if (!pHT) return TRUE;

        BOOL result = TRUE;
        HRESULT hr = pHT->IsStopped(hthandle, &result);
        return SUCCEEDED(hr) ? result : TRUE;
    }

    BOOL Insert(const HTHANDLE* hthandle, const Element* element)
    {
        IHT* pHT = GetInterface();
        if (!pHT) return FALSE;

        BOOL result = FALSE;
        HRESULT hr = pHT->Insert(hthandle, element, &result);
        return SUCCEEDED(hr) ? result : FALSE;
    }

    BOOL Delete(const HTHANDLE* hthandle, const Element* element)
    {
        IHT* pHT = GetInterface();
        if (!pHT) return FALSE;

        BOOL result = FALSE;
        HRESULT hr = pHT->Delete(hthandle, element, &result);
        return SUCCEEDED(hr) ? result : FALSE;
    }

    Element* Get(const HTHANDLE* hthandle, const Element* element)
    {
        IHT* pHT = GetInterface();
        if (!pHT) return nullptr;

        Element* result = nullptr;
        HRESULT hr = pHT->Get(hthandle, element, &result);
        return SUCCEEDED(hr) ? result : nullptr;
    }

    BOOL Update(
        const HTHANDLE* hthandle,
        const Element* oldelement,
        const void* newpayload,
        int newpayloadlength)
    {
        IHT* pHT = GetInterface();
        if (!pHT) return FALSE;

        BOOL result = FALSE;
        HRESULT hr = pHT->Update(hthandle, oldelement, newpayload, newpayloadlength, &result);
        return SUCCEEDED(hr) ? result : FALSE;
    }

    char* GetLastError(HTHANDLE* ht)
    {
        IHT* pHT = GetInterface();
        if (!pHT) return nullptr;

        char* result = nullptr;
        HRESULT hr = pHT->GetLastError(ht, &result);
        return SUCCEEDED(hr) ? result : nullptr;
    }

    void print(const Element* element)
    {
        IHT* pHT = GetInterface();
        if (!pHT) return;

        pHT->Print(element);
    }
}   