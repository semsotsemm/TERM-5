#include "Registry.h"
#include <string>


static const wchar_t* classesKey = L"Software\\Classes\\";


static HRESULT SetKeyAndValue(const std::wstring& keyPath, const wchar_t* name, const wchar_t* value)
{
    HKEY key = nullptr;
    const std::wstring fullPath = classesKey + keyPath;
    LONG status = RegCreateKeyExW(HKEY_CURRENT_USER, fullPath.c_str(), 0, nullptr,
        REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, nullptr, &key, nullptr);
    if (status != ERROR_SUCCESS)
    {
        return HRESULT_FROM_WIN32(status);
    }

    const DWORD size = static_cast<DWORD>((wcslen(value) + 1) * sizeof(wchar_t));
    status = RegSetValueExW(key, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(value), size);
    RegCloseKey(key);
    return HRESULT_FROM_WIN32(status);
}


static HRESULT DeleteRegistryKey(const std::wstring& keyPath)
{
    const LONG status = RegDeleteTreeW(HKEY_CURRENT_USER, (classesKey + keyPath).c_str());
    return status == ERROR_FILE_NOT_FOUND || status == ERROR_PATH_NOT_FOUND
        ? S_OK : HRESULT_FROM_WIN32(status);
}


HRESULT RegisterServer(HMODULE moduleHandle, const CLSID& clsid, const wchar_t* friendlyName,
    const wchar_t* verIndProgId, const wchar_t* progId)
{
    wchar_t modulePath[32768] = {};
    const DWORD length = GetModuleFileNameW(moduleHandle, modulePath, ARRAYSIZE(modulePath));
    if (length == 0 || length >= ARRAYSIZE(modulePath))
    {
        return HRESULT_FROM_WIN32(length == 0 ? GetLastError() : ERROR_INSUFFICIENT_BUFFER);
    }

    wchar_t clsidString[39] = {};
    if (!StringFromGUID2(clsid, clsidString, ARRAYSIZE(clsidString)))
    {
        return E_FAIL;
    }

    const std::wstring clsidKey = std::wstring(L"CLSID\\") + clsidString;
    const std::wstring serverKey = clsidKey + L"\\InprocServer32";
    const std::wstring versionKey = verIndProgId;
    const std::wstring programKey = progId;

    const struct
    {
        std::wstring path;
        const wchar_t* name;
        const wchar_t* value;
    } entries[] = {
        {clsidKey, nullptr, friendlyName},
        {serverKey, nullptr, modulePath},
        {serverKey, L"ThreadingModel", L"Apartment"},
        {clsidKey + L"\\ProgID", nullptr, progId},
        {clsidKey + L"\\VersionIndependentProgID", nullptr, verIndProgId},
        {versionKey, nullptr, friendlyName},
        {versionKey + L"\\CLSID", nullptr, clsidString},
        {versionKey + L"\\CurVer", nullptr, progId},
        {programKey, nullptr, friendlyName},
        {programKey + L"\\CLSID", nullptr, clsidString},
    };

    for (const auto& entry : entries)
    {
        const HRESULT result = SetKeyAndValue(entry.path, entry.name, entry.value);
        if (FAILED(result))
        {
            return result;
        }
    }
    return S_OK;
}


HRESULT UnregisterServer(const CLSID& clsid, const wchar_t* verIndProgId, const wchar_t* progId)
{
    wchar_t clsidString[39] = {};
    if (!StringFromGUID2(clsid, clsidString, ARRAYSIZE(clsidString)))
    {
        return E_FAIL;
    }

    HRESULT result = S_OK;
    for (const auto& key : {std::wstring(L"CLSID\\") + clsidString,
        std::wstring(verIndProgId), std::wstring(progId)})
    {
        const HRESULT status = DeleteRegistryKey(key);
        if (FAILED(status) && SUCCEEDED(result))
        {
            result = status;
        }
    }
    return result;
}
