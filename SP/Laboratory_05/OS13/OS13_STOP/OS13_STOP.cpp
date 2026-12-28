#include <Windows.h>
#include <iostream>
#include "HT.h"

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cout << "Usage: OS13_STOP <filename>\n";
        return 1;
    }

    const char* fileName = argv[1];

    if (!HT::Init())
    {
        std::cerr << "Error: failed to initialize OS13 COM component\n";
        return 1;
    }

    HT::HTHANDLE* ht = HT::OpenShared(fileName);
    if (!ht)
    {
        std::cerr << "Error: HT-storage is not started or not found (" << fileName << ")\n";
        HT::Dispose();
        return 1;
    }

    if (HT::Snap(ht))
        std::cout << "HT-Storage Snap: success\n";
    else
        std::cerr << "HT-Storage Snap: error (" << HT::GetLastError(ht) << ")\n";

    if (HT::Stop(ht))
        std::cout << "HT-Storage Stopped: access for client applications terminated\n";
    else
        std::cerr << "HT-Storage Stop: error\n";

    HT::Close(ht);
    HT::Dispose();
    return 0;
}