#pragma once
#include <Windows.h>
#include "Interface.h"

namespace HT
{
    BOOL Init();
    void Dispose();

    HTHANDLE* Create(
        int Capacity,
        int SecSnapshotInterval,
        int MaxKeyLength,
        int MaxPayloadLength,
        const char FileName[512]
    );

    HTHANDLE* Open(
        const char FileName[512]
    );

    HTHANDLE* OpenShared(
        const char FileName[512]
    );

    BOOL Snap(
        const HTHANDLE* hthandle
    );

    BOOL Close(
        const HTHANDLE* hthandle
    );

    BOOL Stop(
        const HTHANDLE* hthandle
    );

    BOOL IsStopped(
        const HTHANDLE* hthandle
    );

    BOOL Insert(
        const HTHANDLE* hthandle,
        const Element* element
    );

    BOOL Delete(
        const HTHANDLE* hthandle,
        const Element* element
    );

    Element* Get(
        const HTHANDLE* hthandle,
        const Element* element
    );

    BOOL Update(
        const HTHANDLE* hthandle,
        const Element* oldelement,
        const void* newpayload,
        int newpayloadlength
    );

    char* GetLastError(
        HTHANDLE* ht
    );

    void print(
        const Element* element
    );
}