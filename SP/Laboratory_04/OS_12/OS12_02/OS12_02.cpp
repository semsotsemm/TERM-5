#include <iostream>
#include "Interface.h"


#define IERR(s) std::cerr << "error " << s << '\n'
#define IRES(s, r) std::cout << s << r << '\n'


int main()
{
    HRESULT result = CoInitialize(nullptr);
    if (FAILED(result))
    {
        IERR("CoInitialize: " << result);
        return 1;
    }

    IUnknown* unknown = nullptr;
    IAdder* adder = nullptr;
    IMultiplier* multiplier = nullptr;
    IAdder* queriedAdder = nullptr;
    result = CoCreateInstance(CLSID_OS12, nullptr, CLSCTX_INPROC_SERVER, IID_IUnknown,
        reinterpret_cast<void**>(&unknown));
    if (SUCCEEDED(result))
    {
        std::cout << "CoCreateInstance succeeded\n";
        result = unknown->QueryInterface(IID_IAdder, reinterpret_cast<void**>(&adder));
    }

    double value = 0.0;
    if (SUCCEEDED(result))
    {
        result = adder->Add(2.0, 3.0, value);
        if (SUCCEEDED(result)) IRES("IAdder::Add = ", value);
    }
    if (SUCCEEDED(result))
    {
        result = adder->Sub(2.0, 3.0, value);
        if (SUCCEEDED(result)) IRES("IAdder::Sub = ", value);
    }
    if (SUCCEEDED(result))
    {
        result = adder->QueryInterface(IID_IMultiplier, reinterpret_cast<void**>(&multiplier));
    }
    if (SUCCEEDED(result))
    {
        result = multiplier->Mul(2.0, 3.0, value);
        if (SUCCEEDED(result)) IRES("IMultiplier::Mul = ", value);
    }
    if (SUCCEEDED(result))
    {
        result = multiplier->Div(2.0, 3.0, value);
        if (SUCCEEDED(result)) IRES("IMultiplier::Div = ", value);
    }
    if (SUCCEEDED(result))
    {
        result = multiplier->QueryInterface(IID_IAdder, reinterpret_cast<void**>(&queriedAdder));
    }
    if (SUCCEEDED(result))
    {
        result = queriedAdder->Add(2.0, 3.0, value);
        if (SUCCEEDED(result)) IRES("IAdder::Add after QueryInterface = ", value);
    }

    if (queriedAdder) queriedAdder->Release();
    if (multiplier) multiplier->Release();
    if (adder) adder->Release();
    if (unknown) unknown->Release();
    CoUninitialize();

    if (FAILED(result))
    {
        IERR("HRESULT = 0x" << std::hex << static_cast<unsigned long>(result));
        return 1;
    }
    return 0;
}
