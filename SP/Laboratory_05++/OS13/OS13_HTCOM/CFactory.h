#pragma once
#include <Windows.h>
#include <objbase.h>

extern long g_ServerLocks;

class CFactory : public IClassFactory
{
public:
    CFactory();
    ~CFactory();

    STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override;
    STDMETHOD_(ULONG, AddRef)() override;
    STDMETHOD_(ULONG, Release)() override;

    STDMETHOD(CreateInstance)(IUnknown* pUnknownOuter, REFIID riid, void** ppv) override;
    STDMETHOD(LockServer)(BOOL bLock) override;

private:
    volatile ULONG m_Ref;
};