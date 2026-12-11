#pragma once
#include "pci.h"

typedef struct {
    ULONG bhiOffset;
    UCHAR majorVersion;
    UCHAR minorVersion;
    ULONG executionEnvironment;
} NcmBootState;

// Caller must own the started adapter in D0 and serialize against stop/remove.
_IRQL_requires_(PASSIVE_LEVEL)
NDIS_STATUS
NcmReadBootState(NDIS_HANDLE adapter, NcmBootState *state);

_IRQL_requires_(PASSIVE_LEVEL)
NDIS_STATUS NcmPulseSocReset(NDIS_HANDLE adapter, PULONG before, PULONG after);

// Snapshot of the boot registers. qcwlan64.sys reaches BHIe from the same
// window as BHI: BAR0+0x28 is the BHI offset and BAR0+0x2c is the hardware
// version, not a second window.
typedef struct {
    ULONG bhiOffset, bhieVectorLow, mhiStatus;
    ULONG executionEnvironment, bhiStatus, bhieVectorDoorbell;
} NcmTransferState;

_IRQL_requires_(PASSIVE_LEVEL)
NDIS_STATUS NcmReadTransferState(NDIS_HANDLE adapter, NcmTransferState *state);
