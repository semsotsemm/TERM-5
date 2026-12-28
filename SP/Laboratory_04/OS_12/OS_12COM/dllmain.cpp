#include <windows.h>
#include <new>
#include "Interface.h"
#include "CFactory.h"
#include "Registry.h"


HMODULE g_moduleHandle = nullptr;
volatile LONG g_componentCount = 0;
volatile LONG g_serverLockCount = 0;


static const wchar_t* kFriendlyName = L"OS12 COM Component";
static const wchar_t* kVerIndProgId = L"OS12.Component";
static const wchar_t* kProgId = L"OS12.Component.1";


BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
    if (ul_reason_for_call == DLL_PROCESS_ATTACH)
    {
        g_moduleHandle = hModule;
    }
    return TRUE;
}


STDAPI DllCanUnloadNow()
{
    if (g_componentCount == 0 && g_serverLockCount == 0)
    {
        return S_OK;
    }
    return S_FALSE;
}


STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, LPVOID* ppv)
{
    if (rclsid != CLSID_OS12)
    {
        return CLASS_E_CLASSNOTAVAILABLE;
    }

    CFactory* factory = new (std::nothrow) CFactory();
    if (factory == nullptr)
    {
        return E_OUTOFMEMORY;
    }

    HRESULT result = factory->QueryInterface(riid, ppv);
    factory->Release();
    return result;
}


STDAPI DllRegisterServer()
{
    return RegisterServer(g_moduleHandle, CLSID_OS12, kFriendlyName, kVerIndProgId, kProgId);
}


STDAPI DllUnregisterServer()
{
    return UnregisterServer(CLSID_OS12, kVerIndProgId, kProgId);
}