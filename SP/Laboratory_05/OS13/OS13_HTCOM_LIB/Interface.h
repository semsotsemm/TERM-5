#pragma once
#include <Windows.h>
#include <objbase.h>
#include <ctime>

// {A1B2C3D4-1111-4222-8333-1234567890AB}
static const GUID CLSID_OS13 =
{ 0xa1b2c3d4, 0x1111, 0x4222,{ 0x83, 0x33, 0x12, 0x34, 0x56, 0x78, 0x90, 0xab } };

// {B2C3D4E5-2222-4333-9444-2345678901BC}
static const GUID IID_IHT =
{ 0xb2c3d4e5, 0x2222, 0x4333,{ 0x94, 0x44, 0x23, 0x45, 0x67, 0x89, 0x01, 0xbc } };

namespace HT
{
    struct HTHANDLE
    {
        HTHANDLE();
        HTHANDLE(int Capacity, int SecSnapshotInterval, int MaxKeyLength, int MaxPayloadLength, const char FileName[512]);
        int     Capacity;
        int     SecSnapshotInterval;
        int     MaxKeyLength;
        int     MaxPayloadLength;
        char    FileName[512];
        HANDLE  File;
        HANDLE  FileMapping;
        LPVOID  Addr;
        char    LastErrorMessage[512];
        time_t  lastsnaptime;
    };

    struct Element
    {
        Element();
        Element(const void* key, int keylength);
        Element(const void* key, int keylength, const void* payload, int payloadlength);
        Element(Element* oldelement, const void* newpayload, int newpayloadlength);
        const void* key;
        int         keylength;
        const void* payload;
        int         payloadlength;
    };
}

interface IHT : public IUnknown
{
    STDMETHOD(Create)(
        int Capacity,
        int SecSnapshotInterval,
        int MaxKeyLength,
        int MaxPayloadLength,
        const char FileName[512],
        HT::HTHANDLE * *result
    ) PURE;

    STDMETHOD(Open)(
        const char FileName[512],
        HT::HTHANDLE** result
    ) PURE;

    STDMETHOD(Snap)(
        const HT::HTHANDLE* hthandle,
        BOOL* result
    ) PURE;

    STDMETHOD(Close)(
        const HT::HTHANDLE* hthandle,
        BOOL* result
    ) PURE;

    STDMETHOD(Insert)(
        const HT::HTHANDLE* hthandle,
        const HT::Element* element,
        BOOL* result
    ) PURE;

    STDMETHOD(Delete)(
        const HT::HTHANDLE* hthandle,
        const HT::Element* element,
        BOOL* result
    ) PURE;

    STDMETHOD(Get)(
        const HT::HTHANDLE* hthandle,
        const HT::Element* element,
        HT::Element** result
    ) PURE;

    STDMETHOD(Update)(
        const HT::HTHANDLE* hthandle,
        const HT::Element* oldelement,
        const void* newpayload,
        int newpayloadlength,
        BOOL* result
    ) PURE;

    STDMETHOD(GetLastError)(
        HT::HTHANDLE* ht,
        char** result
    ) PURE;

    STDMETHOD(Print)(
        const HT::Element* element
    ) PURE;

    STDMETHOD(OpenShared)(
        const char FileName[512],
        HT::HTHANDLE** result
    ) PURE;

    STDMETHOD(Stop)(
        const HT::HTHANDLE* hthandle,
        BOOL* result
    ) PURE;

    STDMETHOD(IsStopped)(
        const HT::HTHANDLE* hthandle,
        BOOL* result
    ) PURE;
};