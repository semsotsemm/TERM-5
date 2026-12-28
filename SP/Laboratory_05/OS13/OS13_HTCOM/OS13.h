#pragma once
#include "Interface.h"

extern long g_Components;

class OS13 : public IHT
{
public:
    OS13();
    ~OS13();

    // IUnknown
    STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override;
    STDMETHOD_(ULONG, AddRef)() override;
    STDMETHOD_(ULONG, Release)() override;

    // IHT
    STDMETHOD(Create)(int Capacity, int SecSnapshotInterval, int MaxKeyLength, int MaxPayloadLength, const char FileName[512], HT::HTHANDLE** result) override;
    STDMETHOD(Open)(const char FileName[512], HT::HTHANDLE** result) override;
    STDMETHOD(Snap)(const HT::HTHANDLE* hthandle, BOOL* result) override;
    STDMETHOD(Close)(const HT::HTHANDLE* hthandle, BOOL* result) override;
    STDMETHOD(Insert)(const HT::HTHANDLE* hthandle, const HT::Element* element, BOOL* result) override;
    STDMETHOD(Delete)(const HT::HTHANDLE* hthandle, const HT::Element* element, BOOL* result) override;
    STDMETHOD(Get)(const HT::HTHANDLE* hthandle, const HT::Element* element, HT::Element** result) override;
    STDMETHOD(Update)(const HT::HTHANDLE* hthandle, const HT::Element* oldelement, const void* newpayload, int newpayloadlength, BOOL* result) override;
    STDMETHOD(GetLastError)(HT::HTHANDLE* ht, char** result) override;
    STDMETHOD(Print)(const HT::Element* element) override;
    STDMETHOD(OpenShared)(const char FileName[512], HT::HTHANDLE** result) override;
    STDMETHOD(Stop)(const HT::HTHANDLE* hthandle, BOOL* result) override;
    STDMETHOD(IsStopped)(const HT::HTHANDLE* hthandle, BOOL* result) override;

private:
    volatile ULONG m_Ref;
};