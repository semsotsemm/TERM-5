#include "OS12.h"
#include "Interface.h"
#include <cmath>
#include <cstdint>
#include <map>
#include <mutex>
#include <new>


namespace
{
    struct Session
    {
        IUnknown* component;
        DWORD threadId;
    };

    std::map<OS12HANDEL, Session> sessions;
    std::mutex sessionsMutex;
    std::uintptr_t nextHandle = 1;


    Session FindSession(OS12HANDEL handle, bool dispose)
    {
        std::lock_guard<std::mutex> lock(sessionsMutex);
        const auto item = sessions.find(handle);
        if (item == sessions.end())
        {
            throw static_cast<int>(E_HANDLE);
        }
        if (item->second.threadId != GetCurrentThreadId())
        {
            throw static_cast<int>(RPC_E_WRONG_THREAD);
        }

        const Session session = item->second;
        if (dispose)
        {
            sessions.erase(item);
        }
        return session;
    }


    template<class Interface>
    double Calculate(OS12HANDEL handle, double x, double y, REFIID interfaceId,
        HRESULT (__stdcall Interface::*operation)(double, double, double&))
    {
        const Session session = FindSession(handle, false);
        if (!std::isfinite(x) || !std::isfinite(y))
        {
            throw static_cast<int>(E_INVALIDARG);
        }

        Interface* arithmetic = nullptr;
        HRESULT result = session.component->QueryInterface(interfaceId, reinterpret_cast<void**>(&arithmetic));
        if (FAILED(result))
        {
            throw static_cast<int>(result);
        }

        double value = 0.0;
        result = (arithmetic->*operation)(x, y, value);
        arithmetic->Release();
        if (FAILED(result))
        {
            throw static_cast<int>(result);
        }
        if (!std::isfinite(value))
        {
            throw static_cast<int>(HRESULT_FROM_WIN32(ERROR_ARITHMETIC_OVERFLOW));
        }
        return value;
    }
}


OS12HANDEL OS12::Init()
{
    HRESULT result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(result))
    {
        throw static_cast<int>(result);
    }

    IUnknown* component = nullptr;
    result = CoCreateInstance(CLSID_OS12, nullptr, CLSCTX_INPROC_SERVER, IID_IUnknown,
        reinterpret_cast<void**>(&component));
    if (FAILED(result))
    {
        CoUninitialize();
        throw static_cast<int>(result);
    }

    try
    {
        std::lock_guard<std::mutex> lock(sessionsMutex);
        if (nextHandle == 0)
        {
            throw static_cast<int>(E_OUTOFMEMORY);
        }
        const auto handle = reinterpret_cast<OS12HANDEL>(nextHandle++);
        sessions.emplace(handle, Session{component, GetCurrentThreadId()});
        return handle;
    }
    catch (const std::bad_alloc&)
    {
        component->Release();
        CoUninitialize();
        throw static_cast<int>(E_OUTOFMEMORY);
    }
    catch (...)
    {
        component->Release();
        CoUninitialize();
        throw;
    }
}


double OS12::Adder::Add(OS12HANDEL handle, double x, double y)
{
    return Calculate(handle, x, y, IID_IAdder, &IAdder::Add);
}


double OS12::Adder::Sub(OS12HANDEL handle, double x, double y)
{
    return Calculate(handle, x, y, IID_IAdder, &IAdder::Sub);
}


double OS12::Multiplier::Mul(OS12HANDEL handle, double x, double y)
{
    return Calculate(handle, x, y, IID_IMultiplier, &IMultiplier::Mul);
}


double OS12::Multiplier::Div(OS12HANDEL handle, double x, double y)
{
    return Calculate(handle, x, y, IID_IMultiplier, &IMultiplier::Div);
}


void OS12::Dispose(OS12HANDEL handle)
{
    const Session session = FindSession(handle, true);
    session.component->Release();
    CoUninitialize();
}
