#include <Windows.h>
#include <iostream>
#include <cstdlib>
#include "HT.h"

int main(int argc, char* argv[])
{
    if (argc != 6)
    {
        std::cout << "Usage: OS13_CREATE <capacity> <snapshotinterval> <maxkeylength> <maxdatalength> <filename>\n";
        return 1;
    }

    int capacity = std::atoi(argv[1]);
    int snapshotInterval = std::atoi(argv[2]);
    int maxKeyLength = std::atoi(argv[3]);
    int maxPayloadLength = std::atoi(argv[4]);
    const char* fileName = argv[5];

    if (!HT::Init())
    {
        std::cerr << "Error: failed to initialize OS13 COM component\n";
        return 1;
    }

    HT::HTHANDLE* ht = HT::Create(capacity, snapshotInterval, maxKeyLength, maxPayloadLength, fileName);
    if (!ht)
    {
        std::cerr << "Error: failed to create HT-storage\n";
        HT::Dispose();
        return 1;
    }

    std::cout << "HT-Storage Created filename=" << ht->FileName
        << ", snapshotinterval=" << ht->SecSnapshotInterval
        << ", capacity=" << ht->Capacity
        << ", maxkeylength=" << ht->MaxKeyLength
        << ", maxdatalength=" << ht->MaxPayloadLength << "\n";

    HT::Close(ht);
    HT::Dispose();
    return 0;
}