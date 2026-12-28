#include "OS_12.h"


extern volatile LONG g_componentCount;


OS12::OS12() : m_referenceCount(1)
{
    InterlockedIncrement(&g_componentCount);
}


OS12::~OS12()
{
    InterlockedDecrement(&g_componentCount);
}


HRESULT __stdcall OS12::QueryInterface(REFIID riid, void** ppvObject)
{
    if (ppvObject == nullptr)
    {
        return E_POINTER;
    }

    if (riid == IID_IUnknown || riid == IID_IAdder)
    {
        *ppvObject = static_cast<IAdder*>(this);
    }
    else if (riid == IID_IMultiplier)
    {
        *ppvObject = static_cast<IMultiplier*>(this);
    }
    else
    {
        *ppvObject = nullptr;
        return E_NOINTERFACE;
    }

    AddRef();
    return S_OK;
}


ULONG __stdcall OS12::AddRef()
{
    return InterlockedIncrement(&m_referenceCount);
}


ULONG __stdcall OS12::Release()
{
    ULONG remainingReferences = InterlockedDecrement(&m_referenceCount);
    if (remainingReferences == 0)
    {
        delete this;
    }
    return remainingReferences;
}


HRESULT __stdcall OS12::Add(const double x, const double y, double& z)
{
    z = x + y;
    return S_OK;
}


HRESULT __stdcall OS12::Sub(const double x, const double y, double& z)
{
    z = x - y;
    return S_OK;
}


HRESULT __stdcall OS12::Mul(const double x, const double y, double& z)
{
    z = x * y;
    return S_OK;
}


HRESULT __stdcall OS12::Div(const double x, const double y, double& z)
{
    if (y == 0.0)
    {
        return E_INVALIDARG;
    }
    z = x / y;
    return S_OK;
}