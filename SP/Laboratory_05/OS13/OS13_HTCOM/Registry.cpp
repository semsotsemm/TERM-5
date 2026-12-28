#include "Registry.h"
#include <objbase.h>
#include <string>

static BOOL SetKeyAndValue(const WCHAR* szKey, const WCHAR* szSubkey, const WCHAR* szValue)
{
    std::wstring fullKey = szKey;
    if (szSubkey)
    {
        fullKey += L"\\";
        fullKey += szSubkey;
    }

    HKEY hKey = nullptr;
    if (RegCreateKeyExW(HKEY_CLASSES_ROOT, fullKey.c_str(), 0, nullptr,
        REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, nullptr, &hKey, nullptr) != ERROR_SUCCESS)
    {
        return FALSE;
    }

    if (szValue)
    {
        RegSetValueExW(hKey, nullptr, 0, REG_SZ,
            reinterpret_cast<const BYTE*>(szValue),
            static_cast<DWORD>((wcslen(szValue) + 1) * sizeof(WCHAR)));
    }

    RegCloseKey(hKey);
    return TRUE;
}

static LONG RecursiveDeleteKey(HKEY hKeyParent, const WCHAR* lpszKeyChild)
{
    return RegDeleteTreeW(hKeyParent, lpszKeyChild);
}

HRESULT RegisterServer(
    HMODULE hModule,
    const CLSID& clsid,
    const WCHAR* szFriendlyName,
    const WCHAR* szVerIndProgID,
    const WCHAR* szProgID)
{
    WCHAR szModule[MAX_PATH];
    if (!GetModuleFileNameW(hModule, szModule, MAX_PATH))
        return E_FAIL;

    WCHAR szCLSID[64];
    if (StringFromGUID2(clsid, szCLSID, 64) == 0)
        return E_FAIL;

    std::wstring clsidKey = L"CLSID\\";
    clsidKey += szCLSID;

    SetKeyAndValue(clsidKey.c_str(), nullptr, szFriendlyName);
    SetKeyAndValue(clsidKey.c_str(), L"InprocServer32", szModule);
    SetKeyAndValue(clsidKey.c_str(), L"ProgID", szProgID);
    SetKeyAndValue(clsidKey.c_str(), L"VersionIndependentProgID", szVerIndProgID);

    HKEY hInproc = nullptr;
    std::wstring inprocKey = clsidKey + L"\\InprocServer32";
    if (RegOpenKeyExW(HKEY_CLASSES_ROOT, inprocKey.c_str(), 0, KEY_SET_VALUE, &hInproc) == ERROR_SUCCESS)
    {
        const WCHAR* threading = L"Both";
        RegSetValueExW(hInproc, L"ThreadingModel", 0, REG_SZ,
            reinterpret_cast<const BYTE*>(threading),
            static_cast<DWORD>((wcslen(threading) + 1) * sizeof(WCHAR)));
        RegCloseKey(hInproc);
    }

    SetKeyAndValue(szVerIndProgID, nullptr, szFriendlyName);
    SetKeyAndValue(szVerIndProgID, L"CLSID", szCLSID);
    SetKeyAndValue(szVerIndProgID, L"CurVer", szProgID);

    SetKeyAndValue(szProgID, nullptr, szFriendlyName);
    SetKeyAndValue(szProgID, L"CLSID", szCLSID);

    return S_OK;
}

HRESULT UnregisterServer(
    const CLSID& clsid,
    const WCHAR* szVerIndProgID,
    const WCHAR* szProgID)
{
    WCHAR szCLSID[64];
    if (StringFromGUID2(clsid, szCLSID, 64) == 0)
        return E_FAIL;

    std::wstring clsidKey = L"CLSID\\";
    clsidKey += szCLSID;

    RecursiveDeleteKey(HKEY_CLASSES_ROOT, clsidKey.c_str());
    RecursiveDeleteKey(HKEY_CLASSES_ROOT, szVerIndProgID);
    RecursiveDeleteKey(HKEY_CLASSES_ROOT, szProgID);

    return S_OK;
}