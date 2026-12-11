#pragma once
#include "bhi.h"
#include "mhi.h"

// Hardware-backed BHI window for the started NCM865 PDO in D0. The window is
// BAR0 plus the validated BHIOFF reported by the device. Mapped once for the
// duration of one transfer so the polling loop does not remap per access.
typedef struct {
    NDIS_HANDLE adapter;
    PHYSICAL_ADDRESS base;
    ULONGLONG length;
    ULONG bhiOffset;
    PUCHAR window;
    volatile LONG *stopFlag;
} NcmBhiDevice;

_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmBhiDeviceOpen(NDIS_HANDLE adapter, volatile LONG *stopFlag,
                          NcmBhiDevice *device);

_IRQL_requires_(PASSIVE_LEVEL)
VOID NcmBhiDeviceClose(NcmBhiDevice *device);

// Fills the callback table used by NcmBhiTransferSbl.
VOID NcmBhiDeviceFillIo(NcmBhiDevice *device, NcmBhiIo *io);

// Reads a BHI register from the mapped window (diagnostics only).
NTSTATUS NcmBhiDevicePeek(NcmBhiDevice *device, ULONG offset, ULONG *value);
