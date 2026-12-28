#pragma once
#include <objbase.h>
#include <new>


extern volatile LONG g_serverLockCount;


class CFactory : public IClassFactory
{
    public:
        CFactory();
        ~CFactory();

        HRESULT __stdcall QueryInterface(REFIID riid, void** ppvObject) override;
        ULONG __stdcall AddRef() override;
        ULONG __stdcall Release() override;

        HRESULT __stdcall CreateInstance(IUnknown* pUnkOuter, REFIID riid, void** ppvObject) override;
        HRESULT __stdcall LockServer(BOOL fLock) override;

    private:
        volatile LONG m_referenceCount;
};