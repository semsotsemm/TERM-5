#pragma once
#include "Interface.h"

namespace HTInternal
{
    HT::HTHANDLE* Create(int Capacity, int SecSnapshotInterval, int MaxKeyLength, int MaxPayloadLength, const char FileName[512]);
    HT::HTHANDLE* Open(const char FileName[512]);
    HT::HTHANDLE* OpenShared(const char FileName[512]);
    BOOL Snap(const HT::HTHANDLE* hthandle);
    BOOL Close(const HT::HTHANDLE* hthandle);
    BOOL Stop(const HT::HTHANDLE* hthandle);
    BOOL IsStopped(const HT::HTHANDLE* hthandle);
    BOOL Insert(const HT::HTHANDLE* hthandle, const HT::Element* element);
    BOOL Delete(const HT::HTHANDLE* hthandle, const HT::Element* element);
    HT::Element* Get(const HT::HTHANDLE* hthandle, const HT::Element* element);
    BOOL Update(const HT::HTHANDLE* hthandle, const HT::Element* oldelement, const void* newpayload, int newpayloadlength);
    char* GetLastError(HT::HTHANDLE* ht);
    void Print(const HT::Element* element);
}