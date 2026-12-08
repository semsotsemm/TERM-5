#include "OS13.h"
#include "HT.h"

OS13::OS13() : m_Ref(1)
{
    InterlockedIncrement(&g_Components);
}

OS13::~OS13()
{
    InterlockedDecrement(&g_Components);
}

STDMETHODIMP OS13::QueryInterface(REFIID riid, void** ppv)
{
    if (!ppv) return E_POINTER;

    if (riid == IID_IUnknown || riid == IID_IHT)
    {
        *ppv = static_cast<IHT*>(this);
        AddRef();
        return S_OK;
    }

    *ppv = nullptr;
    return E_NOINTERFACE;
}

STDMETHODIMP_(ULONG) OS13::AddRef()
{
    return InterlockedIncrement(&m_Ref);
}

STDMETHODIMP_(ULONG) OS13::Release()
{
    ULONG rc = InterlockedDecrement(&m_Ref);
    if (rc == 0) delete this;
    return rc;
}

STDMETHODIMP OS13::Create(int Capacity, int SecSnapshotInterval, int MaxKeyLength, int MaxPayloadLength, const char FileName[512], HT::HTHANDLE** result)
{
    if (!result) return E_POINTER;
    *result = HTInternal::Create(Capacity, SecSnapshotInterval, MaxKeyLength, MaxPayloadLength, FileName);
    return (*result != nullptr) ? S_OK : E_FAIL;
}

STDMETHODIMP OS13::Open(const char FileName[512], HT::HTHANDLE** result)
{
    if (!result) return E_POINTER;
    *result = HTInternal::Open(FileName);
    return (*result != nullptr) ? S_OK : E_FAIL;
}

STDMETHODIMP OS13::Snap(const HT::HTHANDLE* hthandle, BOOL* result)
{
    if (!result) return E_POINTER;
    *result = HTInternal::Snap(hthandle);
    return S_OK;
}

STDMETHODIMP OS13::Close(const HT::HTHANDLE* hthandle, BOOL* result)
{
    if (!result) return E_POINTER;
    *result = HTInternal::Close(hthandle);
    return S_OK;
}

STDMETHODIMP OS13::Insert(const HT::HTHANDLE* hthandle, const HT::Element* element, BOOL* result)
{
    if (!result) return E_POINTER;
    *result = HTInternal::Insert(hthandle, element);
    return S_OK;
}

STDMETHODIMP OS13::Delete(const HT::HTHANDLE* hthandle, const HT::Element* element, BOOL* result)
{
    if (!result) return E_POINTER;
    *result = HTInternal::Delete(hthandle, element);
    return S_OK;
}

STDMETHODIMP OS13::Get(const HT::HTHANDLE* hthandle, const HT::Element* element, HT::Element** result)
{
    if (!result) return E_POINTER;
    *result = HTInternal::Get(hthandle, element);
    return S_OK;
}

STDMETHODIMP OS13::Update(const HT::HTHANDLE* hthandle, const HT::Element* oldelement, const void* newpayload, int newpayloadlength, BOOL* result)
{
    if (!result) return E_POINTER;
    *result = HTInternal::Update(hthandle, oldelement, newpayload, newpayloadlength);
    return S_OK;
}

STDMETHODIMP OS13::GetLastError(HT::HTHANDLE* ht, char** result)
{
    if (!result) return E_POINTER;
    *result = HTInternal::GetLastError(ht);
    return S_OK;
}

STDMETHODIMP OS13::Print(const HT::Element* element)
{
    HTInternal::Print(element);
    return S_OK;
}

STDMETHODIMP OS13::OpenShared(const char FileName[512], HT::HTHANDLE** result)
{
    if (!result) return E_POINTER;
    *result = HTInternal::OpenShared(FileName);
    return (*result != nullptr) ? S_OK : E_FAIL;
}

STDMETHODIMP OS13::Stop(const HT::HTHANDLE* hthandle, BOOL* result)
{
    if (!result) return E_POINTER;
    *result = HTInternal::Stop(hthandle);
    return S_OK;
}

STDMETHODIMP OS13::IsStopped(const HT::HTHANDLE* hthandle, BOOL* result)
{
    if (!result) return E_POINTER;
    *result = HTInternal::IsStopped(hthandle);
    return S_OK;
}