#pragma once
#include <objbase.h>

HRESULT RegisterServer(
    HMODULE moduleHandle,
    const CLSID& clsid,
    const wchar_t* friendlyName,
    const wchar_t* verIndProgId,
    const wchar_t* progId
);

HRESULT UnregisterServer(
    const CLSID& clsid,
    const wchar_t* verIndProgId,
    const wchar_t* progId
);