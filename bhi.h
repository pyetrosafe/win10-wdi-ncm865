#pragma once
#include "bootdma.h"

// Kernel-internal. Offsets are relative to the detected device's BHI window
// (BAR0 + validated BHIOFF). Read/write perform ordered DWORD MMIO, including
// DMA visibility before the doorbell. They must serialize EACH access against
// PnP invalidation and return a failure without accessing a removed device.
typedef struct {
    void *context;
    NTSTATUS (*read)(void *context, ULONG offset, ULONG *value);
    NTSTATUS (*write)(void *context, ULONG offset, ULONG value);
    ULONGLONG (*timeMs)(void *context); // Monotonic elapsed time.
    void (*waitMs)(void *context, ULONG ms); // Interruptible by stop/remove.
    BOOLEAN (*stopping)(void *context);
} NcmBhiIo;

typedef enum {
    NcmBhiHostOwned = 0,
    NcmBhiPublished,   // Doorbell attempted; no reuse/free, even on failure.
    NcmBhiSblComplete  // SBL acknowledged; retain the DMA image for later stages.
} NcmBhiOwnership;

// Caller serializes one attempt per boot, supplies PCI identity, callbacks
// and prepared DMA from the same started PDO in D0, and retains their lifetime
// throughout. Initialize ownership to HostOwned once, never to retry an
// uncertain publication. No return path releases or resets the device.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmBhiTransferSbl(const PCI_COMMON_CONFIG *pci, const NcmBootDma *dma,
                           const NcmBhiIo *io, NcmBhiOwnership *ownership);
