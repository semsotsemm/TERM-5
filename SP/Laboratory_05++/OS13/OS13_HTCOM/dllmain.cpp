#include <Windows.h>
#include "Interface.h"
#include "CFactory.h"
#include "Registry.h"

HMODULE g_hModule = nullptr;
long g_Components = 0;
long g_ServerLocks = 0;

static const WCHAR* g_FriendlyName = L"OS13 HT COM Component";
static const WCHAR* g_VerIndProgID = L"OS13.HTCOM";
static const WCHAR* g_ProgID = L"OS13.HTCOM.1";

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
    if (ul_reason_for_call == DLL_PROCESS_ATTACH)
    {
        g_hModule = hModule;
        DisableThreadLibraryCalls(hModule);
    }
    return TRUE;
}

STDAPI DllCanUnloadNow()
{
    return (g_Components == 0 && g_ServerLocks == 0) ? S_OK : S_FALSE;
}

STDAPI DllGetClassObject(REFCLSID clsid, REFIID iid, void** ppv)
{
    if (clsid != CLSID_OS13) return CLASS_E_CLASSNOTAVAILABLE;

    CFactory* pFactory = new CFactory();
    if (!pFactory) return E_OUTOFMEMORY;

    HRESULT hr = pFactory->QueryInterface(iid, ppv);
    pFactory->Release();
    return hr;
}

STDAPI DllRegisterServer()
{
    return RegisterServer(g_hModule, CLSID_OS13, g_FriendlyName, g_VerIndProgID, g_ProgID);
}

STDAPI DllUnregisterServer()
{
    return UnregisterServer(CLSID_OS13, g_VerIndProgID, g_ProgID);
}