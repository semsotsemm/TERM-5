#include <Windows.h>
#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <ctime>
#include "HT.h"

static volatile BOOL g_Running = TRUE;

static BOOL WINAPI ConsoleHandler(DWORD ctrlType)
{
    if (ctrlType == CTRL_C_EVENT || ctrlType == CTRL_BREAK_EVENT || ctrlType == CTRL_CLOSE_EVENT)
    {
        g_Running = FALSE;
        return TRUE;
    }
    return FALSE;
}

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cout << "Usage: OS_0404 <filename>\n";
        return 1;
    }

    SetConsoleCtrlHandler(ConsoleHandler, TRUE);
    srand(static_cast<unsigned int>(time(nullptr)) ^ GetCurrentProcessId());

    const char* fileName = argv[1];

    if (!HT::Init())
    {
        std::cerr << "[OS_0404] Error: failed to initialize OS13 COM component\n";
        return 1;
    }

    HT::HTHANDLE* ht = HT::OpenShared(fileName);
    if (!ht)
    {
        std::cerr << "[OS_0404] Error: failed to open HT-storage (is OS13_START running?)\n";
        HT::Dispose();
        return 1;
    }

    std::cout << "[OS_0404] Connected to " << fileName << ". Press Ctrl+C to stop.\n";

    while (g_Running)
    {
        if (HT::IsStopped(ht))
        {
            std::cout << "[OS_0404] HT-storage stopped by OS13_STOP. Exiting...\n";
            break;
        }

        int keyNum = rand() % 50;
        char keyBuf[4];
        sprintf_s(keyBuf, sizeof(keyBuf), "k%02d", keyNum);

        HT::Element searchElem(keyBuf, sizeof(keyBuf));
        HT::Element* found = HT::Get(ht, &searchElem);

        if (found && found->payload && found->payloadlength == sizeof(int32_t))
        {
            int32_t oldVal = 0;
            memcpy(&oldVal, found->payload, sizeof(int32_t));
            int32_t newVal = oldVal + 1;

            if (HT::Update(ht, found, &newVal, sizeof(newVal)))
            {
                std::cout << "[OS_0404] UPDATE OK   | key=" << keyBuf
                    << " | " << oldVal << " -> " << newVal << "\n";
            }
            else
            {
                std::cout << "[OS_0404] UPDATE FAIL | key=" << keyBuf
                    << " | err=" << HT::GetLastError(ht) << "\n";
            }
        }
        else
        {
            std::cout << "[OS_0404] GET FAIL    | key=" << keyBuf
                << " | err=" << HT::GetLastError(ht) << "\n";
        }

        Sleep(1000);
    }

    HT::Close(ht);
    HT::Dispose();
    std::cout << "[OS_0404] Disconnected.\n";
    return 0;
}