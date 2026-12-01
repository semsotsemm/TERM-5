#include "CFactory.h"
#include "OS_12.h"


extern volatile LONG g_componentCount;


CFactory::CFactory() : m_referenceCount(1)
{
    InterlockedIncrement(&g_componentCount);
}


CFactory::~CFactory()
{
    InterlockedDecrement(&g_componentCount);
}


HRESULT __stdcall CFactory::QueryInterface(REFIID riid, void** ppvObject)
{
    if (ppvObject == nullptr)
    {
        return E_POINTER;
    }

    if (riid == IID_IUnknown || riid == IID_IClassFactory)
    {
        *ppvObject = static_cast<IClassFactory*>(this);
        AddRef();
        return S_OK;
    }

    *ppvObject = nullptr;
    return E_NOINTERFACE;
}


ULONG __stdcall CFactory::AddRef()
{
    return InterlockedIncrement(&m_referenceCount);
}


ULONG __stdcall CFactory::Release()
{
    ULONG remainingReferences = InterlockedDecrement(&m_referenceCount);
    if (remainingReferences == 0)
    {
        delete this;
    }
    return remainingReferences;
}


HRESULT __stdcall CFactory::CreateInstance(IUnknown* pUnkOuter, REFIID riid, void** ppvObject)
{
    if (ppvObject == nullptr)
    {
        return E_POINTER;
    }
    *ppvObject = nullptr;

    if (pUnkOuter != nullptr)
    {
        return CLASS_E_NOAGGREGATION;
    }

    OS12* component = new (std::nothrow) OS12();
    if (component == nullptr)
    {
        return E_OUTOFMEMORY;
    }

    HRESULT result = component->QueryInterface(riid, ppvObject);
    component->Release();
    return result;
}


HRESULT __stdcall CFactory::LockServer(BOOL fLock)
{
    if (fLock)
    {
        InterlockedIncrement(&g_serverLockCount);
    }
    else
    {
        InterlockedDecrement(&g_serverLockCount);
    }
    return S_OK;
}