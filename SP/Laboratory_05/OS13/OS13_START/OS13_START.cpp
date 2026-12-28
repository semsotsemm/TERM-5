#include <Windows.h>
#include <conio.h>
#include <iostream>
#include "HT.h"

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cout << "Usage: OS13_START <filename>\n";
        return 1;
    }

    const char* fileName = argv[1];

    if (!HT::Init())
    {
        std::cerr << "Error: failed to initialize OS13 COM component\n";
        return 1; 
    }

    HT::HTHANDLE* ht = HT::Open(fileName);
    if (!ht)
    {
        std::cerr << "Error: failed to open HT-storage (" << fileName << ")\n";
        HT::Dispose();
        return 1;
    }

    std::cout << "HT-Storage Start filename=" << ht->FileName
        << ", snapshotinterval=" << ht->SecSnapshotInterval
        << ", capacity=" << ht->Capacity
        << ", maxkeylength=" << ht->MaxKeyLength
        << ", maxdatalength=" << ht->MaxPayloadLength << "\n";

    
    while (!_kbhit() && !HT::IsStopped(ht))
    {
        Sleep(100);
    }

    if (_kbhit())
    {
        _getch();
        std::cout << "Stopping by console key press...\n";
    }
    else
    {
        std::cout << "Stopping by OS13_STOP signal...\n";
    }

    if (!HT::Snap(ht))
        std::cerr << "Warning: final Snap failed: " << HT::GetLastError(ht) << "\n";

    if (!HT::Close(ht))
        std::cerr << "Error: Close failed\n";
    else
        std::cout << "HT-Storage Closed.\n";

    HT::Dispose();
    return 0;
}