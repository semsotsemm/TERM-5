#include "CFactory.h"
#include "OS13.h"

CFactory::CFactory() : m_Ref(1) {}
CFactory::~CFactory() {}

STDMETHODIMP CFactory::QueryInterface(REFIID riid, void** ppv)
{
    if (!ppv) return E_POINTER;

    if (riid == IID_IUnknown || riid == IID_IClassFactory)
    {
        *ppv = static_cast<IClassFactory*>(this);
        AddRef();
        return S_OK;
    }

    *ppv = nullptr;
    return E_NOINTERFACE;
}

STDMETHODIMP_(ULONG) CFactory::AddRef()
{
    return InterlockedIncrement(&m_Ref);
}

STDMETHODIMP_(ULONG) CFactory::Release()
{
    ULONG rc = InterlockedDecrement(&m_Ref);
    if (rc == 0) delete this;
    return rc;
}

STDMETHODIMP CFactory::CreateInstance(IUnknown* pUnknownOuter, REFIID riid, void** ppv)
{
    if (pUnknownOuter != nullptr) return CLASS_E_NOAGGREGATION;

    OS13* pOS13 = new OS13();
    if (!pOS13) return E_OUTOFMEMORY;

    HRESULT hr = pOS13->QueryInterface(riid, ppv);
    pOS13->Release();
    return hr;
}

STDMETHODIMP CFactory::LockServer(BOOL bLock)
{
    if (bLock) InterlockedIncrement(&g_ServerLocks);
    else InterlockedDecrement(&g_ServerLocks);
    return S_OK;
}