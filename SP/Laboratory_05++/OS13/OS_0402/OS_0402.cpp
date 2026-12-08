#include <Windows.h>
#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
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
        std::cout << "Usage: OS_0402 <filename>\n";
        return 1;
    }

    SetConsoleCtrlHandler(ConsoleHandler, TRUE);
    srand(static_cast<unsigned int>(time(nullptr)) ^ GetCurrentProcessId());

    const char* fileName = argv[1];

    if (!HT::Init())
    {
        std::cerr << "[OS_0402] Error: failed to initialize OS13 COM component\n";
        return 1;
    }

    HT::HTHANDLE* ht = HT::OpenShared(fileName);
    if (!ht)
    {
        std::cerr << "[OS_0402] Error: failed to open HT-storage (is OS13_START running?)\n";
        HT::Dispose();
        return 1;
    }

    std::cout << "[OS_0402] Connected to " << fileName << ". Press Ctrl+C to stop.\n";

    while (g_Running)
    {
        if (HT::IsStopped(ht))
        {
            std::cout << "[OS_0402] HT-storage stopped by OS13_STOP. Exiting...\n";
            break;
        }

        int keyNum = rand() % 50;
        char keyBuf[4];
        sprintf_s(keyBuf, sizeof(keyBuf), "k%02d", keyNum);

        int32_t payload = 0;
        HT::Element elem(keyBuf, sizeof(keyBuf), &payload, sizeof(payload));

        if (HT::Insert(ht, &elem))
        {
            std::cout << "[OS_0402] INSERT OK   | key=" << keyBuf << " | payload=" << payload << "\n";
        }
        else
        {
            std::cout << "[OS_0402] INSERT FAIL | key=" << keyBuf << " | err=" << HT::GetLastError(ht) << "\n";
        }

        Sleep(1000);
    }

    HT::Close(ht);
    HT::Dispose();
    std::cout << "[OS_0402] Disconnected.\n";
    return 0;
}