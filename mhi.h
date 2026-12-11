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

typedef struct {
    ULONG bhiOffset, bhieOffset, mhiStatus;
    ULONG executionEnvironment, bhiStatus, bhieTxStatus;
} NcmTransferState;

_IRQL_requires_(PASSIVE_LEVEL)
NDIS_STATUS NcmReadTransferState(NDIS_HANDLE adapter, NcmTransferState *state);
