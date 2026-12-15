#pragma once
#include <ntddk.h>

enum {
    NcmWlfwMaxRegions = 8,
    NcmWlfwRegionReplyBytes = 17,
    NcmWlfwMaxMemReplyBytes = 4 + NcmWlfwMaxRegions * NcmWlfwRegionReplyBytes,
    // The firmware maps every segment with its own TLB entry, so each one
    // needs a 64 KiB aligned base. qcwlan64.sys rounds the physical address
    // up and over-allocates by the same amount, and the Linux ath12k driver
    // aligns the base down with the same 64 KiB granularity.
    NcmWlfwAlignment = 0x10000
};

typedef struct {
    ULONG size;
    ULONG type;
} NcmWlfwMemRequest;

typedef struct {
    ULONG count;
    ULONG failedRegion; // One-based request index, zero if no region failed.
    ULONG allocationFailure;
    NcmWlfwMemRequest request[NcmWlfwMaxRegions];
    PVOID virtual[NcmWlfwMaxRegions];
    PHYSICAL_ADDRESS physical[NcmWlfwMaxRegions];
    SIZE_T allocated[NcmWlfwMaxRegions];
    ULONGLONG address[NcmWlfwMaxRegions];
    UCHAR reply[NcmWlfwMaxMemReplyBytes];
    USHORT replyBytes;
    PVOID reservation;
    PHYSICAL_ADDRESS reservationPhysical;
    SIZE_T reservationBytes;
} NcmWlfwMemory;

enum {
    NcmWlfwFailureSize = 2,
    NcmWlfwFailureContiguousAllocation,
    NcmWlfwFailureAlignment
};

// Reserve the diagnostic arena before boot DMA competes for low memory.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmWlfwReserveMemory(NcmWlfwMemory *memory);

// Allocates one physically contiguous block per requested segment. The
// firmware writes into these blocks with its own DMA engine, so they have to
// be real contiguous physical memory below 4 GiB, exactly like qcwlan64.sys
// does with MmAllocateContiguousMemorySpecifyCache. The blocks stay owned by
// the caller until the endpoint has been reset.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmWlfwAllocateMemory(NcmWlfwMemory *memory);

// Releases every block. Never call it while the endpoint may still write.
_IRQL_requires_(PASSIVE_LEVEL)
VOID NcmWlfwFreeMemory(NcmWlfwMemory *memory);

// Builds a reply that stays within the caller-owned, zeroed DMA window.
NTSTATUS NcmWlfwPrepareMemory(NcmWlfwMemory *memory);
