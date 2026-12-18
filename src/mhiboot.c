#include "mhiboot.h"
#include "mhi.h"
#include "bootimage.h"
#include "bootdma.h"
#include "bhiio.h"
#include "firmware.h"
#include "wlfwmem.h"
#include "wlfwfile.h"
#include "dpplan.h"
#include "rxplan.h"
#include "wmiinit.h"
#include "httplan.h"
#include "htccredit.h"
#include "wmivdev.h"
#include "wmiscan.h"
#include "wifichannel.h"
#include "cerxstate.h"
#include "resetguard.h"
#include "ipcrtx.h"
#include "wmibeacon.h"
#include "wmipeer.h"
#include "wmimgmt.h"
#include "mgmttxstate.h"
#include "dot11assoc.h"
#include <dot11wdi.h>
#include "peerassoc.h"
#include "wmiconn.h"

#define NcmBarMapLimit (1024 * 1024)
#define NcmProbeWaitMs 500
#define NcmTransferTimeoutMs 6000
#define NcmSblTimeoutMs 6000
#define NcmExecEnvTimeoutMs 10000
#define NcmSettleMs 300

enum { NcmWmiRuntimeBufferOffset = 0x55000, NcmWmiRuntimeBufferBytes = 512 };
C_ASSERT(NcmWmiRuntimeBufferOffset + NcmWmiRuntimeBufferBytes <= 0x55a00);

typedef struct {
    PUCHAR map;
    SIZE_T mapped;
    ULONG bhiOffset;
    ULONG bhieOffset;
} NcmMhiWindow;

static ULONG NcmReadLe32(const UCHAR *bytes);

static const ULONG NcmBar0Offsets[NcmProbeBar0Words] = {
    0x00, 0x04, 0x08, 0x0c, 0x10, 0x14, 0x18, 0x1c,
    0x20, 0x24, 0x28, 0x2c, 0x30, 0x34, 0x38, 0x3c,
    0x40, 0x44, 0x48, 0x4c, 0x50, 0x54, 0x58, 0x5c
};

static const ULONG NcmBhiOffsets[NcmProbeBhiWords] = {
    0x00, 0x04, 0x08, 0x0c, 0x10, 0x14, 0x18, 0x20,
    0x24, 0x28, 0x2c, 0x30, 0x34, 0x38, 0x3c
};

// BHIe has no window of its own in the Qualcomm driver: it addresses the
// BHIe registers from the same BAR0+BHIOFF base. The BHIe window itself is
// at BAR0+BHIEOFF, which is BHI+0x124 on this endpoint, so the canonical
// BHIe registers land at BHI+0x150 (vector address) and BHI+0x168 (vector
// completion status). The block that BHIInit clears at +0x184 is the RXVEC
// block, which confirms the 0x124 shift.
static const ULONG NcmBhieOffsets[NcmProbeBhieWords] = {
    0x124,
    0x150, 0x154, 0x158, 0x15c, 0x160, 0x164, 0x168, 0x16c,
    0x170, 0x174, 0x178, 0x17c,
    0x184, 0x188, 0x18c, 0x190, 0x194, 0x198, 0x19c
};

// The MHI core register block, sampled after the firmware is running. The
// endpoint keeps the MHI state and the reset request in BAR0+0x38/+0x48 and
// exposes the capability registers in BAR0+0x00..0x30.
static const ULONG NcmMhiCoreOffsets[NcmProbeMhiCoreWords] = {
    0x00, 0x04, 0x08, 0x0c, 0x10, 0x14, 0x18, 0x1c,
    0x20, 0x24, 0x28, 0x2c, 0x30, 0x34, 0x38, 0x3c
};

// qcwlan64.sys MHIClearAllRegs (0x216A60) zeroes the interrupt, control and
// MHIClearAllRegs (0x216AD0), its helper (0x216E80) and the four tail
// helpers at 0x217D3C/0x217D90/0x217DE4/0x217E38. BHIInit (0x20F3E4) clears
// the BHIe receive vector block at +0x184 before it queues the download work
// item, and the Qualcomm driver runs BHIInit before the power-on.
static const ULONG NcmMhiClearRegisters[] = {
    0x10, 0x58, 0x5c, 0x60, 0x64, 0x68, 0x6c, 0x70,
    0x360, 0x368, 0x394, 0x39c
};

// Scenario table removed: the probe now runs the proven boot sequence and
// then probes the MHI state ladder on top of the running firmware.

static ULONG NcmWindowRead(const NcmMhiWindow *window, ULONG offset)
{
    if (!window->map ||
        (ULONGLONG)offset + sizeof(ULONG) > (ULONGLONG)window->mapped)
        return MAXULONG;
    return READ_REGISTER_ULONG((PULONG)(window->map + offset));
}

static VOID NcmWindowWrite(NcmMhiWindow *window, ULONG offset, ULONG value)
{
    if (!window->map ||
        (ULONGLONG)offset + sizeof(ULONG) > (ULONGLONG)window->mapped)
        return;
    WRITE_REGISTER_ULONG((PULONG)(window->map + offset), value);
}

static VOID NcmDelayMs(ULONG ms)
{
    LARGE_INTEGER timeout;
    if (!ms)
        return;
    timeout.QuadPart = -(LONGLONG)((ULONGLONG)ms * 10000);
    KeDelayExecutionThread(KernelMode, FALSE, &timeout);
}

static NTSTATUS NcmMhiWindowOpen(NDIS_HANDLE adapter, NcmMhiWindow *window)
{
    PHYSICAL_ADDRESS base;
    ULONGLONG length;
    NTSTATUS status;

    RtlZeroMemory(window, sizeof(*window));
    status = NcmLocateBar0(adapter, &base, &length);
    if (!NT_SUCCESS(status))
        return status;
    if (length < (ULONGLONG)NcmMhiSocResetRegister + sizeof(ULONG))
        return NDIS_STATUS_RESOURCE_CONFLICT;
    window->mapped = (SIZE_T)((length < (ULONGLONG)NcmBarMapLimit)
                                   ? length : (ULONGLONG)NcmBarMapLimit);
    window->map = MmMapIoSpaceEx(base, window->mapped,
                                 PAGE_READWRITE | PAGE_NOCACHE);
    if (!window->map)
        return NDIS_STATUS_RESOURCES;
    window->bhiOffset = NcmWindowRead(window, NcmMhiBhiOffsetRegister);
    window->bhieOffset = NcmWindowRead(window, NcmMhiBhieOffsetRegister);
    return STATUS_SUCCESS;
}

static VOID NcmMhiWindowClose(NcmMhiWindow *window)
{
    if (window->map) {
        MmUnmapIoSpace(window->map, window->mapped);
        window->map = NULL;
    }
}

// Read CE registers through the WCN7850 dynamic PCI window. This is a
// snapshot only: no CE registers or DMA addresses are programmed. Preserve
// and restore the selector, and fail closed if BAR0 is shorter than needed.
static NTSTATUS NcmSnapshotCeRegisters(NDIS_HANDLE adapter, NcmQmiWireEvidence *wire)
{
    static const ULONG banks[] = {0x01b80000, 0x01b81000, 0x01b82000, 0x01b83000};
    static const ULONG offsets[] = {0x00, 0x04, 0x08, 0x10, 0x58, 0xb0, 0x400, 0x404};
    PHYSICAL_ADDRESS base;
    ULONGLONG length;
    PUCHAR map;
    ULONG original, selected, readback, i, j;
    NTSTATUS status;

    if (!wire)
        return STATUS_INVALID_PARAMETER;
    status = NcmLocateBar0(adapter, &base, &length);
    if (!NT_SUCCESS(status))
        return status;
    if (length < 0x100000)
        return STATUS_BUFFER_TOO_SMALL;
    map = MmMapIoSpaceEx(base, 0x100000, PAGE_READWRITE | PAGE_NOCACHE);
    if (!map)
        return STATUS_INSUFFICIENT_RESOURCES;
    original = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    wire->ceWindowBefore = original;
    if (original == MAXULONG) {
        MmUnmapIoSpace(map, 0x100000);
        return STATUS_DEVICE_NOT_CONNECTED;
    }
    selected = (original & ~0x3fu) | 0x40000000u |
               ((banks[0] >> 19) & 0x3fu);
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
    readback = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    wire->ceWindowSelected = readback;
    status = STATUS_SUCCESS;
    if (readback != selected) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    } else {
        for (i = 0; i < RTL_NUMBER_OF(banks); ++i)
            for (j = 0; j < RTL_NUMBER_OF(offsets); ++j)
                wire->ceRegisters[i][j] = READ_REGISTER_ULONG(
                    (PULONG)(map + 0x80000 + ((banks[i] + offsets[j]) & 0x7ffff)));
    }
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), original);
    wire->ceWindowAfter = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    if (wire->ceWindowAfter != original)
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    MmUnmapIoSpace(map, 0x100000);
    return status;
}

// Snapshot WBM/TCL/REO R0 banks. No datapath registers are written.
static NTSTATUS NcmSnapshotDpRegisters(NDIS_HANDLE adapter, NcmQmiWireEvidence *wire)
{
    static const ULONG banks[] = {
        0x00a34d3c, 0x00a3437c, 0x00a44900, 0x00a34e08,
        0x00a38304, 0x00a34f70, 0x00a388a4, 0x00a3828c,
        0x00a38a84, 0x00a384e4
    };
    PHYSICAL_ADDRESS base;
    ULONGLONG length;
    PUCHAR map;
    ULONG original, selected, i, j;
    NTSTATUS status;

    if (!wire)
        return STATUS_INVALID_PARAMETER;
    status = NcmLocateBar0(adapter, &base, &length);
    if (!NT_SUCCESS(status))
        return status;
    if (length < 0x100000)
        return STATUS_BUFFER_TOO_SMALL;
    map = MmMapIoSpaceEx(base, 0x100000, PAGE_READWRITE | PAGE_NOCACHE);
    if (!map)
        return STATUS_INSUFFICIENT_RESOURCES;
    original = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    wire->dpWindowBefore = original;
    if (original == MAXULONG) {
        MmUnmapIoSpace(map, 0x100000);
        return STATUS_DEVICE_NOT_CONNECTED;
    }
    selected = (original & ~0x3fu) | 0x40000014u;
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
    wire->dpWindowSelected = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    status = STATUS_SUCCESS;
    if (wire->dpWindowSelected != selected) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    } else {
        for (i = 0; i < RTL_NUMBER_OF(banks); ++i)
            for (j = 0; j < 4; ++j)
                wire->dpRegisters[i][j] = READ_REGISTER_ULONG(
                    (PULONG)(map + 0x80000 + ((banks[i] + 4 * j) & 0x7ffff)));
    }
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), original);
    wire->dpWindowAfter = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    if (wire->dpWindowAfter != original)
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    MmUnmapIoSpace(map, 0x100000);
    return status;
}

// Empty TCL1, SW-to-WBM or REO-command source SRNG; publishes no descriptor.
static NTSTATUS NcmProbeDpSourceEmpty(NDIS_HANDLE adapter, NcmMhiContexts *contexts,
                                      NcmQmiWireEvidence *wire, ULONG which)
{
    enum { TclRing = 0x58000, TclPointer = 0x59000,
           WbmRing = 0x5a000, WbmPointer = 0x5b000,
           ReoRing = 0x5c000, ReoPointer = 0x5d000 };
    static const ULONG offsets[] = {0, 4, 8, 0x10, 0x1c, 0x20};
    PHYSICAL_ADDRESS base;
    ULONGLONG length, ring, pointer;
    PUCHAR map, regs, ptrRegs;
    ULONG original, selected, i, ringOffset, pointerOffset, ringBytes, entryWords, *readback;
    NTSTATUS status;

    C_ASSERT(TclRing + NcmDpStationTxRingEntries * NcmDpTxWords * sizeof(ULONG) <= TclPointer);
    C_ASSERT(TclPointer + sizeof(ULONG) <= WbmRing);
    C_ASSERT(WbmRing + 16 * 32 <= WbmPointer);
    C_ASSERT(WbmPointer + sizeof(ULONG) <= ReoRing);
    C_ASSERT(ReoRing + 16 * 48 <= ReoPointer);
    C_ASSERT(ReoPointer + sizeof(ULONG) <= NcmMhiRddmVectorOffset);
    if (!contexts->arena || !wire || which > 2)
        return STATUS_INVALID_PARAMETER;
    ringOffset = which == 2 ? ReoRing : which == 1 ? WbmRing : TclRing;
    pointerOffset = which == 2 ? ReoPointer : which == 1 ? WbmPointer : TclPointer;
    readback = which == 2 ? wire->reoCmdReadback : which == 1 ? wire->wbmReadback : wire->tclReadback;
    entryWords = which == 2 ? 12 : 8;
    ringBytes = (which == 0 ? NcmDpStationTxRingEntries : 16) * entryWords * sizeof(ULONG);
    ring = contexts->device + ringOffset;
    pointer = contexts->device + pointerOffset;
    if ((ring & 7) || (pointer & 3) || (ring >> 40) || (pointer >> 40))
        return STATUS_INVALID_PARAMETER;
    status = NcmLocateBar0(adapter, &base, &length);
    if (!NT_SUCCESS(status))
        return status;
    if (length < 0x100000)
        return STATUS_BUFFER_TOO_SMALL;
    map = MmMapIoSpaceEx(base, 0x100000, PAGE_READWRITE | PAGE_NOCACHE);
    if (!map)
        return STATUS_INSUFFICIENT_RESOURCES;
    original = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    if (original == MAXULONG) {
        MmUnmapIoSpace(map, 0x100000);
        return STATUS_DEVICE_NOT_CONNECTED;
    }
    selected = (original & ~0x3fu) | 0x40000014u;
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != selected) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto restore;
    }
    regs = map + 0x80000 + ((which == 2 ? 0x00a3828c :
                             which == 1 ? 0x00a3437c : 0x00a44900) & 0x7ffff);
    ptrRegs = map + 0x80000 + ((which == 2 ? 0x00a3b020 :
                                which == 1 ? 0x00a37010 : 0x00a46000) & 0x7ffff);
    if (READ_REGISTER_ULONG((PULONG)(regs + 0x10)) & 0x40) {
        status = STATUS_DEVICE_BUSY;
        goto restore;
    }
    RtlZeroMemory(contexts->arena + ringOffset, ringBytes);
    RtlZeroMemory(contexts->arena + pointerOffset, sizeof(ULONG));
    if (which == 2) {
        wire->reoCmdRingAddressLow = (ULONG)ring;
        wire->reoCmdPointerAddressLow = (ULONG)pointer;
    } else if (which == 1) {
        wire->wbmRingAddressLow = (ULONG)ring;
        wire->wbmPointerAddressLow = (ULONG)pointer;
    } else {
        wire->tclRingAddressLow = (ULONG)ring;
        wire->tclPointerAddressLow = (ULONG)pointer;
    }
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(regs + 0), (ULONG)ring);
    WRITE_REGISTER_ULONG((PULONG)(regs + 4),
                         (ULONG)(ring >> 32) | ((ringBytes / 4) << 8));
    // REO command includes an eight-byte TLV header and a 40-byte command.
    WRITE_REGISTER_ULONG((PULONG)(regs + 8), entryWords);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x30), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x34), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x1c), (ULONG)pointer);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x20), (ULONG)(pointer >> 32));
    WRITE_REGISTER_ULONG((PULONG)ptrRegs, 0);
    WRITE_REGISTER_ULONG((PULONG)(ptrRegs + 4), 0);
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x10), 0x42);
    for (i = 0; i < RTL_NUMBER_OF(offsets); ++i)
        readback[i] = READ_REGISTER_ULONG((PULONG)(regs + offsets[i]));
    readback[6] = READ_REGISTER_ULONG((PULONG)ptrRegs);
    readback[7] = READ_REGISTER_ULONG((PULONG)(ptrRegs + 4));
    status = readback[0] == (ULONG)ring &&
             readback[1] == ((ULONG)(ring >> 32) | ((ringBytes / 4) << 8)) &&
             readback[2] == entryWords &&
             (readback[3] & 0x42) == 0x42 &&
             readback[4] == (ULONG)pointer &&
             readback[5] == (ULONG)(pointer >> 32)
             ? STATUS_SUCCESS : STATUS_DEVICE_DATA_ERROR;
restore:
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), original);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != original)
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    MmUnmapIoSpace(map, 0x100000);
    return status;
}

// Empty WBM2SW0 or REO-status destination ring.
static NTSTATUS NcmProbeDpDestinationEmpty(NDIS_HANDLE adapter,
                                          NcmMhiContexts *contexts,
                                          NcmQmiWireEvidence *wire, ULONG which)
{
    static const ULONG offsets[] = {0, 4, 8, 0x10, 0x14, 0x18};
    PHYSICAL_ADDRESS base;
    ULONGLONG length, ring, pointer;
    PUCHAR map, regs, ptrRegs;
    ULONG original, selected, i, ringOffset, pointerOffset, ringBytes, ringId, entryWords;
    ULONG *readback;
    NTSTATUS status;

    if (!contexts->dpArena || !wire || which > 1)
        return STATUS_INVALID_PARAMETER;
    ringOffset = which ? 0x6000 : 0;
    pointerOffset = which ? 0x6800 : 0x1000;
    entryWords = which ? 28 : 8;
    ringBytes = (which ? 16 : NcmDpStationTxRingEntries) * entryWords * sizeof(ULONG);
    ringId = which ? 21 : 128;
    readback = which ? wire->reoStatusReadback : wire->wbmDstReadback;
    if (ringOffset + ringBytes > pointerOffset ||
        contexts->dpBytes < pointerOffset + sizeof(ULONG))
        return STATUS_INVALID_PARAMETER;
    ring = contexts->dpDevice + ringOffset;
    pointer = contexts->dpDevice + pointerOffset;
    if ((ring & 7) || (pointer & 3) || (ring >> 40) || (pointer >> 40))
        return STATUS_INVALID_PARAMETER;
    status = NcmLocateBar0(adapter, &base, &length);
    if (!NT_SUCCESS(status))
        return status;
    if (length < 0x100000)
        return STATUS_BUFFER_TOO_SMALL;
    map = MmMapIoSpaceEx(base, 0x100000, PAGE_READWRITE | PAGE_NOCACHE);
    if (!map)
        return STATUS_INSUFFICIENT_RESOURCES;
    original = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    if (original == MAXULONG) {
        MmUnmapIoSpace(map, 0x100000);
        return STATUS_DEVICE_NOT_CONNECTED;
    }
    selected = (original & ~0x3fu) | 0x40000014u;
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != selected) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto restore;
    }
    regs = map + 0x80000 + ((which ? 0x00a38a84 : 0x00a34e08) & 0x7ffff);
    ptrRegs = map + 0x80000 + ((which ? 0x00a3b0a8 : 0x00a370c8) & 0x7ffff);
    if (READ_REGISTER_ULONG((PULONG)(regs + 0x10)) & 0x40) {
        status = STATUS_DEVICE_BUSY;
        goto restore;
    }
    RtlZeroMemory(contexts->dpArena + ringOffset, ringBytes);
    RtlZeroMemory(contexts->dpArena + pointerOffset, sizeof(ULONG));
    if (which) {
        wire->reoStatusRingAddressLow = (ULONG)ring;
        wire->reoStatusPointerAddressLow = (ULONG)pointer;
    } else {
        wire->wbmDstRingAddressLow = (ULONG)ring;
        wire->wbmDstPointerAddressLow = (ULONG)pointer;
    }
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)regs, (ULONG)ring);
    WRITE_REGISTER_ULONG((PULONG)(regs + 4),
                         (ULONG)(ring >> 32) | ((ringBytes / 4) << 8));
    WRITE_REGISTER_ULONG((PULONG)(regs + 8), (ringId << 8) | entryWords);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x24), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x14), (ULONG)pointer);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x18), (ULONG)(pointer >> 32));
    WRITE_REGISTER_ULONG((PULONG)ptrRegs, 0);
    WRITE_REGISTER_ULONG((PULONG)(ptrRegs + 4), 0);
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x10), 0x40);
    for (i = 0; i < RTL_NUMBER_OF(offsets); ++i)
        readback[i] = READ_REGISTER_ULONG((PULONG)(regs + offsets[i]));
    readback[6] = READ_REGISTER_ULONG((PULONG)ptrRegs);
    readback[7] = READ_REGISTER_ULONG((PULONG)(ptrRegs + 4));
    status = readback[0] == (ULONG)ring &&
             readback[1] == ((ULONG)(ring >> 32) | ((ringBytes / 4) << 8)) &&
             readback[2] == ((ringId << 8) | entryWords) &&
             (readback[3] & 0x40) &&
             readback[4] == (ULONG)pointer &&
             readback[5] == (ULONG)(pointer >> 32)
             ? STATUS_SUCCESS : STATUS_DEVICE_DATA_ERROR;
restore:
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), original);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != original)
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    MmUnmapIoSpace(map, 0x100000);
    return status;
}

// Publish a WBM idle-link list backed entirely by the DP arena.
// No TX or RX buffer is submitted; these are hardware-owned link descriptors.
static NTSTATUS NcmProbeIdleLinks(NDIS_HANDLE adapter, NcmMhiContexts *contexts,
                                  NcmQmiWireEvidence *wire)
{
    enum { RingOffset = 0x360000, BankStart = 0x3a0000,
           RingEntries = 32768, DescriptorBytes = 128 };
    PHYSICAL_ADDRESS base;
    ULONGLONG length, ring, bank;
    ULONG bankOffset, original, selected;
    uint32_t count;
    PUCHAR map, regs, ptrRegs;
    NTSTATUS status;

    if (!contexts->dpArena || !wire || contexts->dpBytes < 0x7b0000)
        return STATUS_INVALID_PARAMETER;
    ring = contexts->dpDevice + RingOffset;
    bank = (contexts->dpDevice + BankStart + 127) & ~127ULL;
    bankOffset = (ULONG)(bank - contexts->dpDevice);
    if ((ring & 7) ||
        bankOffset > contexts->dpBytes ||
        (RingEntries - 1) * DescriptorBytes > contexts->dpBytes - bankOffset)
        return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(contexts->dpArena + RingOffset, RingEntries * sizeof(NcmDpLinkAddress));
    RtlZeroMemory(contexts->dpArena + bankOffset, (RingEntries - 1) * DescriptorBytes);
    if (NcmDpBuildIdleEntries((NcmDpLinkAddress *)(contexts->dpArena + RingOffset),
                              RingEntries, bank, contexts->dpBytes - bankOffset,
                              0, 1, &count))
        return STATUS_INVALID_PARAMETER;
    wire->idleRingAddressLow = (ULONG)ring;
    wire->idleBankAddressLow = (ULONG)bank;
    wire->idleEntries = count;
    status = NcmLocateBar0(adapter, &base, &length);
    if (!NT_SUCCESS(status))
        return status;
    if (length < 0x100000)
        return STATUS_BUFFER_TOO_SMALL;
    map = MmMapIoSpaceEx(base, 0x100000, PAGE_READWRITE | PAGE_NOCACHE);
    if (!map)
        return STATUS_INSUFFICIENT_RESOURCES;
    original = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    if (original == MAXULONG) {
        MmUnmapIoSpace(map, 0x100000);
        return STATUS_DEVICE_NOT_CONNECTED;
    }
    selected = (original & ~0x3fu) | 0x40000014u;
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != selected) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto restore;
    }
    regs = map + 0x80000 + (0x00a34d3c & 0x7ffff);
    ptrRegs = map + 0x80000 + (0x00a370b8 & 0x7ffff);
    if (READ_REGISTER_ULONG((PULONG)(regs + 0x10)) & 0x40) {
        status = STATUS_DEVICE_BUSY;
        goto restore;
    }
    WRITE_REGISTER_ULONG((PULONG)regs, (ULONG)ring);
    WRITE_REGISTER_ULONG((PULONG)(regs + 4), (ULONG)(ring >> 32) | ((RingEntries * 2) << 8));
    WRITE_REGISTER_ULONG((PULONG)(regs + 8), 2);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x30), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x34), 0);
    // Unlike other source rings, WBM idle has no host remote-tail address.
    WRITE_REGISTER_ULONG((PULONG)ptrRegs, 0);
    WRITE_REGISTER_ULONG((PULONG)(ptrRegs + 4), 0);
    KeMemoryBarrier();
    // WBM idle additionally disables ring-ID checking (bit 0).
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x10), 0x43);
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)ptrRegs, count * 2);
    wire->idleReadback[0] = READ_REGISTER_ULONG((PULONG)regs);
    wire->idleReadback[1] = READ_REGISTER_ULONG((PULONG)(regs + 4));
    wire->idleReadback[2] = READ_REGISTER_ULONG((PULONG)(regs + 8));
    wire->idleReadback[3] = READ_REGISTER_ULONG((PULONG)(regs + 0x10));
    wire->idleReadback[4] = READ_REGISTER_ULONG((PULONG)(regs + 0x1c));
    wire->idleReadback[5] = READ_REGISTER_ULONG((PULONG)(regs + 0x20));
    wire->idleReadback[6] = READ_REGISTER_ULONG((PULONG)ptrRegs);
    wire->idleReadback[7] = READ_REGISTER_ULONG((PULONG)(ptrRegs + 4));
    status = wire->idleReadback[0] == (ULONG)ring &&
             wire->idleReadback[1] == ((ULONG)(ring >> 32) | ((RingEntries * 2) << 8)) &&
             wire->idleReadback[2] == 2 && (wire->idleReadback[3] & 0x43) == 0x43 &&
             wire->idleReadback[6] == count * 2
             ? STATUS_SUCCESS : STATUS_DEVICE_DATA_ERROR;
restore:
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), original);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != original)
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    MmUnmapIoSpace(map, 0x100000);
    return status;
}

// Configure additional production-sized rings, but publish no entries.
static NTSTATUS NcmProbeCommonRing(NDIS_HANDLE adapter, NcmMhiContexts *contexts,
                                   NcmQmiWireEvidence *wire, ULONG which)
{
    static const NcmDpRingType types[] = {
        NcmDpTxCompletion, NcmDpTxCompletion, NcmDpReoException,
        NcmDpReoReinject, NcmDpReoDestination, NcmDpTclData,
        NcmDpTclData, NcmDpRxRelease, NcmDpReoDestination,
        NcmDpReoDestination, NcmDpReoDestination, NcmDpReoDestination,
        NcmDpReoDestination, NcmDpReoDestination, NcmDpReoDestination
    };
    static const ULONG indices[] = {1, 2, 0, 0, 0, 1, 2, 0, 1, 2, 3, 4, 5, 6, 7};
    static const ULONG offsets[] = {
        0x10000, 0x110000, 0x210000, 0x211000, 0,
        0x224000, 0x228000, 0x22c000
    };
    NcmDpRingSpec spec;
    PHYSICAL_ADDRESS base;
    ULONGLONG length, ring, pointer;
    ULONG original, selected, configId, misc, *readback, arenaBytes, pointerOffset, ringOffset;
    NcmReoDestinationStorage storage;
    ULONGLONG arenaDevice;
    PUCHAR map, regs, ptrRegs, arena;
    NTSTATUS status;

    if (!contexts->dpArena || !wire || which >= RTL_NUMBER_OF(types))
        return STATUS_INVALID_PARAMETER;
    if (NcmDpCommonRingSpec(&spec, types[which], indices[which]))
        return STATUS_INVALID_PARAMETER;
    if (types[which] == NcmDpReoDestination) {
        if (NcmDpLocateReoStorage(indices[which], &storage))
            return STATUS_INVALID_PARAMETER;
        ringOffset = storage.ringOffset;
        pointerOffset = storage.producerOffset;
        arena = storage.extraArena ? contexts->dpExtraArena : contexts->dpArena;
        arenaBytes = storage.extraArena ? contexts->dpExtraBytes : contexts->dpBytes;
        arenaDevice = storage.extraArena ? contexts->dpExtraDevice : contexts->dpDevice;
    } else {
        ringOffset = offsets[which];
        pointerOffset = 0x223000 + which * sizeof(ULONG);
        arena = contexts->dpArena;
        arenaBytes = contexts->dpBytes;
        arenaDevice = contexts->dpDevice;
    }
    if (!arena || ringOffset > arenaBytes ||
        spec.ringBytes > arenaBytes - ringOffset ||
        pointerOffset > arenaBytes || sizeof(ULONG) > arenaBytes - pointerOffset)
        return STATUS_BUFFER_TOO_SMALL;
    ring = arenaDevice + ringOffset;
    pointer = arenaDevice + pointerOffset;
    if ((ring & 7) || (pointer & 3) || (ring >> 40) || (pointer >> 40))
        return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(arena + ringOffset, spec.ringBytes);
    RtlZeroMemory(arena + pointerOffset, sizeof(ULONG));
    status = NcmLocateBar0(adapter, &base, &length);
    if (!NT_SUCCESS(status))
        return status;
    if (length < 0x100000)
        return STATUS_BUFFER_TOO_SMALL;
    map = MmMapIoSpaceEx(base, 0x100000, PAGE_READWRITE | PAGE_NOCACHE);
    if (!map)
        return STATUS_INSUFFICIENT_RESOURCES;
    original = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    if (original == MAXULONG) {
        MmUnmapIoSpace(map, 0x100000);
        return STATUS_DEVICE_NOT_CONNECTED;
    }
    selected = (original & ~0x3fu) | 0x40000014u;
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != selected) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto restore;
    }
    regs = map + 0x80000 + (spec.location.r0 & 0x7ffff);
    ptrRegs = map + 0x80000 + (spec.location.r2 & 0x7ffff);
    if (READ_REGISTER_ULONG((PULONG)(regs + 0x10)) & 0x40) {
        status = STATUS_DEVICE_BUSY;
        goto restore;
    }
    configId = spec.entryBytes / 4;
    if (spec.location.isDestination)
        configId |= spec.location.ringId << 8;
    WRITE_REGISTER_ULONG((PULONG)regs, (ULONG)ring);
    WRITE_REGISTER_ULONG((PULONG)(regs + 4),
                         (ULONG)(ring >> 32) | ((spec.ringBytes / 4) << 8));
    WRITE_REGISTER_ULONG((PULONG)(regs + 8), configId);
    if (spec.location.isDestination) {
        WRITE_REGISTER_ULONG((PULONG)(regs + 0x24), 0);
        WRITE_REGISTER_ULONG((PULONG)(regs + 0x14), (ULONG)pointer);
        WRITE_REGISTER_ULONG((PULONG)(regs + 0x18), (ULONG)(pointer >> 32));
        misc = 0x40;
    } else {
        WRITE_REGISTER_ULONG((PULONG)(regs + 0x30), 0);
        WRITE_REGISTER_ULONG((PULONG)(regs + 0x34), 0);
        WRITE_REGISTER_ULONG((PULONG)(regs + 0x1c), (ULONG)pointer);
        WRITE_REGISTER_ULONG((PULONG)(regs + 0x20), (ULONG)(pointer >> 32));
        misc = 0x42;
    }
    WRITE_REGISTER_ULONG((PULONG)ptrRegs, 0);
    WRITE_REGISTER_ULONG((PULONG)(ptrRegs + 4), 0);
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x10), misc);
    readback = wire->commonRingReadback[which];
    readback[0] = READ_REGISTER_ULONG((PULONG)regs);
    readback[1] = READ_REGISTER_ULONG((PULONG)(regs + 4));
    readback[2] = READ_REGISTER_ULONG((PULONG)(regs + 8));
    readback[3] = READ_REGISTER_ULONG((PULONG)(regs + 0x10));
    readback[4] = READ_REGISTER_ULONG((PULONG)(regs + (spec.location.isDestination ? 0x14 : 0x1c)));
    readback[5] = READ_REGISTER_ULONG((PULONG)(regs + (spec.location.isDestination ? 0x18 : 0x20)));
    status = readback[0] == (ULONG)ring &&
             readback[1] == ((ULONG)(ring >> 32) | ((spec.ringBytes / 4) << 8)) &&
             readback[2] == configId && (readback[3] & misc) == misc &&
             readback[4] == (ULONG)pointer && readback[5] == (ULONG)(pointer >> 32)
             ? STATUS_SUCCESS : STATUS_DEVICE_DATA_ERROR;
restore:
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), original);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != original)
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    MmUnmapIoSpace(map, 0x100000);
    return status;
}

// Populate only the device PPT with addresses of zeroed SPT pages. Cookie
// conversion remains disabled; the SPTs contain no host descriptor pointers.
static NTSTATUS NcmProbeCookiePages(NDIS_HANDLE adapter, NcmMhiContexts *contexts,
                                     NcmQmiWireEvidence *wire)
{
    enum { SptStart = 0x245000, Pages = 280, PageBytes = 4096 };
    PHYSICAL_ADDRESS base;
    ULONGLONG length, cmem, cmemBytes, spt;
    ULONG sptOffset, original, selected, i, expected, actual, mismatches = 0;
    PUCHAR map, ppt;
    NTSTATUS status;

    if (!wire || wire->targetDeviceMemoryTlvBytes != 64 || !contexts->dpArena)
        return STATUS_INVALID_PARAMETER;
    cmem = (ULONGLONG)NcmReadLe32(wire->targetDeviceMemoryTlv) |
           ((ULONGLONG)NcmReadLe32(wire->targetDeviceMemoryTlv + 4) << 32);
    cmemBytes = (ULONGLONG)NcmReadLe32(wire->targetDeviceMemoryTlv + 8) |
                ((ULONGLONG)NcmReadLe32(wire->targetDeviceMemoryTlv + 12) << 32);
    if (!cmem || cmem > MAXULONG || (cmem & 3) || cmemBytes < Pages * 4 ||
        (cmem & 0x7ffff) + Pages * 4 > 0x80000)
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    spt = (contexts->dpDevice + SptStart + PageBytes - 1) & ~(ULONGLONG)(PageBytes - 1);
    sptOffset = (ULONG)(spt - contexts->dpDevice);
    if (sptOffset > contexts->dpBytes || Pages * PageBytes > contexts->dpBytes - sptOffset ||
        spt + Pages * PageBytes - 1 > MAXULONG)
        return STATUS_BUFFER_TOO_SMALL;
    RtlZeroMemory(contexts->dpArena + sptOffset, Pages * PageBytes);
    status = NcmLocateBar0(adapter, &base, &length);
    if (!NT_SUCCESS(status))
        return status;
    if (length < 0x100000)
        return STATUS_BUFFER_TOO_SMALL;
    map = MmMapIoSpaceEx(base, 0x100000, PAGE_READWRITE | PAGE_NOCACHE);
    if (!map)
        return STATUS_INSUFFICIENT_RESOURCES;
    original = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    if (original == MAXULONG) {
        MmUnmapIoSpace(map, 0x100000);
        return STATUS_DEVICE_NOT_CONNECTED;
    }
    // Never replace PPT entries while hardware cookie conversion is active.
    selected = (original & ~0x3fu) | 0x40000014u;
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != selected) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto restore;
    }
    wire->cmemReoConfigBefore = READ_REGISTER_ULONG(
        (PULONG)(map + 0x80000 + (0x00a38054 & 0x7ffff)));
    wire->cmemWbmConfigBefore = READ_REGISTER_ULONG(
        (PULONG)(map + 0x80000 + (0x00a34094 & 0x7ffff)));
    wire->cmemReoBaseBefore = READ_REGISTER_ULONG(
        (PULONG)(map + 0x80000 + (0x00a38050 & 0x7ffff)));
    wire->cmemWbmBaseBefore = READ_REGISTER_ULONG(
        (PULONG)(map + 0x80000 + (0x00a34040 & 0x7ffff)));
    if (wire->cmemReoConfigBefore == MAXULONG ||
        wire->cmemWbmConfigBefore == MAXULONG ||
        wire->cmemReoBaseBefore != 0 ||
        (wire->cmemWbmConfigBefore & (1u << 8))) {
        status = STATUS_DEVICE_BUSY;
        selected = (original & ~0x3fu) | 0x40000000u | ((ULONG)(cmem >> 19) & 0x3f);
        WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
        if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) == selected) {
            ppt = map + 0x80000 + ((ULONG)cmem & 0x7ffff);
            for (i = 0; i < RTL_NUMBER_OF(wire->cmemSample); ++i)
                wire->cmemSample[i] = READ_REGISTER_ULONG((PULONG)(ppt + i * 4));
        } else {
            status = STATUS_DEVICE_CONFIGURATION_ERROR;
        }
        goto restore;
    }
    // This diagnostic has published no RX buffers or REO commands. When
    // REO's CMEM base is zero and WBM conversion is off, disable the REO
    // default global bit before populating the reported CMEM table. Leave it
    // disabled through the subsequent SoC reset; never activate conversion
    // while the SPTs contain no descriptor pointers.
    WRITE_REGISTER_ULONG((PULONG)(map + 0x80000 + (0x00a38054 & 0x7ffff)),
                         wire->cmemReoConfigBefore & ~((1u << 20) | (1u << 19)));
    wire->cmemReoConfigDisabled = READ_REGISTER_ULONG(
        (PULONG)(map + 0x80000 + (0x00a38054 & 0x7ffff)));
    if (wire->cmemReoConfigDisabled & ((1u << 20) | (1u << 19))) {
        status = STATUS_DEVICE_BUSY;
        goto restore;
    }
    selected = (original & ~0x3fu) | 0x40000000u | ((ULONG)(cmem >> 19) & 0x3f);
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != selected) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto restore;
    }
    ppt = map + 0x80000 + ((ULONG)cmem & 0x7ffff);
    wire->cmemSptAddressLow = (ULONG)spt;
    wire->cmemFirstBefore = READ_REGISTER_ULONG((PULONG)ppt);
    wire->cmemLastBefore = READ_REGISTER_ULONG((PULONG)(ppt + (Pages - 1) * 4));
    KeMemoryBarrier();
    for (i = 0; i < Pages; ++i)
        WRITE_REGISTER_ULONG((PULONG)(ppt + i * 4), (ULONG)((spt + i * PageBytes) >> 12));
    for (i = 0; i < Pages; ++i) {
        expected = (ULONG)((spt + i * PageBytes) >> 12);
        actual = READ_REGISTER_ULONG((PULONG)(ppt + i * 4));
        if (actual != expected)
            ++mismatches;
    }
    wire->cmemPagesWritten = Pages;
    wire->cmemFirstAfter = READ_REGISTER_ULONG((PULONG)ppt);
    wire->cmemLastAfter = READ_REGISTER_ULONG((PULONG)(ppt + (Pages - 1) * 4));
    wire->cmemMismatchCount = mismatches;
    status = mismatches ? STATUS_DEVICE_DATA_ERROR : STATUS_SUCCESS;
restore:
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), original);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != original)
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    MmUnmapIoSpace(map, 0x100000);
    return status;
}

// Enable the reference WCN7850 conversion configuration while all TX/RX
// data rings remain empty. No SPT descriptor pointer is published here.
static NTSTATUS NcmProbeCookieConfig(NDIS_HANDLE adapter, NcmQmiWireEvidence *wire)
{
    enum { CommonConfig = 0x51310, ReoConfig = 0x1d1310, WbmEnable = 0x13a };
    PHYSICAL_ADDRESS base;
    ULONGLONG length;
    ULONG cmem, original, selected, wbm2, wbmEnable, i;
    PUCHAR map, reo, wbm;
    NTSTATUS status;
    static const ULONG offsets[] = {0, 4, 0x10, 0x14, 0x60, 0x64};

    if (!wire || wire->cmemProbeStatus != STATUS_SUCCESS ||
        wire->cmemPagesWritten != 280 || wire->cmemMismatchCount)
        return STATUS_INVALID_PARAMETER;
    cmem = NcmReadLe32(wire->targetDeviceMemoryTlv);
    status = NcmLocateBar0(adapter, &base, &length);
    if (!NT_SUCCESS(status))
        return status;
    if (length < 0x100000)
        return STATUS_BUFFER_TOO_SMALL;
    map = MmMapIoSpaceEx(base, 0x100000, PAGE_READWRITE | PAGE_NOCACHE);
    if (!map)
        return STATUS_INSUFFICIENT_RESOURCES;
    original = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    if (original == MAXULONG) {
        MmUnmapIoSpace(map, 0x100000);
        return STATUS_DEVICE_NOT_CONNECTED;
    }
    selected = (original & ~0x3fu) | 0x40000014u;
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != selected) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto restore;
    }
    reo = map + 0x80000 + (0x00a38050 & 0x7ffff);
    wbm = map + 0x80000 + (0x00a34040 & 0x7ffff);
    if ((READ_REGISTER_ULONG((PULONG)(reo + 4)) & ((1u << 20) | (1u << 19))) ||
        (READ_REGISTER_ULONG((PULONG)(wbm + 0x54)) & (1u << 8))) {
        status = STATUS_DEVICE_BUSY;
        goto restore;
    }
    wbm2 = READ_REGISTER_ULONG((PULONG)(wbm + 0x50));
    wbmEnable = READ_REGISTER_ULONG((PULONG)(wbm + 0x54));
    if (wbm2 == MAXULONG || wbmEnable == MAXULONG) {
        status = STATUS_DEVICE_NOT_CONNECTED;
        goto restore;
    }
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)reo, cmem);
    WRITE_REGISTER_ULONG((PULONG)(reo + 4), ReoConfig);
    WRITE_REGISTER_ULONG((PULONG)wbm, cmem);
    WRITE_REGISTER_ULONG((PULONG)(wbm + 4), CommonConfig);
    WRITE_REGISTER_ULONG((PULONG)(wbm + 0x50), wbm2 | 0x0b);
    WRITE_REGISTER_ULONG((PULONG)(wbm + 0x54), wbmEnable | WbmEnable);
    wire->cookieConfigReadback[0] = READ_REGISTER_ULONG((PULONG)reo);
    wire->cookieConfigReadback[1] = READ_REGISTER_ULONG((PULONG)(reo + 4));
    for (i = 2; i < RTL_NUMBER_OF(offsets); ++i)
        wire->cookieConfigReadback[i] = READ_REGISTER_ULONG(
            (PULONG)(wbm + offsets[i] - 0x10));
    status = wire->cookieConfigReadback[0] == cmem &&
             wire->cookieConfigReadback[1] == ReoConfig &&
             wire->cookieConfigReadback[2] == cmem &&
             wire->cookieConfigReadback[3] == CommonConfig &&
             (wire->cookieConfigReadback[4] & 0x0b) == 0x0b &&
             (wire->cookieConfigReadback[5] & WbmEnable) == WbmEnable
             ? STATUS_SUCCESS : STATUS_DEVICE_DATA_ERROR;
restore:
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), original);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != original)
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    MmUnmapIoSpace(map, 0x100000);
    return status;
}

enum { NcmRxBufferBytes = 2048, NcmRxRefillOffset = 0x61000,
       NcmRxRefillHead = 0x62000, NcmRxRefillTail = 0x62004 };

// Construct an LMAC RX refill ring without publishing its producer pointer.
static NTSTATUS NcmPrepareRxRing(NcmMhiContexts *contexts, NcmQmiWireEvidence *wire,
                                 NcmRxRecord records[NcmRxBufferCount])
{
    enum { BuffersOffset = 0x70000, RxPptIndex = 256 };
    ULONGLONG buffers, sptAddress, sptOffset, bufferOffset;
    NcmDpLinkAddress *ring;
    uint64_t *spt;
    ULONG i;

    if (!contexts->dpArena || !contexts->dpExtraArena || !wire ||
        wire->cookieConfigStatus != STATUS_SUCCESS || wire->cmemPagesWritten != 280)
        return STATUS_INVALID_PARAMETER;
    sptAddress = wire->cmemSptAddressLow;
    if (sptAddress < contexts->dpDevice)
        return STATUS_INVALID_PARAMETER;
    sptOffset = sptAddress - contexts->dpDevice + RxPptIndex * 4096ULL;
    if (sptOffset > contexts->dpBytes || 4096 > contexts->dpBytes - sptOffset)
        return STATUS_BUFFER_TOO_SMALL;
    buffers = (contexts->dpExtraDevice + BuffersOffset + 127) & ~127ULL;
    bufferOffset = buffers - contexts->dpExtraDevice;
    if (bufferOffset > contexts->dpExtraBytes ||
        NcmRxBufferCount * NcmRxBufferBytes > contexts->dpExtraBytes - bufferOffset)
        return STATUS_BUFFER_TOO_SMALL;
    ring = (NcmDpLinkAddress *)(contexts->dpExtraArena + NcmRxRefillOffset);
    spt = (uint64_t *)(contexts->dpArena + (SIZE_T)sptOffset);
    RtlZeroMemory(contexts->dpExtraArena + (SIZE_T)bufferOffset, NcmRxBufferCount * NcmRxBufferBytes);
    if (NcmRxPrepare(ring, NcmRxRefillEntries, records, spt, NcmRxBufferCount,
                     buffers, NcmRxBufferBytes, RxPptIndex, 6))
        return STATUS_INVALID_PARAMETER;
    for (i = 0; i < NcmRxBufferCount; ++i) {
        if (!spt[i] || NcmRxFindRecord(records, NcmRxBufferCount, &ring[i], spt[i]) != (int)i)
            return STATUS_DEVICE_DATA_ERROR;
    }
    wire->rxRingDeviceLow = (ULONG)(contexts->dpExtraDevice + NcmRxRefillOffset);
    wire->rxBuffersDeviceLow = (ULONG)buffers;
    wire->rxPreparedCount = NcmRxBufferCount;
    wire->rxFirstDescriptor[0] = ring[0].addressLow;
    wire->rxFirstDescriptor[1] = ring[0].addressInfo;
    wire->rxLastDescriptor[0] = ring[NcmRxBufferCount - 1].addressLow;
    wire->rxLastDescriptor[1] = ring[NcmRxBufferCount - 1].addressInfo;
    KeMemoryBarrier();
    return STATUS_SUCCESS;
}

// Probe only CE0's host-to-target source ring. Its 16 descriptors remain
// empty, so this test sends no packets. Ring and remote pointer live inside
// the already-owned common buffer, which is retained unless SoC reset succeeds.
static NTSTATUS NcmProbeCeSourceEmpty(NDIS_HANDLE adapter, NcmMhiContexts *contexts,
                                      NcmQmiWireEvidence *wire, ULONG ce)
{
    enum { Ce0RingOffset = 0x40000, Ce0PointerOffset = 0x41000,
           Ce3RingOffset = 0x56000, Ce3PointerOffset = 0x57000 };
    static const ULONG offsets[] = {0, 4, 8, 0x10, 0x1c, 0x20, 0x400, 0x404};
    PHYSICAL_ADDRESS base;
    ULONGLONG length, ring, pointer;
    PUCHAR map, regs;
    ULONG original, selected, i, ringOffset, pointerOffset, ringBytes, *readback;
    NTSTATUS status;

    C_ASSERT(NcmMhiArenaBytes <= Ce0RingOffset);
    C_ASSERT(Ce0RingOffset + 16 * 16 <= Ce0PointerOffset);
    C_ASSERT(Ce3RingOffset + 32 * 16 <= Ce3PointerOffset);
    C_ASSERT(Ce3PointerOffset + sizeof(ULONG) <= NcmMhiRddmVectorOffset);
    if (!contexts->arena || !wire || (ce != 0 && ce != 3))
        return STATUS_INVALID_PARAMETER;
    ringOffset = ce == 0 ? Ce0RingOffset : Ce3RingOffset;
    pointerOffset = ce == 0 ? Ce0PointerOffset : Ce3PointerOffset;
    ringBytes = (ce == 0 ? 16u : 32u) * 16u;
    readback = ce == 0 ? wire->ce0Readback : wire->ce3Readback;
    ring = contexts->device + ringOffset;
    pointer = contexts->device + pointerOffset;
    if ((ring & 7) || (pointer & 3) || (ring >> 40) || (pointer >> 40))
        return STATUS_INVALID_PARAMETER;
    status = NcmLocateBar0(adapter, &base, &length);
    if (!NT_SUCCESS(status))
        return status;
    if (length < 0x100000)
        return STATUS_BUFFER_TOO_SMALL;
    map = MmMapIoSpaceEx(base, 0x100000, PAGE_READWRITE | PAGE_NOCACHE);
    if (!map)
        return STATUS_INSUFFICIENT_RESOURCES;
    regs = map + 0x80000 + ce * 0x2000;
    original = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    if (original == MAXULONG) {
        MmUnmapIoSpace(map, 0x100000);
        return STATUS_DEVICE_NOT_CONNECTED;
    }
    selected = (original & ~0x3fu) | 0x40000037u;
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != selected) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto restore;
    }
    // Do not overwrite a ring that was enabled by firmware or another owner.
    if (READ_REGISTER_ULONG((PULONG)(regs + 0x10)) & 0x40) {
        status = STATUS_DEVICE_BUSY;
        goto restore;
    }
    RtlZeroMemory(contexts->arena + ringOffset, ringBytes);
    RtlZeroMemory(contexts->arena + pointerOffset, sizeof(ULONG));
    if (ce == 0) {
        wire->ce0RingAddressLow = (ULONG)ring;
        wire->ce0PointerAddressLow = (ULONG)pointer;
    } else {
        wire->ce3RingAddressLow = (ULONG)ring;
        wire->ce3PointerAddressLow = (ULONG)pointer;
    }
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x00), (ULONG)ring);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x04),
                         (ULONG)(ring >> 32) | ((ringBytes / 4) << 8));
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x08), 4);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x30), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x34), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x1c), (ULONG)pointer);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x20), (ULONG)(pointer >> 32));
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x400), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x404), 0);
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x10), 0x42);
    for (i = 0; i < RTL_NUMBER_OF(offsets); ++i)
        readback[i] = READ_REGISTER_ULONG((PULONG)(regs + offsets[i]));
    status = readback[0] == (ULONG)ring &&
             readback[1] == ((ULONG)(ring >> 32) | ((ringBytes / 4) << 8)) &&
             readback[2] == 4 &&
             (readback[3] & 0x42) == 0x42 &&
             readback[4] == (ULONG)pointer &&
             readback[5] == (ULONG)(pointer >> 32)
             ? STATUS_SUCCESS : STATUS_DEVICE_DATA_ERROR;
restore:
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), original);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != original)
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    MmUnmapIoSpace(map, 0x100000);
    return status;
}

// Limited, polling-only CE2 receive probe. It owns all DMA memory and posts
// 30 buffers in a 32-entry ring; the firmware and CE0 are reset before free.
static VOID NcmTrackWmiCredits(NcmQmiWireEvidence *wire, const UCHAR *frame, ULONG bytes)
{
    uint32_t credits = wire->wmiCreditsAvailable, reports = wire->wmiCreditReports;
    UCHAR endpoint = (UCHAR)((NcmReadLe32(wire->wmiConnectResponse + 12) >> 8) & 0xffu);
    if (NcmHtcApplyCredits(frame, bytes, endpoint, &credits, &reports)) {
        wire->wmiCreditParseErrors++;
        return;
    }
    wire->wmiCreditsAvailable = credits;
    wire->wmiCreditReports = reports;
}

// Send a diagnostic WMI_INIT after validating captured capabilities and
// prepared host resources. Success means READY was received, not that
// the Windows interface or datapath is operational.
static VOID NcmProbeWmiInit(NcmMhiContexts *contexts, NcmQmiWireEvidence *wire,
                            PUCHAR map, volatile ULONG *remoteWords,
                            volatile ULONG *statusWords, ULONG *nextCursor,
                            volatile LONG *stopFlag)
{
    enum { BufferOffset = 0x45000, BufferBytes = 2048, Posted = 30, Entries = 32,
           TxOffset = 0x55000 + 192 };
    uint32_t message[NcmWmiInitWords + 3];
    ULONG *ce3 = (ULONG *)(contexts->arena + 0x56000);
    ULONGLONG dma = contexts->device + TxOffset, started;
    ULONG endpoint, head, bytes, i, next = *nextCursor;

    wire->wmiInitProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    if (wire->wmiEventCount < 4 || wire->idleEntries != 32767 ||
        wire->cmemPagesWritten != 280 || wire->cmemMismatchCount ||
        wire->cookieConfigStatus != STATUS_SUCCESS ||
        wire->rxPrepareStatus != STATUS_SUCCESS || wire->rxPreparedCount != 256 ||
        !wire->wmiCreditsAvailable || wire->wmiCreditParseErrors ||
        wire->wmiEventLengths[1] < 92 ||
        (NcmReadLe32(wire->wmiEvents[1] + 8) & 0xffffffu) != 1 ||
        NcmReadLe32(wire->wmiEvents[1] + 12) != 0x00200080 ||
        NcmReadLe32(wire->wmiEvents[1] + 52) != 2 ||
        NcmReadLe32(wire->wmiEvents[1] + 88) != 0)
        return;
    for (i = 0; i < RTL_NUMBER_OF(wire->commonRingStatus); ++i) {
        if (wire->commonRingStatus[i] != STATUS_SUCCESS ||
            !wire->commonRingReadback[i][0])
            return;
    }
    endpoint = (NcmReadLe32(wire->wmiConnectResponse + 12) >> 8) & 0xffu;
    if (!endpoint || (NcmReadLe32(wire->wmiConnectResponse + 12) >> 16) < sizeof(message) - 8 ||
        NcmWmiBuildInit(message + 3, NcmWmiInitWords, 2, 0, 0))
        return;
    message[0] = ((sizeof(message) - 8) << 16) | 0x100u | endpoint;
    message[1] = 0;
    message[2] = 1; // WMI_INIT_CMDID
    C_ASSERT(TxOffset + sizeof(message) <= 0x56000);
    RtlCopyMemory(contexts->arena + TxOffset, message, sizeof(message));
    ce3[0] = (ULONG)dma;
    ce3[1] = (ULONG)(dma >> 32) | ((ULONG)sizeof(message) << 16);
    ce3[2] = endpoint;
    ce3[3] = 0;
    --wire->wmiCreditsAvailable;
    wire->wmiInitProbeStatus = (ULONG)STATUS_IO_TIMEOUT;
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(map + 0x908), 4);
    started = KeQueryInterruptTime();
    do {
        if (stopFlag && *stopFlag) {
            wire->wmiInitProbeStatus = (ULONG)STATUS_CANCELLED;
            break;
        }
        KeMemoryBarrier();
        wire->wmiInitTxTail = *(volatile ULONG *)(contexts->arena + 0x57000);
        head = remoteWords[1];
        wire->wmiInitRxHead = head;
        if (head >= Entries * 4 || (head % 4)) {
            wire->wmiInitProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
            break;
        }
        while (head > next * 4 && next < Posted) {
            PUCHAR frame;
            ULONG eventId;
            bytes = statusWords[next * 4] >> 16;
            if (bytes < 8 || bytes > BufferBytes) {
                wire->wmiInitProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                break;
            }
            frame = contexts->arena + BufferOffset + next * BufferBytes;
            NcmTrackWmiCredits(wire, frame, bytes);
            eventId = bytes >= 12 ? NcmReadLe32(frame + 8) & 0xffffffu : MAXULONG;
            if (wire->wmiInitReceivedCount < RTL_NUMBER_OF(wire->postInitEventIds)) {
                wire->postInitEventIds[wire->wmiInitReceivedCount] = eventId;
                wire->postInitEventLengths[wire->wmiInitReceivedCount] = bytes;
                RtlCopyMemory(wire->postInitEvents[wire->wmiInitReceivedCount], frame, bytes);
            }
            wire->wmiInitLastEventId = eventId;
            wire->wmiInitFrameBytes = bytes;
            RtlCopyMemory(wire->wmiInitFrame, frame, bytes);
            wire->wmiInitReceivedCount++;
            ++next;
            KeMemoryBarrier();
            WRITE_REGISTER_ULONG((PULONG)(map + 0x904), next * 4);
            if ((NcmReadLe32(frame) & 0xffu) == endpoint && eventId == 2) {
                wire->wmiInitProbeStatus =
                    bytes >= 52 && (NcmReadLe32(frame + 12) >> 16) == 0x23 &&
                    (NcmReadLe32(frame + 12) & 0xffffu) >= 36 &&
                    NcmReadLe32(frame + 48) == 0
                    ? STATUS_SUCCESS : (ULONG)STATUS_DEVICE_DATA_ERROR;
                break;
            }
        }
        if (wire->wmiInitProbeStatus != (ULONG)STATUS_IO_TIMEOUT)
            break;
        NcmDelayMs(1);
    } while (KeQueryInterruptTime() - started < 5000ULL * 10000);
    *nextCursor = next;
}

// One additional WMI credit remains after INIT. Echo validates the
// initialized command path; no scan, radio or association is requested.
static VOID NcmProbePostInitEcho(NcmMhiContexts *contexts, NcmQmiWireEvidence *wire,
                                 PUCHAR map, volatile ULONG *remoteWords,
                                 volatile ULONG *statusWords, ULONG *nextCursor,
                                 volatile LONG *stopFlag)
{
    enum { BufferOffset = 0x45000, BufferBytes = 2048, Posted = 30,
           TxOffset = 0x55400 };
    ULONG msg[] = {0x000c0100, 0x100, 0x0001d001, 0x00950004, 0x86501234};
    ULONG *ce3 = (ULONG *)(contexts->arena + 0x56000) + 4;
    ULONGLONG dma = contexts->device + TxOffset, started;
    ULONG endpoint, head, next = *nextCursor, bytes;

    wire->wmiPostEchoStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    if (wire->wmiInitProbeStatus != STATUS_SUCCESS || wire->wmiInitTxTail != 4 ||
        !wire->wmiCreditsAvailable || wire->wmiCreditParseErrors)
        return;
    endpoint = (NcmReadLe32(wire->wmiConnectResponse + 12) >> 8) & 0xffu;
    if (!endpoint)
        return;
    msg[0] |= endpoint;
    RtlCopyMemory(contexts->arena + TxOffset, msg, sizeof(msg));
    ce3[0] = (ULONG)dma;
    ce3[1] = (ULONG)(dma >> 32) | ((ULONG)sizeof(msg) << 16);
    ce3[2] = endpoint;
    ce3[3] = 0;
    --wire->wmiCreditsAvailable;
    wire->wmiPostEchoStatus = (ULONG)STATUS_IO_TIMEOUT;
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(map + 0x908), 8);
    started = KeQueryInterruptTime();
    do {
        if (stopFlag && *stopFlag) {
            wire->wmiPostEchoStatus = (ULONG)STATUS_CANCELLED;
            break;
        }
        KeMemoryBarrier();
        wire->wmiPostEchoTail = *(volatile ULONG *)(contexts->arena + 0x57000);
        head = remoteWords[1];
        wire->wmiPostEchoHead = head;
        if (head >= 32 * 4 || (head % 4)) {
            wire->wmiPostEchoStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
            break;
        }
        while (head > next * 4 && next < Posted) {
            PUCHAR frame = contexts->arena + BufferOffset + next * BufferBytes;
            bytes = statusWords[next * 4] >> 16;
            if (bytes < 8 || bytes > BufferBytes) {
                wire->wmiPostEchoStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                break;
            }
            if (wire->postEchoCapturedCount < RTL_NUMBER_OF(wire->postEchoLengths)) {
                ULONG slot = wire->postEchoCapturedCount++;
                wire->postEchoLengths[slot] = min(bytes, sizeof(wire->postEchoFrames[slot]));
                RtlCopyMemory(wire->postEchoFrames[slot], frame, wire->postEchoLengths[slot]);
            }
            NcmTrackWmiCredits(wire, frame, bytes);
            if (bytes >= 20 && (NcmReadLe32(frame) & 0xffu) == endpoint &&
                (NcmReadLe32(frame + 8) & 0xffffffu) == 0x1d001u &&
                NcmReadLe32(frame + 12) == 0x00360004u &&
                NcmReadLe32(frame + 16) == msg[4]) {
                wire->wmiPostEchoBytes = min(bytes, sizeof(wire->wmiPostEchoFrame));
                RtlCopyMemory(wire->wmiPostEchoFrame, frame, wire->wmiPostEchoBytes);
                wire->wmiPostEchoStatus = STATUS_SUCCESS;
            }
            ++next;
            KeMemoryBarrier();
            WRITE_REGISTER_ULONG((PULONG)(map + 0x904), next * 4);
            if (wire->wmiPostEchoStatus != (ULONG)STATUS_IO_TIMEOUT)
                break;
        }
        if (wire->wmiPostEchoStatus != (ULONG)STATUS_IO_TIMEOUT)
            break;
        NcmDelayMs(1);
    } while (KeQueryInterruptTime() - started < 5000ULL * 10000);
    *nextCursor = next;
}

static int NcmSendWmiProbe(NcmMhiContexts *contexts, NcmQmiWireEvidence *wire,
                           PUCHAR map, ULONG endpoint, ULONG slot, ULONG offset,
                           ULONG command, const uint32_t *payload, ULONG words)
{
    ULONG *frame, *desc;
    ULONGLONG dma;
    ULONG bytes = (words + 3) * sizeof(ULONG);
    if (!wire->wmiCreditsAvailable || wire->wmiCreditParseErrors ||
        slot >= 32 || offset < 0x55000 || offset > 0x56000 ||
        bytes > 0x56000 - offset || !payload)
        return -1;
    frame = (ULONG *)(contexts->arena + offset);
    frame[0] = ((bytes - 8) << 16) | 0x100 | endpoint;
    frame[1] = slot << 8;
    frame[2] = command;
    RtlCopyMemory(frame + 3, payload, words * sizeof(ULONG));
    dma = contexts->device + offset;
    desc = (ULONG *)(contexts->arena + 0x56000) + slot * 4;
    desc[0] = (ULONG)dma;
    desc[1] = (ULONG)(dma >> 32) | (bytes << 16);
    desc[2] = endpoint;
    desc[3] = 0;
    --wire->wmiCreditsAvailable;
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(map + 0x908), ((slot + 1) % 32) * 4);
    return 0;
}

typedef struct {
    ULONG descriptors;
    ULONG statuses;
    ULONG remote;
    ULONG buffers;
    ULONG producerRegister;
    ULONG consumerRegister;
} NcmCeRxLayout;

static const NcmCeRxLayout NcmCe1Layout = {0xf0000, 0xf1000, 0xf3000, 0xf4000, 0x90c, 0x910};
static const NcmCeRxLayout NcmCe2Layout = {0x42000, 0x43000, 0x44000, 0x45000, 0x900, 0x904};

// Inspect one completion without returning the buffer to the device. The
// caller must serialize the ring and finish using the view before recycling.
static int NcmCeRxNext(PUCHAR arena, const NcmCeRxLayout *layout, NcmCeRxState *rx,
                        ULONG head, uint32_t *bufferIndex, PUCHAR *frame, ULONG *bytes)
{
    int available = NcmCeRxPeek(rx, head, bufferIndex);
    const volatile ULONG *statusWords = (const volatile ULONG *)(arena + layout->statuses);
    uint32_t length;
    if (available != 1)
        return available;
    if (NcmCeRxCompletionLength(statusWords[rx->consumer * 4], &length))
        return -1;
    *bytes = length;
    *frame = arena + layout->buffers + *bufferIndex * 2048;
    return 1;
}

// Repost one completed CE buffer. The caller must serialize service and must
// have finished reading the frame. Failure does not revoke device DMA access.
static int NcmCeRxRecycle(PUCHAR arena, ULONGLONG device, PUCHAR map,
                           const NcmCeRxLayout *layout, NcmCeRxState *rx, ULONG bufferIndex)
{
    ULONG *descs = (ULONG *)(arena + layout->descriptors);
    volatile ULONG *statusWords = (volatile ULONG *)(arena + layout->statuses);
    ULONG oldConsumer = rx->consumer;
    uint32_t slot;
    ULONGLONG addr;
    if (NcmCeRxAdvance(rx, bufferIndex, &slot))
        return -1;
    statusWords[oldConsumer * 4] &= 0xffffu;
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(map + layout->consumerRegister), rx->consumer * 4);
    addr = device + layout->buffers + bufferIndex * 2048;
    descs[slot * 2] = (ULONG)addr;
    descs[slot * 2 + 1] = (ULONG)(addr >> 32);
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(map + layout->producerRegister), rx->producer * 2);
    return 0;
}

// Passive scan of 2.4-GHz channels 1-11, gated by the captured world
// regulatory rules. This test does not request probe transmissions.
static ULONG NcmProbePassiveScan(NcmMhiContexts *contexts, NcmQmiWireEvidence *wire,
                                 PUCHAR map, volatile ULONG *remoteWords,
                                 volatile ULONG *statusWords, ULONG *nextCursor,
                                 ULONG endpoint, volatile LONG *stopFlag,
                                 NcmCeRxState *rxState)
{
    uint32_t power[NcmScanChannels], list[NcmScanListWords], scan[NcmScanStartWords], pdev;
    ULONG i, next = *nextCursor, head, bytes, sent = 0;
    ULONG *rxDescriptors = (ULONG *)(contexts->arena + 0x42000);
    ULONGLONG started;

    wire->scanProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    if (wire->wmiInitReceivedCount < 3 ||
        NcmWmiFindSinglePdev(wire->wmiEvents[2], wire->wmiEventLengths[2], &pdev, NULL))
        return 0;
    for (i = 0; i < NcmScanChannels; ++i) {
        if (NcmWmiRegAllows(wire->postInitEvents[2], wire->postInitEventLengths[2],
                            2412 + i * 5, &power[i]))
            return 0;
    }
    if (NcmWmiBuildScanList(list, NcmScanListWords, pdev, power) ||
        NcmWmiBuildPassiveScan(scan, NcmScanStartWords))
        return 0;
    if (NcmCeRxAdopt(rxState, 32, next))
        return 0;
    // Every status already returned before this point corresponded to
    // the identically indexed initial CE2 buffer. Repost those buffers in
    // free source-ring slots before starting a potentially long scan.
    for (i = 0; i < next; ++i)
        statusWords[i * 4] &= 0xffffu;
    for (i = 0; i < next; ++i) {
        ULONG slot = (30 + i) % 32;
        ULONGLONG addr = contexts->device + 0x45000 + i * 2048;
        rxDescriptors[slot * 2] = (ULONG)addr;
        rxDescriptors[slot * 2 + 1] = (ULONG)(addr >> 32);
        wire->scanBuffersRecycled++;
    }
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(map + 0x900), rxState->producer * 2);
    if (NcmSendWmiProbe(contexts, wire, map, endpoint, 3, 0x55800,
                        0x3003, list, NcmScanListWords))
        return 3; // CE2 ownership changed; caller must reset, not use old cursor.
    sent = 1;
    wire->scanProbeStatus = (ULONG)STATUS_IO_TIMEOUT;
    started = KeQueryInterruptTime();
    do {
        if (stopFlag && *stopFlag) {
            wire->scanProbeStatus = (ULONG)STATUS_CANCELLED;
            break;
        }
        KeMemoryBarrier();
        if (sent == 1)
            wire->scanListTail = *(volatile ULONG *)(contexts->arena + 0x57000);
        else
            wire->scanStartTail = *(volatile ULONG *)(contexts->arena + 0x57000);
        head = remoteWords[1];
        if (head >= 32 * 4 || (head % 4)) {
            wire->scanProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
            break;
        }
        while (next != head / 4) {
            uint32_t bufferIndex;
            PUCHAR frame;
            if (NcmCeRxNext(contexts->arena, &NcmCe2Layout, rxState, head,
                           &bufferIndex, &frame, &bytes) != 1) {
                wire->scanProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                break;
            }
            if (wire->scanCapturedCount < RTL_NUMBER_OF(wire->scanFrameLengths)) {
                ULONG slot = wire->scanCapturedCount++;
                wire->scanFrameLengths[slot] = min(bytes, sizeof(wire->scanFrames[slot]));
                RtlCopyMemory(wire->scanFrames[slot], frame, wire->scanFrameLengths[slot]);
            }
            wire->scanFramesProcessed++;
            NcmTrackWmiCredits(wire, frame, bytes);
            if (bytes >= 12 && (NcmReadLe32(frame) & 0xffu) == endpoint &&
                (NcmReadLe32(frame + 8) & 0xffffffu) == 0x7001) {
                NcmBeacon beacon;
                wire->scanMgmtEvents++;
                if (wire->scanMgmtCapturedCount < RTL_NUMBER_OF(wire->scanMgmtLengths)) {
                    ULONG slot = wire->scanMgmtCapturedCount++;
                    wire->scanMgmtLengths[slot] = bytes;
                    RtlCopyMemory(wire->scanMgmtFrames[slot], frame, bytes);
                }
                if (!wire->targetBeaconBytes &&
                    !NcmWmiParseBeacon(frame, bytes, &beacon) &&
                    beacon.ssidBytes > 0 &&
                    beacon.frequency == 2447 && beacon.rsnValid &&
                    beacon.rsn.pairwiseCcmp && beacon.rsn.akmPsk) {
                    wire->targetBeaconBytes = bytes;
                    RtlCopyMemory(wire->targetBeacon, frame, bytes);
                }
            }
            if (sent == 2) {
                NcmWmiScanEvent event;
                if (NcmWmiParseScanEvent(frame, bytes, (UCHAR)endpoint,
                                         scan[2], scan[1], scan[3], &event) == 0) {
                    wire->scanEvents++;
                    wire->scanReason = event.reason;
                    wire->scanLastFrequency = event.frequency;
                    if (event.type & NcmScanStarted) wire->scanStarted = 1;
                    if (event.type & NcmScanCompleted) {
                        wire->scanCompleted = 1;
                        wire->scanProbeStatus = wire->scanStarted && !event.reason
                                                ? STATUS_SUCCESS : (ULONG)STATUS_DEVICE_DATA_ERROR;
                    }
                    if (event.type & NcmScanStartFailed)
                        wire->scanProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                }
            }
            if (NcmCeRxRecycle(contexts->arena, contexts->device, map, &NcmCe2Layout,
                                rxState, bufferIndex)) {
                wire->scanProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                break;
            }
            next = rxState->consumer;
            wire->scanBuffersRecycled++;
            if (wire->scanProbeStatus != (ULONG)STATUS_IO_TIMEOUT)
                break;
        }
        if (wire->scanProbeStatus != (ULONG)STATUS_IO_TIMEOUT ||
            wire->wmiCreditParseErrors)
            break;
        if (sent == 1 && wire->scanListTail == 16 && wire->wmiCreditsAvailable) {
            if (NcmSendWmiProbe(contexts, wire, map, endpoint, 4, 0x55a00,
                                0x3001, scan, NcmScanStartWords))
                break;
            sent = 2;
        }
        NcmDelayMs(1);
    } while (KeQueryInterruptTime() - started < 15000ULL * 10000);
    *nextCursor = next;
    return sent;
}

static NTSTATUS NcmBootResourcesServiceIpcr(NcmBootResources *resources,
                                            volatile LONG *stopFlag,
                                            NcmProbeDump *dump,
                                            NcmQmiWireEvidence *wire);

// Keep CE2 serviced, then confirm WMI is responsive with an ECHO.
// This is still a bounded diagnostic: it does not make adapter open succeed.
static ULONG NcmCe2HoldMs(const NcmBootResources *resources);

static VOID NcmProbeCe2Hold(NcmMhiContexts *contexts, NcmQmiWireEvidence *wire,
                            PUCHAR map, volatile ULONG *remoteWords,
                            NcmCeRxState *rx, volatile LONG *stopFlag,
                            NcmBootResources *resources, NcmProbeDump *dump)
{
    ULONG endpoint = (NcmReadLe32(wire->wmiConnectResponse + 12) >> 8) & 0xffu;
    ULONGLONG start = KeQueryInterruptTime(), elapsed;
    ULONGLONG hold = (ULONGLONG)NcmCe2HoldMs(resources) * 10000;
    const uint32_t echo[] = {0x00950004, 0x86504321};
    const uint32_t stop[] = {0x005d0004, 0};
    const uint32_t del[] = {0x00570004, 0};
    uint32_t vdevStart[NcmWmiVdevStartWords], power;
    BOOLEAN echoSent = FALSE, startSent = FALSE, stopSent = FALSE, deleteSent = FALSE;
    wire->ce2HoldStatus = (ULONG)STATUS_IO_TIMEOUT;
    wire->ce2HoldEchoStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    wire->vdevStartProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    wire->vdevStartFirmwareStatus = MAXULONG;
    wire->vdevStopProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    wire->vdevDeleteProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    if (NcmWmiRegAllows(wire->postInitEvents[2], wire->postInitEventLengths[2],
                        2447, &power) || power > 127 ||
        NcmWmiBuildPassiveVdevStart(vdevStart, NcmWmiVdevStartWords, 2447,
                                    power * 2, 100, 1, 2))
        return;
    for (;;) {
        ULONG head;
        int available;
        NTSTATUS serviceStatus;
        uint32_t bufferIndex;
        PUCHAR frame;
        ULONG bytes;
        if (stopFlag && *stopFlag) {
            wire->ce2HoldStatus = (ULONG)STATUS_CANCELLED;
            break;
        }
        serviceStatus = NcmBootResourcesServiceIpcr(resources, stopFlag, dump, wire);
        if (serviceStatus != STATUS_SUCCESS) {
            wire->ce2HoldStatus = (ULONG)serviceStatus;
            break;
        }
        elapsed = KeQueryInterruptTime() - start;
        if (wire->vdevDeleteReceived && wire->vdevDeleteTxTail == 36) {
            wire->ce2HoldStatus = STATUS_SUCCESS;
            wire->vdevDeleteProbeStatus = STATUS_SUCCESS;
            break;
        }
        if (elapsed >= hold + 10000ULL * 10000) {
            if (!wire->ce2HoldEchoReceived)
                wire->ce2HoldEchoStatus = (ULONG)STATUS_IO_TIMEOUT;
            if (startSent && !wire->vdevStartReceived)
                wire->vdevStartProbeStatus = (ULONG)STATUS_IO_TIMEOUT;
            if (stopSent && !wire->vdevStopReceived)
                wire->vdevStopProbeStatus = (ULONG)STATUS_IO_TIMEOUT;
            if (deleteSent && !wire->vdevDeleteReceived)
                wire->vdevDeleteProbeStatus = (ULONG)STATUS_IO_TIMEOUT;
            break;
        }
        if (!echoSent && elapsed >= hold && wire->wmiCreditsAvailable) {
            if (NcmSendWmiProbe(contexts, wire, map, endpoint, 5, 0x55c00,
                                0x1d001, echo, RTL_NUMBER_OF(echo))) {
                wire->ce2HoldEchoStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                break;
            }
            echoSent = TRUE;
            wire->ce2HoldEchoStatus = (ULONG)STATUS_IO_TIMEOUT;
        }
        if (!startSent && wire->ce2HoldEchoReceived &&
            wire->ce2HoldEchoTail == 24 && wire->wmiCreditsAvailable) {
            wire->ce2HoldEchoStatus = STATUS_SUCCESS;
            if (NcmSendWmiProbe(contexts, wire, map, endpoint, 6, 0x55d00,
                                0x5003, vdevStart, NcmWmiVdevStartWords)) {
                wire->vdevStartProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                break;
            }
            startSent = TRUE;
            wire->vdevStartProbeStatus = (ULONG)STATUS_IO_TIMEOUT;
        }
        if (!stopSent && wire->vdevStartReceived && wire->vdevStartTxTail == 28) {
            if (wire->vdevStartFirmwareStatus != 0) {
                wire->vdevStartProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                break;
            }
            wire->vdevStartProbeStatus = STATUS_SUCCESS;
            if (wire->wmiCreditsAvailable) {
                if (NcmSendWmiProbe(contexts, wire, map, endpoint, 7, 0x55e00,
                                    0x5006, stop, RTL_NUMBER_OF(stop))) {
                    wire->vdevStopProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                    break;
                }
                stopSent = TRUE;
                wire->vdevStopProbeStatus = (ULONG)STATUS_IO_TIMEOUT;
            }
        }
        if (!deleteSent && wire->vdevStopReceived && wire->vdevStopTxTail == 32 &&
            wire->wmiCreditsAvailable) {
            wire->vdevStopProbeStatus = STATUS_SUCCESS;
            if (NcmSendWmiProbe(contexts, wire, map, endpoint, 8, 0x55f00,
                                0x5002, del, RTL_NUMBER_OF(del))) {
                wire->vdevDeleteProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                break;
            }
            deleteSent = TRUE;
            wire->vdevDeleteProbeStatus = (ULONG)STATUS_IO_TIMEOUT;
        }
        KeMemoryBarrier();
        if (echoSent)
            wire->ce2HoldEchoTail = *(volatile ULONG *)(contexts->arena + 0x57000);
        if (startSent)
            wire->vdevStartTxTail = *(volatile ULONG *)(contexts->arena + 0x57000);
        if (stopSent)
            wire->vdevStopTxTail = *(volatile ULONG *)(contexts->arena + 0x57000);
        if (deleteSent)
            wire->vdevDeleteTxTail = *(volatile ULONG *)(contexts->arena + 0x57000);
        head = remoteWords[1];
        available = NcmCeRxNext(contexts->arena, &NcmCe2Layout, rx, head,
                               &bufferIndex, &frame, &bytes);
        if (available < 0) {
            wire->ce2HoldStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
            break;
        }
        if (!available) {
            NcmDelayMs(1);
            continue;
        }
        NcmTrackWmiCredits(wire, frame, bytes);
        if (wire->wmiCreditParseErrors) {
            wire->ce2HoldStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
            break;
        }
        ++wire->ce2HoldEvents;
        if (bytes >= 12 && (NcmReadLe32(frame) & 0xffu) == endpoint &&
            (NcmReadLe32(frame + 8) & 0xffffffu) == 0x7001) {
            ++wire->ce2HoldMgmtEvents;
        }
        if (echoSent && bytes >= 20 &&
            (NcmReadLe32(frame) & 0xffu) == endpoint &&
            (NcmReadLe32(frame + 8) & 0xffffffu) == 0x1d001 &&
            NcmReadLe32(frame + 12) == 0x00360004 &&
            NcmReadLe32(frame + 16) == echo[1])
            wire->ce2HoldEchoReceived = 1;
        if (startSent && bytes >= 32 &&
            (NcmReadLe32(frame) & 0xffu) == endpoint &&
            (NcmReadLe32(frame + 8) & 0xffffffu) == 0x5001 &&
            (NcmReadLe32(frame + 12) >> 16) == 0x28 &&
            (NcmReadLe32(frame + 12) & 0xffffu) >= 16 &&
            NcmReadLe32(frame + 16) == 0 &&
            NcmReadLe32(frame + 20) == 0 &&
            NcmReadLe32(frame + 24) == 0) {
            wire->vdevStartReceived = 1;
            wire->vdevStartFirmwareStatus = NcmReadLe32(frame + 28);
        }
        if (stopSent && bytes >= 20 &&
            (NcmReadLe32(frame) & 0xffu) == endpoint &&
            (NcmReadLe32(frame + 8) & 0xffffffu) == 0x5002 &&
            NcmReadLe32(frame + 12) == 0x00290004 &&
            NcmReadLe32(frame + 16) == 0)
            wire->vdevStopReceived = 1;
        if (deleteSent && bytes >= 20 &&
            (NcmReadLe32(frame) & 0xffu) == endpoint &&
            (NcmReadLe32(frame + 8) & 0xffffffu) == 0x5006 &&
            NcmReadLe32(frame + 12) == 0x01c20004 &&
            NcmReadLe32(frame + 16) == 0)
            wire->vdevDeleteReceived = 1;
        if (NcmCeRxRecycle(contexts->arena, contexts->device, map, &NcmCe2Layout,
                            rx, bufferIndex)) {
            wire->ce2HoldStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
            break;
        }
    }
    wire->ce2HoldMs = (ULONG)((KeQueryInterruptTime() - start) / 10000);
    wire->ce2HoldConsumer = rx->consumer;
    wire->ce2HoldProducer = rx->producer;
}

// Create then delete one station vdev. A matching delete response is the
// positive acknowledgement available for this paired diagnostic.
static VOID NcmProbeStationVdev(NcmMhiContexts *contexts, NcmQmiWireEvidence *wire,
                                PUCHAR map, volatile ULONG *remoteWords,
                                volatile ULONG *statusWords, ULONG *nextCursor,
                                volatile LONG *stopFlag, NcmCeRxState *rxState,
                                NcmBootResources *resources, NcmProbeDump *dump)
{
    enum { BufferOffset = 0x45000, BufferBytes = 2048, Posted = 30,
           CreateOff = 0x55500, DeleteOff = 0x55600 };
    uint32_t create[NcmWmiVdevCreateWords + 3], pdev;
    uint32_t del[] = {0x00570004, 0};
    ULONG endpoint, *desc, next = *nextCursor, head, bytes, phase = 0;
    ULONG scanSent = 0, deleteSlot;
    ULONGLONG dma, started;
    UCHAR *mac;

    wire->vdevProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    if (wire->wmiInitProbeStatus != STATUS_SUCCESS ||
        wire->wmiPostEchoStatus != STATUS_SUCCESS || wire->wmiPostEchoTail != 8 ||
        !wire->wmiCreditsAvailable || wire->wmiCreditParseErrors ||
        wire->wmiInitFrameBytes < 52 ||
        NcmWmiFindSinglePdev(wire->wmiEvents[2], wire->wmiEventLengths[2], &pdev, NULL))
        return;
    endpoint = (NcmReadLe32(wire->wmiConnectResponse + 12) >> 8) & 0xffu;
    mac = wire->wmiInitFrame + 40;
    if (!endpoint || NcmWmiBuildStation(create + 3, NcmWmiVdevCreateWords, mac, pdev, 2))
        return;
    wire->vdevPdevId = pdev;
    create[0] = ((sizeof(create) - 8) << 16) | 0x100 | endpoint;
    create[1] = 0x200;
    create[2] = 0x5001;
    dma = contexts->device + CreateOff;
    RtlCopyMemory(contexts->arena + CreateOff, create, sizeof(create));
    desc = (ULONG *)(contexts->arena + 0x56000) + 8;
    desc[0] = (ULONG)dma;
    desc[1] = (ULONG)(dma >> 32) | ((ULONG)sizeof(create) << 16);
    desc[2] = endpoint;
    desc[3] = 0;
    --wire->wmiCreditsAvailable;
    wire->vdevProbeStatus = (ULONG)STATUS_IO_TIMEOUT;
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(map + 0x908), 12);
    started = KeQueryInterruptTime();
    do {
        if (stopFlag && *stopFlag) {
            wire->vdevProbeStatus = (ULONG)STATUS_CANCELLED;
            break;
        }
        KeMemoryBarrier();
        if (!phase)
            wire->vdevCreateTail = *(volatile ULONG *)(contexts->arena + 0x57000);
        else
            wire->vdevDeleteTail = *(volatile ULONG *)(contexts->arena + 0x57000);
        head = remoteWords[1];
        if (head >= 32 * 4 || (head % 4)) {
            wire->vdevProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
            break;
        }
        while (head > next * 4 && next < Posted) {
            PUCHAR frame = contexts->arena + BufferOffset + next * BufferBytes;
            bytes = statusWords[next * 4] >> 16;
            if (bytes < 8 || bytes > BufferBytes) {
                wire->vdevProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                break;
            }
            NcmTrackWmiCredits(wire, frame, bytes);
            if (bytes >= 12)
                wire->vdevLastEventId = NcmReadLe32(frame + 8) & 0xffffff;
            if (phase && bytes >= 20 &&
                (NcmReadLe32(frame) & 0xffu) == endpoint &&
                (NcmReadLe32(frame + 8) & 0xffffffu) == 0x5006 &&
                NcmReadLe32(frame + 12) == 0x01c20004 &&
                NcmReadLe32(frame + 16) == 0) {
                wire->vdevResponseBytes = min(bytes, sizeof(wire->vdevResponse));
                RtlCopyMemory(wire->vdevResponse, frame, wire->vdevResponseBytes);
                wire->vdevProbeStatus = STATUS_SUCCESS;
            }
            ++next;
            KeMemoryBarrier();
            WRITE_REGISTER_ULONG((PULONG)(map + 0x904), next * 4);
            if (wire->vdevProbeStatus != (ULONG)STATUS_IO_TIMEOUT)
                break;
        }
        if (wire->vdevProbeStatus != (ULONG)STATUS_IO_TIMEOUT ||
            wire->wmiCreditParseErrors)
            break;
        if (!phase && wire->vdevCreateTail == 12 && wire->wmiCreditsAvailable) {
            scanSent = NcmProbePassiveScan(contexts, wire, map, remoteWords,
                                           statusWords, &next, endpoint, stopFlag,
                                           rxState);
            if (scanSent) {
                // Scan recycled CE2 buffers; this diagnostic resets the SoC
                // rather than using the earlier linear receive cursor.
                if (scanSent == 2 && wire->scanProbeStatus == STATUS_SUCCESS)
                    NcmProbeCe2Hold(contexts, wire, map, remoteWords,
                                    rxState, stopFlag, resources, dump);
                wire->vdevProbeStatus = STATUS_PENDING;
                break;
            }
            // Do not delete while a submitted scan might still be active.
            // The unconditional SoC reset will stop it instead.
            if (!wire->wmiCreditsAvailable || wire->wmiCreditParseErrors)
                break;
            deleteSlot = 3 + scanSent;
            if (NcmSendWmiProbe(contexts, wire, map, endpoint, deleteSlot,
                                0x55600 + scanSent * 0x100, 0x5002,
                                del, RTL_NUMBER_OF(del)))
                break;
            phase = 1;
            started = KeQueryInterruptTime();
        }
        NcmDelayMs(1);
    } while (KeQueryInterruptTime() - started < 8000ULL * 10000);
    *nextCursor = next;
}

// Prepare CE1 (HTT receive) and CE4 (HTT transmit) in the extra arena.
static NTSTATUS NcmPrepareHttCe(NDIS_HANDLE adapter, NcmMhiContexts *contexts)
{
    enum { DstOff = 0xf0000, StatusOff = 0xf1000, RemoteOff = 0xf3000,
           BuffersOff = 0xf4000, TxRingOff = 0x104000, TxRemoteOff = 0x10c000,
           Entries = 512, Posted = 30, BufferBytes = 2048, TxEntries = 2048 };
    PHYSICAL_ADDRESS base;
    ULONGLONG length, dst, stat, remote, txRing, txRemote, addr;
    ULONG original, selected, i, flags;
    PUCHAR map, rx, tx;
    ULONG *descs;
    NTSTATUS status;

    if (!contexts->dpExtraArena || contexts->dpExtraBytes < 0x110000)
        return STATUS_INVALID_PARAMETER;
    C_ASSERT(BuffersOff + Posted * BufferBytes <= TxRingOff);
    C_ASSERT(TxRingOff + TxEntries * 16 <= TxRemoteOff);
    dst = contexts->dpExtraDevice + DstOff;
    stat = contexts->dpExtraDevice + StatusOff;
    remote = contexts->dpExtraDevice + RemoteOff;
    txRing = contexts->dpExtraDevice + TxRingOff;
    txRemote = contexts->dpExtraDevice + TxRemoteOff;
    if ((dst & 7) || (stat & 7) || (remote & 3) || (txRing & 7) ||
        (txRemote & 3) || ((txRemote + 4) >> 40))
        return STATUS_INVALID_PARAMETER;
    status = NcmLocateBar0(adapter, &base, &length);
    if (!NT_SUCCESS(status))
        return status;
    if (length < 0x100000)
        return STATUS_BUFFER_TOO_SMALL;
    map = MmMapIoSpaceEx(base, 0x100000, PAGE_READWRITE | PAGE_NOCACHE);
    if (!map)
        return STATUS_INSUFFICIENT_RESOURCES;
    original = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    if (original == MAXULONG) {
        MmUnmapIoSpace(map, 0x100000);
        return STATUS_DEVICE_NOT_CONNECTED;
    }
    selected = (original & ~0x3fu) | 0x40000037u;
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != selected) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto restore;
    }
    rx = map + 0x83000;
    tx = map + 0x88000;
    if ((READ_REGISTER_ULONG((PULONG)(rx + 0x10)) & 0x40) ||
        (READ_REGISTER_ULONG((PULONG)(rx + 0x68)) & 0x40) ||
        (READ_REGISTER_ULONG((PULONG)(tx + 0x10)) & 0x40)) {
        status = STATUS_DEVICE_BUSY;
        goto restore;
    }
    RtlZeroMemory(contexts->dpExtraArena + DstOff, Entries * 8);
    RtlZeroMemory(contexts->dpExtraArena + StatusOff, Entries * 16);
    RtlZeroMemory(contexts->dpExtraArena + RemoteOff, 8);
    RtlZeroMemory(contexts->dpExtraArena + BuffersOff, Posted * BufferBytes);
    RtlZeroMemory(contexts->dpExtraArena + TxRingOff, TxEntries * 16);
    RtlZeroMemory(contexts->dpExtraArena + TxRemoteOff, 4);
    descs = (ULONG *)(contexts->dpExtraArena + DstOff);
    for (i = 0; i < Posted; ++i) {
        addr = contexts->dpExtraDevice + BuffersOff + i * BufferBytes;
        if (addr >> 40) {
            status = STATUS_INVALID_PARAMETER;
            goto restore;
        }
        descs[2 * i] = (ULONG)addr;
        descs[2 * i + 1] = (ULONG)(addr >> 32);
    }
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)rx, (ULONG)dst);
    WRITE_REGISTER_ULONG((PULONG)(rx + 4), (ULONG)(dst >> 32) | ((Entries * 2) << 8));
    WRITE_REGISTER_ULONG((PULONG)(rx + 8), 2);
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x30), 0);
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x34), 0);
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x1c), (ULONG)remote);
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x20), (ULONG)(remote >> 32));
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x400), 0);
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x404), 0);
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x10), 0x42);
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x58), (ULONG)stat);
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x5c), (ULONG)(stat >> 32) | ((Entries * 4) << 8));
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x60), (101u << 8) | 4u);
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x7c), 0);
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x6c), (ULONG)(remote + 4));
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x70), (ULONG)((remote + 4) >> 32));
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x408), 0);
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x40c), 0);
    WRITE_REGISTER_ULONG((PULONG)(rx + 0x68), 0x40);
    flags = READ_REGISTER_ULONG((PULONG)(rx + 0xb0));
    WRITE_REGISTER_ULONG((PULONG)(rx + 0xb0), (flags & 0xffff0000u) | BufferBytes);
    WRITE_REGISTER_ULONG((PULONG)tx, (ULONG)txRing);
    WRITE_REGISTER_ULONG((PULONG)(tx + 4), (ULONG)(txRing >> 32) | ((TxEntries * 4) << 8));
    WRITE_REGISTER_ULONG((PULONG)(tx + 8), 4);
    WRITE_REGISTER_ULONG((PULONG)(tx + 0x30), 0);
    WRITE_REGISTER_ULONG((PULONG)(tx + 0x34), 0);
    WRITE_REGISTER_ULONG((PULONG)(tx + 0x1c), (ULONG)txRemote);
    WRITE_REGISTER_ULONG((PULONG)(tx + 0x20), (ULONG)(txRemote >> 32));
    WRITE_REGISTER_ULONG((PULONG)(tx + 0x400), 0);
    WRITE_REGISTER_ULONG((PULONG)(tx + 0x404), 0);
    WRITE_REGISTER_ULONG((PULONG)(tx + 0x10), 0x42);
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(map + 0x90c), Posted * 2);
    status = READ_REGISTER_ULONG((PULONG)rx) == (ULONG)dst &&
             READ_REGISTER_ULONG((PULONG)(rx + 0x58)) == (ULONG)stat &&
             READ_REGISTER_ULONG((PULONG)tx) == (ULONG)txRing &&
             (READ_REGISTER_ULONG((PULONG)(tx + 0x10)) & 0x42) == 0x42
             ? STATUS_SUCCESS : STATUS_DEVICE_DATA_ERROR;
restore:
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), original);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != original)
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    MmUnmapIoSpace(map, 0x100000);
    return status;
}

static VOID NcmProbeHttVersion(NcmMhiContexts *contexts, NcmQmiWireEvidence *wire,
                               PUCHAR map, volatile LONG *stopFlag)
{
    enum { StatusOff = 0xf1000, RemoteOff = 0xf3000, BuffersOff = 0xf4000,
           TxRingOff = 0x104000, TxRemoteOff = 0x10c000, TxBufOff = 0x10d000 };
    ULONG endpoint, msg[4], *desc, head, bytes;
    ULONGLONG dma, started;
    volatile ULONG *remote, *statuses;

    wire->httProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    if (wire->httCeSetupStatus != STATUS_SUCCESS ||
        wire->wmiInitProbeStatus != STATUS_SUCCESS ||
        wire->htcConnectResponseBytes < 20)
        return;
    endpoint = (NcmReadLe32(wire->htcConnectResponse + 12) >> 8) & 0xffu;
    if (!endpoint)
        return;
    msg[0] = 0x00080000u | endpoint;
    msg[1] = 0;
    msg[2] = 0; // HTT_H2T_MSG_TYPE_VERSION_REQ
    msg[3] = NcmHttTclMetadataV2Option;
    dma = contexts->dpExtraDevice + TxBufOff;
    RtlCopyMemory(contexts->dpExtraArena + TxBufOff, msg, sizeof(msg));
    desc = (ULONG *)(contexts->dpExtraArena + TxRingOff);
    desc[0] = (ULONG)dma;
    desc[1] = (ULONG)(dma >> 32) | ((ULONG)sizeof(msg) << 16);
    desc[2] = endpoint;
    desc[3] = 0;
    remote = (volatile ULONG *)(contexts->dpExtraArena + RemoteOff);
    statuses = (volatile ULONG *)(contexts->dpExtraArena + StatusOff);
    wire->httProbeStatus = (ULONG)STATUS_IO_TIMEOUT;
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(map + 0x914), 4);
    started = KeQueryInterruptTime();
    do {
        if (stopFlag && *stopFlag) {
            wire->httProbeStatus = (ULONG)STATUS_CANCELLED;
            break;
        }
        KeMemoryBarrier();
        wire->httTxTail = *(volatile ULONG *)(contexts->dpExtraArena + TxRemoteOff);
        head = remote[1];
        wire->httRxHead = head;
        if (head && head < 512 * 4 && !(head % 4)) {
            PUCHAR frame = contexts->dpExtraArena + BuffersOff;
            bytes = statuses[0] >> 16;
            if (bytes < 12 || bytes > 2048) {
                wire->httProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                break;
            }
            wire->httFrameBytes = min(bytes, sizeof(wire->httFrame));
            RtlCopyMemory(wire->httFrame, frame, wire->httFrameBytes);
            if ((NcmReadLe32(frame) & 0xffu) == endpoint &&
                (NcmReadLe32(frame + 8) & 0xffu) == 0)
                wire->httProbeStatus = STATUS_SUCCESS;
            else
                wire->httProbeStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
            WRITE_REGISTER_ULONG((PULONG)(map + 0x910), 4);
            break;
        }
        NcmDelayMs(1);
    } while (KeQueryInterruptTime() - started < 5000ULL * 10000);
}

// Publish one host-to-firmware RX ring via HTT. CE consumption does not
// establish firmware acceptance or reception of a network frame.
static VOID NcmProbeHttRxSetup(NcmMhiContexts *contexts, NcmQmiWireEvidence *wire,
                               PUCHAR map, volatile LONG *stopFlag)
{
    enum { TxRingOff = 0x104000, TxRemoteOff = 0x10c000, TxBufOff = 0x10d040 };
    uint32_t msg[NcmHttSetupWords + 2];
    ULONG endpoint, *desc;
    volatile ULONG *head, *tail, *txTail;
    ULONGLONG dma, start, ringAddr, headAddr, tailAddr;

    wire->httRxSetupStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    if (wire->httProbeStatus != STATUS_SUCCESS || wire->httFrameBytes < 12 ||
        ((NcmReadLe32(wire->httFrame + 8) >> 16) & 0xffu) != 3 ||
        wire->rxPreparedCount != NcmRxBufferCount)
        return;
    endpoint = (NcmReadLe32(wire->htcConnectResponse + 12) >> 8) & 0xffu;
    ringAddr = contexts->dpExtraDevice + NcmRxRefillOffset;
    headAddr = contexts->dpExtraDevice + NcmRxRefillHead;
    tailAddr = contexts->dpExtraDevice + NcmRxRefillTail;
    if (!endpoint || NcmHttBuildRxSetup(msg + 2, NcmHttSetupWords,
                                        ringAddr, headAddr, tailAddr, NcmRxRefillEntries))
        return;
    msg[0] = ((sizeof(msg) - 8) << 16) | endpoint;
    msg[1] = 0x100; // second frame on this HTC endpoint
    head = (volatile ULONG *)(contexts->dpExtraArena + NcmRxRefillHead);
    tail = (volatile ULONG *)(contexts->dpExtraArena + NcmRxRefillTail);
    txTail = (volatile ULONG *)(contexts->dpExtraArena + TxRemoteOff);
    *head = wire->rxPreparedCount * NcmRxRefillWords;
    *tail = 0;
    dma = contexts->dpExtraDevice + TxBufOff;
    RtlCopyMemory(contexts->dpExtraArena + TxBufOff, msg, sizeof(msg));
    desc = (ULONG *)(contexts->dpExtraArena + TxRingOff) + 4;
    desc[0] = (ULONG)dma;
    desc[1] = (ULONG)(dma >> 32) | ((ULONG)sizeof(msg) << 16);
    desc[2] = endpoint;
    desc[3] = 0;
    wire->httRxSetupStatus = (ULONG)STATUS_IO_TIMEOUT;
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(map + 0x914), 8);
    start = KeQueryInterruptTime();
    do {
        if (stopFlag && *stopFlag) {
            wire->httRxSetupStatus = (ULONG)STATUS_CANCELLED;
            break;
        }
        KeMemoryBarrier();
        wire->httRxSetupTxTail = *txTail;
        wire->httRxProducer = *head;
        wire->httRxConsumer = *tail;
        if (wire->httRxSetupTxTail == 8) {
            wire->httRxSetupStatus = STATUS_SUCCESS;
            break;
        }
        NcmDelayMs(1);
    } while (KeQueryInterruptTime() - start < 5000ULL * 10000);
}

// Send the two WCN7850 RXDMA MAC-buffer rings and the RXDMA error ring.
// The CE tail only confirms consumption of each HTT command.
static VOID NcmProbeHttAuxRings(NcmMhiContexts *contexts, NcmQmiWireEvidence *wire,
                                PUCHAR map, volatile LONG *stopFlag)
{
    static const ULONG ringOffsets[] = {0x110000, 0x114000, 0x118000};
    static const ULONG ringBytes[] = {0x4000, 0x4000, 0x8000};
    ULONG i, endpoint;
    if (!contexts->dpExtraArena || contexts->dpExtraBytes < 0x121000 ||
        wire->httRxSetupStatus != STATUS_SUCCESS)
        return;
    endpoint = (NcmReadLe32(wire->htcConnectResponse + 12) >> 8) & 0xffu;
    if (!endpoint)
        return;
    for (i = 0; i < RTL_NUMBER_OF(wire->httAuxStatus); ++i)
        wire->httAuxStatus[i] = (ULONG)STATUS_NOT_SUPPORTED;
    // Isolate the first MAC ring while investigating lost WMI responses.
    for (i = 0; i < 1; ++i) {
        uint32_t msg[NcmHttSetupWords + 2];
        ULONG pointerOffset = 0x120000 + i * 8, bufferOffset = 0x10d080 + i * 0x40;
        ULONG *desc = (ULONG *)(contexts->dpExtraArena + 0x104000) + (2 + i) * 4;
        volatile ULONG *txTail = (volatile ULONG *)(contexts->dpExtraArena + 0x10c000);
        ULONGLONG ring = contexts->dpExtraDevice + ringOffsets[i];
        ULONGLONG hp = contexts->dpExtraDevice + pointerOffset;
        ULONGLONG tp = hp + 4, dma = contexts->dpExtraDevice + bufferOffset, start;
        int result;
        RtlZeroMemory(contexts->dpExtraArena + ringOffsets[i], ringBytes[i]);
        RtlZeroMemory(contexts->dpExtraArena + pointerOffset, 8);
        result = i < 2 ?
                 NcmHttBuildMacRx(msg + 2, NcmHttSetupWords, ring, hp, tp, i + 1) :
                 NcmHttBuildRxError(msg + 2, NcmHttSetupWords, ring, hp, tp, 1);
        if (result) {
            wire->httAuxStatus[i] = (ULONG)STATUS_INVALID_PARAMETER;
            break;
        }
        msg[0] = ((sizeof(msg) - 8) << 16) | endpoint;
        msg[1] = (2 + i) << 8;
        RtlCopyMemory(contexts->dpExtraArena + bufferOffset, msg, sizeof(msg));
        desc[0] = (ULONG)dma;
        desc[1] = (ULONG)(dma >> 32) | ((ULONG)sizeof(msg) << 16);
        desc[2] = endpoint;
        desc[3] = 0;
        wire->httAuxStatus[i] = (ULONG)STATUS_IO_TIMEOUT;
        KeMemoryBarrier();
        WRITE_REGISTER_ULONG((PULONG)(map + 0x914), (3 + i) * 4);
        start = KeQueryInterruptTime();
        do {
            if (stopFlag && *stopFlag) {
                wire->httAuxStatus[i] = (ULONG)STATUS_CANCELLED;
                break;
            }
            KeMemoryBarrier();
            wire->httAuxTail[i] = *txTail;
            if (wire->httAuxTail[i] == (3 + i) * 4) {
                wire->httAuxStatus[i] = STATUS_SUCCESS;
                break;
            }
            NcmDelayMs(1);
        } while (KeQueryInterruptTime() - start < 3000ULL * 10000);
        if (wire->httAuxStatus[i] != STATUS_SUCCESS)
            break;
    }
}

// Preserve HTT frames following the version response, including errors.
static VOID NcmCaptureHttEvents(NcmMhiContexts *contexts, NcmQmiWireEvidence *wire,
                                PUCHAR map)
{
    volatile ULONG *remote, *statuses;
    ULONG head, next = 1;
    if (!contexts->dpExtraArena || wire->httProbeStatus != STATUS_SUCCESS)
        return;
    remote = (volatile ULONG *)(contexts->dpExtraArena + 0xf3000);
    statuses = (volatile ULONG *)(contexts->dpExtraArena + 0xf1000);
    KeMemoryBarrier();
    head = remote[1];
    wire->httObservedHead = head;
    if (head >= 512 * 4 || (head % 4))
        return;
    while (next < head / 4 && next < 30 &&
           wire->httCapturedCount < RTL_NUMBER_OF(wire->httCapturedLengths)) {
        ULONG bytes = statuses[next * 4] >> 16, slot = wire->httCapturedCount;
        if (!bytes || bytes > 2048)
            break;
        wire->httCapturedLengths[slot] = min(bytes, sizeof(wire->httCapturedFrames[slot]));
        RtlCopyMemory(wire->httCapturedFrames[slot],
                      contexts->dpExtraArena + 0xf4000 + next * 2048,
                      wire->httCapturedLengths[slot]);
        wire->httCapturedCount++;
        ++next;
        KeMemoryBarrier();
        WRITE_REGISTER_ULONG((PULONG)(map + 0x910), next * 4);
    }
}

static NTSTATUS NcmProbeCe2Receive(NDIS_HANDLE adapter, NcmMhiContexts *contexts,
                                   NcmQmiWireEvidence *wire, volatile LONG *stopFlag,
                                   NcmCeRxState *rxState,
                                   NcmBootResources *resources, NcmProbeDump *dump)
{
    enum {
        DstOffset = 0x42000, StatusOffset = 0x43000,
        RemoteOffset = 0x44000, BufferOffset = 0x45000,
        Entries = 32, Posted = 30, BufferBytes = 2048
    };
    PHYSICAL_ADDRESS base;
    ULONGLONG length, dst, stat, remote, buf;
    PUCHAR map, regs;
    ULONG original, selected, i, head, flags, bytes;
    ULONG *descs;
    volatile ULONG *remoteWords, *statusWords;
    ULONGLONG start;
    NTSTATUS status;
    static const ULONG readOffsets[16] = {
        0x00, 0x04, 0x08, 0x10, 0x1c, 0x20, 0x58, 0x5c,
        0x60, 0x68, 0x6c, 0x70, 0xb0, 0x400, 0x404, 0x408
    };

    C_ASSERT(DstOffset + Entries * 8 <= StatusOffset);
    C_ASSERT(StatusOffset + Entries * 16 <= RemoteOffset);
    C_ASSERT(RemoteOffset + 8 <= BufferOffset);
    C_ASSERT(BufferOffset + Posted * BufferBytes <= NcmMhiRddmVectorOffset);
    if (!contexts->arena || !wire)
        return STATUS_INVALID_PARAMETER;
    dst = contexts->device + DstOffset;
    stat = contexts->device + StatusOffset;
    remote = contexts->device + RemoteOffset;
    if ((dst & 7) || (stat & 7) || (remote & 3) ||
        (dst >> 40) || (stat >> 40) || (remote >> 40))
        return STATUS_INVALID_PARAMETER;
    status = NcmLocateBar0(adapter, &base, &length);
    if (!NT_SUCCESS(status))
        return status;
    if (length < 0x100000)
        return STATUS_BUFFER_TOO_SMALL;
    map = MmMapIoSpaceEx(base, 0x100000, PAGE_READWRITE | PAGE_NOCACHE);
    if (!map)
        return STATUS_INSUFFICIENT_RESOURCES;
    regs = map + 0x85000; // CE2 destination bank within the selected window.
    original = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    if (original == MAXULONG) {
        MmUnmapIoSpace(map, 0x100000);
        return STATUS_DEVICE_NOT_CONNECTED;
    }
    selected = (original & ~0x3fu) | 0x40000037u;
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != selected) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto restore;
    }
    if ((READ_REGISTER_ULONG((PULONG)(regs + 0x10)) & 0x40) ||
        (READ_REGISTER_ULONG((PULONG)(regs + 0x68)) & 0x40)) {
        status = STATUS_DEVICE_BUSY;
        goto restore;
    }
    RtlZeroMemory(contexts->arena + DstOffset, Entries * 8);
    RtlZeroMemory(contexts->arena + StatusOffset, Entries * 16);
    RtlZeroMemory(contexts->arena + RemoteOffset, 8);
    RtlZeroMemory(contexts->arena + BufferOffset, Posted * BufferBytes);
    descs = (ULONG *)(contexts->arena + DstOffset);
    remoteWords = (volatile ULONG *)(contexts->arena + RemoteOffset);
    statusWords = (volatile ULONG *)(contexts->arena + StatusOffset);
    for (i = 0; i < Posted; ++i) {
        buf = contexts->device + BufferOffset + i * BufferBytes;
        if (buf >> 40) {
            status = STATUS_INVALID_PARAMETER;
            goto restore;
        }
        descs[i * 2] = (ULONG)buf;
        descs[i * 2 + 1] = (ULONG)(buf >> 32);
    }
    KeMemoryBarrier();
    // CE destination buffer ring is a source SRNG (producer is the host).
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x00), (ULONG)dst);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x04), (ULONG)(dst >> 32) | ((Entries * 2) << 8));
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x08), 2);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x30), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x34), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x1c), (ULONG)remote);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x20), (ULONG)(remote >> 32));
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x400), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x404), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x10), 0x42);
    // CE destination status ring is a destination SRNG.
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x58), (ULONG)stat);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x5c), (ULONG)(stat >> 32) | ((Entries * 4) << 8));
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x60), (102u << 8) | 4u);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x7c), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x6c), (ULONG)(remote + 4));
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x70), (ULONG)((remote + 4) >> 32));
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x408), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x40c), 0);
    WRITE_REGISTER_ULONG((PULONG)(regs + 0x68), 0x40);
    flags = READ_REGISTER_ULONG((PULONG)(regs + 0xb0));
    WRITE_REGISTER_ULONG((PULONG)(regs + 0xb0), (flags & 0xffff0000u) | BufferBytes);
    KeMemoryBarrier();
    // WLAN_CFG shadow entry 1 targets this ring's head pointer.
    WRITE_REGISTER_ULONG((PULONG)(map + 0x900), Posted * 2);
    start = KeQueryInterruptTime();
    status = STATUS_IO_TIMEOUT;
    do {
        if (stopFlag && *stopFlag) {
            status = STATUS_CANCELLED;
            break;
        }
        KeMemoryBarrier();
        head = remoteWords[1];
        wire->ce1StatusHead = head;
        wire->ce1BufferTail = READ_REGISTER_ULONG((PULONG)(regs + 0x404));
        if (head) {
            for (i = 0; i < 4; ++i)
                wire->ce1StatusWords[i] = statusWords[i];
            bytes = wire->ce1StatusWords[0] >> 16;
            if (!bytes || bytes > BufferBytes || head >= Entries * 4 || (head % 4)) {
                status = STATUS_DEVICE_DATA_ERROR;
                break;
            }
            wire->ce1FirstBufferBytes = bytes;
            RtlCopyMemory(wire->ce1FirstBuffer, contexts->arena + BufferOffset,
                          min(bytes, sizeof(wire->ce1FirstBuffer)));
            status = STATUS_SUCCESS;
            // HTC READY: endpoint 0, payload >= 8, message 1, nonzero
            // credits and credit size. Only then attempt HTT service connect.
            if (bytes >= 16 &&
                (NcmReadLe32(wire->ce1FirstBuffer) & 0xffffu) == 0 &&
                (NcmReadLe32(wire->ce1FirstBuffer) >> 16) >= 8 &&
                (NcmReadLe32(wire->ce1FirstBuffer + 8) & 0xffffu) == 1 &&
                (NcmReadLe32(wire->ce1FirstBuffer + 8) >> 16) != 0 &&
                (NcmReadLe32(wire->ce1FirstBuffer + 12) & 0xffffu) != 0) {
                const ULONG request[] = {0x00080000, 0, 0x03000002, 8};
                const ULONG txOffset = 0x55000;
                ULONG *txDesc = (ULONG *)(contexts->arena + 0x40000);
                ULONGLONG txDma = contexts->device + txOffset;
                ULONGLONG connectStart;
                C_ASSERT(0x55000 + 64 + sizeof(request) <= NcmMhiRddmVectorOffset);
                RtlCopyMemory(contexts->arena + txOffset, request, sizeof(request));
                txDesc[0] = (ULONG)txDma;
                txDesc[1] = (ULONG)(txDma >> 32) | ((ULONG)sizeof(request) << 16);
                txDesc[2] = 0;
                txDesc[3] = 0;
                // Return the first status entry before sending the request.
                WRITE_REGISTER_ULONG((PULONG)(map + 0x904), 4);
                KeMemoryBarrier();
                WRITE_REGISTER_ULONG((PULONG)(map + 0x8fc), 4);
                wire->htcConnectStatus = (ULONG)STATUS_IO_TIMEOUT;
                connectStart = KeQueryInterruptTime();
                do {
                    if (stopFlag && *stopFlag) {
                        wire->htcConnectStatus = (ULONG)STATUS_CANCELLED;
                        break;
                    }
                    KeMemoryBarrier();
                    wire->htcConnectTxTail = *(volatile ULONG *)(contexts->arena + 0x41000);
                    head = remoteWords[1];
                    wire->htcConnectStatusHead = head;
                    if (head >= 8 && head < Entries * 4 && !(head % 4)) {
                        bytes = statusWords[4] >> 16;
                        if (!bytes || bytes > BufferBytes) {
                            wire->htcConnectStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                            break;
                        }
                        wire->htcConnectResponseBytes = bytes;
                        RtlCopyMemory(wire->htcConnectResponse,
                                      contexts->arena + BufferOffset + BufferBytes,
                                      min(bytes, sizeof(wire->htcConnectResponse)));
                        wire->htcConnectStatus = STATUS_SUCCESS;
                        // CONNECT_SERVICE_RESP for HTT must identify service
                        // 0x300 and succeed before asking to connect WMI.
                                     if (bytes >= 20 &&
                            (NcmReadLe32(wire->htcConnectResponse) & 0xffffu) == 0 &&
                            (NcmReadLe32(wire->htcConnectResponse) >> 16) >= 12 &&
                            NcmReadLe32(wire->htcConnectResponse + 8) == 0x03000003 &&
                            (NcmReadLe32(wire->htcConnectResponse + 12) & 0xffu) == 0 &&
                            ((NcmReadLe32(wire->htcConnectResponse + 12) >> 8) & 0xffu) != 0 &&
                            (NcmReadLe32(wire->htcConnectResponse + 12) >> 16) != 0) {
                            const ULONG wmiRequest[] = {0x00080000, 0x00000100,
                                                        0x01000002, 0x00000200};
                            ULONGLONG wmiDma = contexts->device + txOffset + 64;
                            ULONGLONG wmiStart;
                            RtlCopyMemory(contexts->arena + txOffset + 64,
                                          wmiRequest, sizeof(wmiRequest));
                            txDesc[4] = (ULONG)wmiDma;
                            txDesc[5] = (ULONG)(wmiDma >> 32) |
                                        ((ULONG)sizeof(wmiRequest) << 16);
                            txDesc[6] = 0;
                            txDesc[7] = 0;
                            WRITE_REGISTER_ULONG((PULONG)(map + 0x904), 8);
                            KeMemoryBarrier();
                            WRITE_REGISTER_ULONG((PULONG)(map + 0x8fc), 8);
                            wire->wmiConnectStatus = (ULONG)STATUS_IO_TIMEOUT;
                            wmiStart = KeQueryInterruptTime();
                            do {
                                if (stopFlag && *stopFlag) {
                                    wire->wmiConnectStatus = (ULONG)STATUS_CANCELLED;
                                    break;
                                }
                                KeMemoryBarrier();
                                wire->wmiConnectTxTail =
                                    *(volatile ULONG *)(contexts->arena + 0x41000);
                                head = remoteWords[1];
                                wire->wmiConnectStatusHead = head;
                                if (head >= 12 && head < Entries * 4 && !(head % 4)) {
                                    bytes = statusWords[8] >> 16;
                                    if (!bytes || bytes > BufferBytes) {
                                        wire->wmiConnectStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                                        break;
                                    }
                                    wire->wmiConnectResponseBytes = bytes;
                                    RtlCopyMemory(wire->wmiConnectResponse,
                                                  contexts->arena + BufferOffset + 2 * BufferBytes,
                                                  min(bytes, sizeof(wire->wmiConnectResponse)));
                                    wire->wmiConnectStatus = STATUS_SUCCESS;
                                    if (bytes >= 20 &&
                                        (NcmReadLe32(wire->wmiConnectResponse) & 0xffffu) == 0 &&
                                        (NcmReadLe32(wire->wmiConnectResponse) >> 16) >= 12 &&
                                        NcmReadLe32(wire->wmiConnectResponse + 8) == 0x01000003 &&
                                        (NcmReadLe32(wire->wmiConnectResponse + 12) & 0xffu) == 0 &&
                                        ((NcmReadLe32(wire->wmiConnectResponse + 12) >> 8) & 0xffu) != 0 &&
                                         (NcmReadLe32(wire->wmiConnectResponse + 12) >> 16) != 0) {
                                         // Two credits were allocated to WMI in
                                         // the CONNECT_SERVICE request.
                                         wire->wmiCreditsAvailable = 2;
                                        const ULONG setup[] = {0x000c0000, 0x00000200, 5, 0, 0};
                                        ULONGLONG setupDma = contexts->device + txOffset + 128;
                                        ULONGLONG setupStart;
                                        C_ASSERT(0x55000 + 128 + sizeof(setup) <=
                                                 NcmMhiRddmVectorOffset);
                                        RtlCopyMemory(contexts->arena + txOffset + 128,
                                                      setup, sizeof(setup));
                                        txDesc[8] = (ULONG)setupDma;
                                        txDesc[9] = (ULONG)(setupDma >> 32) |
                                                    ((ULONG)sizeof(setup) << 16);
                                        txDesc[10] = 0;
                                        txDesc[11] = 0;
                                        WRITE_REGISTER_ULONG((PULONG)(map + 0x904), 12);
                                        KeMemoryBarrier();
                                        WRITE_REGISTER_ULONG((PULONG)(map + 0x8fc), 12);
                                        wire->htcStartStatus = (ULONG)STATUS_IO_TIMEOUT;
                                        setupStart = KeQueryInterruptTime();
                                        do {
                                            if (stopFlag && *stopFlag) {
                                                wire->htcStartStatus = (ULONG)STATUS_CANCELLED;
                                                break;
                                            }
                                            KeMemoryBarrier();
                                            wire->htcStartTxTail =
                                                *(volatile ULONG *)(contexts->arena + 0x41000);
                                            head = remoteWords[1];
                                            wire->htcStartStatusHead = head;
                                            if (head >= 16 && head < Entries * 4 && !(head % 4)) {
                                                bytes = statusWords[12] >> 16;
                                                if (!bytes || bytes > BufferBytes) {
                                                    wire->htcStartStatus =
                                                        (ULONG)STATUS_DEVICE_DATA_ERROR;
                                                    break;
                                                }
                                                wire->htcFirstEventBytes = bytes;
                                                RtlCopyMemory(wire->htcFirstEvent,
                                                    contexts->arena + BufferOffset + 3 * BufferBytes,
                                                    min(bytes, sizeof(wire->htcFirstEvent)));
                                                // Drain a bounded set of status entries
                                                // to preserve service-ready events.
                                                {
                                                    ULONG next = 3;
                                                    ULONGLONG drainStart = KeQueryInterruptTime();
                                                    while (next < 11 &&
                                                           KeQueryInterruptTime() - drainStart <
                                                               2000ULL * 10000) {
                                                        KeMemoryBarrier();
                                                        head = remoteWords[1];
                                                        if (head >= Entries * 4 || (head % 4))
                                                            break;
                                                        if (head <= next * 4) {
                                                            if (stopFlag && *stopFlag)
                                                                break;
                                                            NcmDelayMs(1);
                                                            continue;
                                                        }
                                                        bytes = statusWords[next * 4] >> 16;
                                                        if (!bytes || bytes > BufferBytes)
                                                            break;
                                                        wire->wmiEventLengths[next - 3] = bytes;
                                                        RtlCopyMemory(wire->wmiEvents[next - 3],
                                                            contexts->arena + BufferOffset +
                                                                next * BufferBytes,
                                                             bytes);
                                                        NcmTrackWmiCredits(wire,
                                                            contexts->arena + BufferOffset + next * BufferBytes,
                                                            bytes);
                                                        wire->wmiEventCount++;
                                                        next++;
                                                        KeMemoryBarrier();
                                                        WRITE_REGISTER_ULONG((PULONG)(map + 0x904),
                                                                             next * 4);
                                                    }
                                                    NcmProbeWmiInit(contexts, wire, map,
                                                                    remoteWords, statusWords,
                                                                    &next, stopFlag);
                                                    if (wire->wmiInitProbeStatus == STATUS_SUCCESS &&
                                                        (!stopFlag || !*stopFlag)) {
                                                        NcmProbeHttVersion(contexts, wire, map, stopFlag);
                                                        if (wire->httProbeStatus == STATUS_SUCCESS &&
                                                            (!stopFlag || !*stopFlag)) {
                                                            NcmProbeHttRxSetup(contexts, wire, map, stopFlag);
                                                            if (wire->httRxSetupStatus == STATUS_SUCCESS &&
                                                                (!stopFlag || !*stopFlag))
                                                                NcmProbeHttAuxRings(contexts, wire, map, stopFlag);
                                                        }
                                                    }
                                                    if (wire->wmiInitProbeStatus == STATUS_SUCCESS &&
                                                        (!stopFlag || !*stopFlag))
                                                        NcmProbePostInitEcho(contexts, wire, map,
                                                                             remoteWords, statusWords,
                                                                             &next, stopFlag);
                                                    NcmCaptureHttEvents(contexts, wire, map);
                                                    if (wire->wmiPostEchoStatus == STATUS_SUCCESS &&
                                                        (!stopFlag || !*stopFlag))
                                                        NcmProbeStationVdev(contexts, wire, map,
                                                                            remoteWords, statusWords,
                                                                            &next, stopFlag, rxState,
                                                                            resources, dump);
                                                    // Legacy ECHO branch is disabled in
                                                    // this version so it cannot consume
                                                    // an additional WMI credit.
                                                    if (wire->wmiEventCount >= 4 &&
                                                        wire->wmiInitProbeStatus == STATUS_NOT_SUPPORTED &&
                                                        (!stopFlag || !*stopFlag)) {
                                                        ULONG echo[] = {
                                                            0x000c0100, 0, 0x0001d001,
                                                            0x00950004, 0x86501234
                                                        };
                                                        ULONG *ce3 = (ULONG *)(contexts->arena + 0x56000);
                                                        ULONGLONG dma = contexts->device + txOffset + 192;
                                                        ULONGLONG echoStart;
                                                        echo[0] |= (NcmReadLe32(wire->wmiConnectResponse + 12) >> 8) & 0xffu;
                                                        RtlCopyMemory(contexts->arena + txOffset + 192,
                                                                      echo, sizeof(echo));
                                                        ce3[0] = (ULONG)dma;
                                                        ce3[1] = (ULONG)(dma >> 32) |
                                                                 ((ULONG)sizeof(echo) << 16);
                                                        // ath12k_hal_ce_src_set_desc encodes the
                                                        // HTC endpoint in metadata bits 15:0.
                                                        ce3[2] = echo[0] & 0xffu;
                                                        ce3[3] = 0;
                                                        wire->wmiEchoStatus = (ULONG)STATUS_IO_TIMEOUT;
                                                        KeMemoryBarrier();
                                                        // Shadow entry 3 is CE3 source.
                                                        WRITE_REGISTER_ULONG((PULONG)(map + 0x908), 4);
                                                        echoStart = KeQueryInterruptTime();
                                                        do {
                                                            PUCHAR frame;
                                                            if (stopFlag && *stopFlag) {
                                                                wire->wmiEchoStatus = (ULONG)STATUS_CANCELLED;
                                                                break;
                                                            }
                                                            KeMemoryBarrier();
                                                            wire->wmiEchoTxTail =
                                                                *(volatile ULONG *)(contexts->arena + 0x57000);
                                                            head = remoteWords[1];
                                                            wire->wmiEchoRxHead = head;
                                                            if (head >= Entries * 4 || (head % 4)) {
                                                                wire->wmiEchoStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                                                                break;
                                                            }
                                                            while (head > next * 4 && next < Posted) {
                                                                bytes = statusWords[next * 4] >> 16;
                                                                if (!bytes || bytes > BufferBytes) {
                                                                    wire->wmiEchoStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                                                                    break;
                                                                }
                                                                frame = contexts->arena + BufferOffset +
                                                                        next * BufferBytes;
                                                                if (bytes >= 20 &&
                                                                    (NcmReadLe32(frame) & 0xffu) == (echo[0] & 0xffu) &&
                                                                    (NcmReadLe32(frame + 8) & 0xffffffu) == 0x1d001u &&
                                                                    NcmReadLe32(frame + 12) == 0x00360004u &&
                                                                    NcmReadLe32(frame + 16) == echo[4]) {
                                                                    wire->wmiEchoBytes = min(bytes, sizeof(wire->wmiEchoFrame));
                                                                    RtlCopyMemory(wire->wmiEchoFrame, frame,
                                                                                  wire->wmiEchoBytes);
                                                                    wire->wmiEchoStatus = STATUS_SUCCESS;
                                                                }
                                                                ++next;
                                                                KeMemoryBarrier();
                                                                WRITE_REGISTER_ULONG((PULONG)(map + 0x904), next * 4);
                                                            }
                                                            if (wire->wmiEchoStatus != (ULONG)STATUS_IO_TIMEOUT)
                                                                break;
                                                            NcmDelayMs(1);
                                                        } while (KeQueryInterruptTime() - echoStart <
                                                                 3000ULL * 10000);
                                                    }
                                                }
                                                wire->htcStartStatus = STATUS_SUCCESS;
                                                break;
                                            }
                                            NcmDelayMs(1);
                                        } while (KeQueryInterruptTime() - setupStart <
                                                 5000ULL * 10000);
                                    } else {
                                        wire->htcStartStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                                    }
                                    break;
                                }
                                NcmDelayMs(1);
                            } while (KeQueryInterruptTime() - wmiStart < 3000ULL * 10000);
                        } else {
                            wire->wmiConnectStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
                        }
                        break;
                    }
                    NcmDelayMs(1);
                } while (KeQueryInterruptTime() - connectStart < 3000ULL * 10000);
            } else {
                wire->htcConnectStatus = (ULONG)STATUS_DEVICE_DATA_ERROR;
            }
            break;
        }
        NcmDelayMs(1);
    } while (KeQueryInterruptTime() - start < 3000ULL * 10000);
    for (i = 0; i < RTL_NUMBER_OF(readOffsets); ++i)
        wire->ce1Registers[i] = READ_REGISTER_ULONG((PULONG)(regs + readOffsets[i]));
restore:
    WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), original);
    if (READ_REGISTER_ULONG((PULONG)(map + 0x310c)) != original)
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    MmUnmapIoSpace(map, 0x100000);
    return status;
}

static VOID NcmSnapshot(NcmProbeDump *dump, const NcmMhiWindow *window)
{
    ULONG i;

    for (i = 0; i < NcmProbeBar0Words; ++i)
        dump->bar0[i] = NcmWindowRead(window, NcmBar0Offsets[i]);
    if (window->bhiOffset == MAXULONG || window->bhiOffset > 0x10000)
        return;
    for (i = 0; i < NcmProbeBhiWords; ++i)
        dump->bhi[i] = NcmWindowRead(window, window->bhiOffset + NcmBhiOffsets[i]);
    // The BHIe registers share the BHI base.
    for (i = 0; i < NcmProbeBhieWords; ++i)
        dump->bhie[i] = NcmWindowRead(window, window->bhiOffset + NcmBhieOffsets[i]);
}

// qcwlan64.sys 0x20BD54: state 0 requests the MHI reset (bit 1), any other
// value writes the MHI state into bits [15:8] and keeps the rest.
static ULONG NcmMhiRequestState(NcmMhiWindow *window, ULONG state)
{
    ULONG ctrl = NcmWindowRead(window, NcmMhiCtrlRegister);
    if (ctrl == MAXULONG)
        return MAXULONG;
    if (state == 0)
        ctrl |= 2u;
    else
        ctrl = (state << 8) | (ctrl & 0xffff00ffu);
    NcmWindowWrite(window, NcmMhiCtrlRegister, ctrl);
    (void)NcmWindowRead(window, NcmMhiCtrlRegister);
    return ctrl;
}

static BOOLEAN NcmWindowWritePair(NcmMhiWindow *window, ULONG lowRegister,
                                 ULONGLONG value, ULONG *evidence)
{
    NcmWindowWrite(window, lowRegister + 4, (ULONG)(value >> 32));
    NcmWindowWrite(window, lowRegister, (ULONG)value);
    evidence[0] = NcmWindowRead(window, lowRegister);
    evidence[1] = NcmWindowRead(window, lowRegister + 4);
    return evidence[0] == (ULONG)value && evidence[1] == (ULONG)(value >> 32);
}

// qcwlan64.sys MHISetPCIEMHICtrlReset (0x217E8C) writes BAR0+0x38 = 2 and
// waits 10 ms. The endpoint clears the request by itself.
static VOID NcmMhiCtrlReset(NcmMhiWindow *window)
{
    ULONG ctrl = NcmWindowRead(window, NcmMhiCtrlRegister);
    if (ctrl == MAXULONG)
        return;
    // The Qualcomm routine stores the literal value 2, not "old | 2".
    NcmWindowWrite(window, NcmMhiCtrlRegister, 2u);
    (void)NcmWindowRead(window, NcmMhiCtrlRegister);
    KeStallExecutionProcessor(10000);
}

// Polls until the endpoint clears the MHI reset request.
static ULONG NcmMhiWaitResetDone(NcmMhiWindow *window)
{
    ULONG ctrl, waited;

    for (waited = 0; waited < 1000; ++waited) {
        ctrl = NcmWindowRead(window, NcmMhiCtrlRegister);
        if (ctrl == MAXULONG)
            return MAXULONG;
        if ((ctrl & 2u) == 0)
            return waited + 1;
        KeStallExecutionProcessor(1000);
    }
    return 0;
}

// Polls BHI EXECENV until it reaches the target environment.
static ULONG NcmWaitExecEnv(NcmMhiWindow *window, ULONG target, ULONG timeoutMs,
                            volatile LONG *removed)
{
    ULONG value, waited;

    for (waited = 0; waited < timeoutMs; ++waited) {
        if (removed && InterlockedCompareExchange(removed, 0, 0))
            return MAXULONG;
        value = NcmWindowRead(window, window->bhiOffset + NcmBhiExecEnv);
        if (value == MAXULONG)
            return MAXULONG;
        if (value == target)
            return waited + 1;
        KeStallExecutionProcessor(1000);
    }
    return 0;
}

// The power-on sequence observed in qcwlan64.sys MHIPMSlaveModePowerOn
// (0x20B23C): the driver picks either MHIClearAllRegs alone (restart reason
// 2) or MHIPCIESwReset(ctx, 1) (0x21788C), which is MHIClearAllRegs
// followed by the SoC global reset (0x217F3C) and the MHI reset request
// (0x217E8C). The cold-start path is the reset variant, and BHIInit already
// cleared the BHIe block before it.
//
// Modes: 0 = reset variant (cold start), 1 = clear only (restart reason 2).
static VOID NcmPowerOnSequence(NDIS_HANDLE adapter, NcmMhiWindow *window,
                               ULONG *slot, ULONG mode)
{
    ULONG before, after, i;

    for (i = 0; i < NcmBhieClearCount; ++i)
        NcmWindowWrite(window, window->bhiOffset + NcmBhieClearFirst + i * 4, 0);
    (void)NcmWindowRead(window, window->bhiOffset + NcmBhieClearFirst);

    for (i = 0; i < sizeof(NcmMhiClearRegisters) / sizeof(NcmMhiClearRegisters[0]); ++i)
        NcmWindowWrite(window, NcmMhiClearRegisters[i], 0);

    if (mode == 0) {
        (void)NcmPulseSocReset(adapter, &before, &after);
        NcmMhiCtrlReset(window);
        slot[NcmAttemptReadyWait] = NcmMhiWaitResetDone(window);
        slot[NcmAttemptMhiState] = NcmWindowRead(window, NcmMhiCtrlRegister);
    }
}

static NTSTATUS NcmAttemptSbl(const PCI_COMMON_CONFIG *pci, NcmBootDma *dma,
                              const NcmBhiIo *io, NcmMhiWindow *window,
                              ULONG *slot)
{
    NcmBhiOwnership ownership = NcmBhiHostOwned;
    NTSTATUS status;
    ULONG bhi = window->bhiOffset;
    ULONGLONG address = NcmBootDmaSblAddress(dma);

    slot[NcmAttemptStatus] = MAXULONG;
    slot[NcmAttemptBhiStatusBefore] = NcmWindowRead(window, bhi + NcmBhiStatus);
    slot[NcmAttemptDoorbellBefore] = NcmWindowRead(window, bhi + NcmBhiDoorbell);
    slot[NcmAttemptExecEnvBefore] = NcmWindowRead(window, bhi + NcmBhiExecEnv);
    slot[NcmAttemptCtrlBefore] = NcmWindowRead(window, NcmMhiCtrlRegister);
    slot[NcmAttemptMhiStatusBefore] = NcmWindowRead(window, NcmMhiStatusRegister);
    slot[NcmAttemptAddressLow] = (ULONG)address;
    slot[NcmAttemptAddressHigh] = (ULONG)(address >> 32);

    status = NcmBhiTransferSbl(pci, dma, io, &ownership);

    slot[NcmAttemptStatus] = (ULONG)status;
    slot[NcmAttemptOwnership] = (ULONG)ownership;
    slot[NcmAttemptBhiStatusAfter] = NcmWindowRead(window, bhi + NcmBhiStatus);
    slot[NcmAttemptDoorbellAfter] = NcmWindowRead(window, bhi + NcmBhiDoorbell);
    slot[NcmAttemptExecEnvAfter] = NcmWindowRead(window, bhi + NcmBhiExecEnv);
    slot[NcmAttemptCtrlAfter] = NcmWindowRead(window, NcmMhiCtrlRegister);
    slot[NcmAttemptMhiStatusAfter] = NcmWindowRead(window, NcmMhiStatusRegister);
    slot[NcmAttemptSizeReadback] = NcmWindowRead(window, bhi + NcmBhiImageBytes);
    return status;
}

// BHIe firmware vector, mirroring Linux mhi_fw_load_bhie and qcwlan64.sys
// MHIDownloadFW (0x20F900): program the vector address/size, ring the
// TXVECDB doorbell with a fresh 30-bit token while preserving the top two
// bits, then poll the BHIe TXVECSTATUS register for the completion code.
//
// The vector table holds 16 bytes per firmware segment: the segment device
// address followed by the number of bytes staged in it, exactly like the
// Linux struct bhi_vec_entry and like the loop that qcwlan64.sys BHIInit
// runs at 0x14020F745.
//
// The completion status lives in BHI+0x168 (BHIe TXVECSTATUS), not in
// BHI+0x2c: that register belongs to the BHI image download that loads the
// SBL. The status field is bits [31:30] and bits [29:0] carry the sequence
// number of the transfer, so the answer can be tied to the doorbell token.
static NTSTATUS NcmAttemptBhie(NcmMhiWindow *window,
                               volatile LONG *stopFlag, ULONG *slot,
                               ULONGLONG vectorAddress, ULONG vectorBytes)
{
    ULONG addressLowReg, addressHighReg, sizeReg, doorbellReg, statusReg;
    ULONG bhiStatusReg;
    ULONG doorbell, value, token;
    ULONG64 stamp;
    ULONGLONG started, elapsed;
    NTSTATUS status = STATUS_SUCCESS;

    addressLowReg = window->bhiOffset + NcmBhieVectorAddressLow;
    addressHighReg = window->bhiOffset + NcmBhieVectorAddressHigh;
    sizeReg = window->bhiOffset + NcmBhieVectorBytes;
    doorbellReg = window->bhiOffset + NcmBhieVectorDoorbell;
    statusReg = window->bhiOffset + NcmBhieVectorStatus;
    bhiStatusReg = window->bhiOffset + NcmBhiStatus;

    slot[NcmAttemptStatus] = MAXULONG;
    slot[NcmAttemptBhiStatusBefore] = NcmWindowRead(window, bhiStatusReg);
    slot[NcmAttemptDoorbellBefore] = NcmWindowRead(window, doorbellReg);
    slot[NcmAttemptAddressLow] = (ULONG)vectorAddress;
    slot[NcmAttemptAddressHigh] = (ULONG)(vectorAddress >> 32);

    NcmWindowWrite(window, addressHighReg, (ULONG)(vectorAddress >> 32));
    NcmWindowWrite(window, addressLowReg, (ULONG)vectorAddress);
    NcmWindowWrite(window, sizeReg, vectorBytes);
    doorbell = NcmWindowRead(window, doorbellReg);
    KeQueryInterruptTimePrecise(&stamp);
    token = (ULONG)(stamp & 0x3fffffff);
    NcmWindowWrite(window, doorbellReg, (doorbell & 0xc0000000u) | token);
    (void)NcmWindowRead(window, doorbellReg);
    slot[NcmAttemptOwnership] = 1; // The vector is published to the endpoint.

    KeQueryInterruptTimePrecise(&stamp);
    started = stamp / 10000;
    for (;;) {
        value = NcmWindowRead(window, statusReg);
        if (value == MAXULONG) {
            status = STATUS_DEVICE_NOT_CONNECTED;
            break;
        }
        if (stopFlag && *stopFlag) {
            status = STATUS_CANCELLED;
            break;
        }
        slot[NcmAttemptPollCount]++;
        slot[NcmAttemptPollLast] = value;
        if ((value >> 30) != 0 && (value & 0x3fffffffu) == token) {
            status = ((value >> 30) == 2) ? STATUS_SUCCESS : STATUS_IO_DEVICE_ERROR;
            // The status must belong to this transfer.
            slot[NcmAttemptSeqMatch] = 1;
            break;
        }
        KeQueryInterruptTimePrecise(&stamp);
        elapsed = stamp / 10000 - started;
        if (elapsed >= NcmTransferTimeoutMs) {
            status = STATUS_IO_TIMEOUT;
            break;
        }
        // The system timer granularity is coarse, so poll with a short stall
        // instead of a delay to catch a fast completion.
        KeStallExecutionProcessor(1000);
    }

    slot[NcmAttemptStatus] = (ULONG)status;
    slot[NcmAttemptBhiStatusAfter] = NcmWindowRead(window, bhiStatusReg);
    slot[NcmAttemptDoorbellAfter] = NcmWindowRead(window, doorbellReg);
    slot[NcmAttemptTxVecStatus] = NcmWindowRead(window, statusReg);
    slot[NcmAttemptTxVecDb] = NcmWindowRead(window, doorbellReg);
    slot[NcmAttemptRxVecStatus] =
        NcmWindowRead(window, window->bhiOffset + NcmBhieRxVectorStatus);
    slot[NcmAttemptBhieSocId] =
        NcmWindowRead(window, window->bhiOffset + NcmBhieSocId);
    slot[NcmAttemptExecEnvAfter] = NcmWindowRead(window, window->bhiOffset + NcmBhiExecEnv);
    slot[NcmAttemptCtrlAfter] = NcmWindowRead(window, NcmMhiCtrlRegister);
    slot[NcmAttemptMhiStatusAfter] = NcmWindowRead(window, NcmMhiStatusRegister);
    slot[NcmAttemptSizeReadback] = NcmWindowRead(window, sizeReg);
    return status;
}

// The READY to M0 transition. The order is the one the Linux kernel uses in
// mhi_ready_state_transition and the one qcwlan64.sys
// MHIReadyStateTransition (0x14020bb24) uses:
//
//   1. wait until MHICTRL no longer requests a reset and MHISTATUS has the
//      READY bit set;
//   2. program the MMIO registers (CCABAP, CRCBAP, ECABAP, MHICFG and the
//      control/data base and limit pairs);
//   3. request the M0 state with MHICTRL.
//
// Writing the M0 state before step 2 puts the endpoint into the system
// error state: the state field of MHISTATUS becomes 0xFF and the SYSERR bit
// is set. That is exactly what the previous probe measured.
static ULONG NcmArmRddm(NcmMhiWindow *window, const NcmMhiContexts *contexts)
{
    NcmFirmwareVectorEntry *vector =
        (NcmFirmwareVectorEntry *)(contexts->arena + NcmMhiRddmVectorOffset);
    ULONG bhi = window->bhiOffset;
    ULONGLONG address = contexts->device + NcmMhiRddmVectorOffset;
    ULONG token = 1 + (ULONG)(KeQueryInterruptTime() % 0x3fffffffu);
    ULONG doorbell;
    ULONG i;

    C_ASSERT(NcmMhiRddmBytes % NcmSegmentBytes == 0);
    C_ASSERT(NcmMhiRddmVectorOffset + NcmMhiRddmBytes / NcmSegmentBytes *
             sizeof(NcmFirmwareVectorEntry) <= NcmMhiRddmOffset);
    C_ASSERT(NcmRddmQ6WindowOffset + NcmRddmQ6WindowBytes <= NcmRddmTraceOffset);
    C_ASSERT(NcmRddmTraceOffset + NcmRddmTraceBytes <= NcmMhiRddmBytes);
    for (i = 0; i < NcmMhiRddmBytes / NcmSegmentBytes; ++i) {
        vector[i].deviceAddress = contexts->device + NcmMhiRddmOffset + i * NcmSegmentBytes;
        vector[i].length = NcmSegmentBytes;
    }
    KeMemoryBarrier();
    doorbell = NcmWindowRead(window, bhi + NcmBhieRxVectorDoorbell);
    if (doorbell == MAXULONG)
        return 0;
    NcmWindowWrite(window, bhi + NcmBhieRxVectorAddressHigh, (ULONG)(address >> 32));
    NcmWindowWrite(window, bhi + NcmBhieRxVectorAddressLow, (ULONG)address);
    NcmWindowWrite(window, bhi + NcmBhieRxVectorSize,
                   NcmMhiRddmBytes / NcmSegmentBytes * sizeof(*vector));
    NcmWindowWrite(window, bhi + NcmBhieRxVectorDoorbell, (doorbell & 0xc0000000u) | token);
    (void)NcmWindowRead(window, bhi + NcmBhieRxVectorDoorbell);
    return token;
}

static VOID NcmReadRddm(NcmMhiWindow *window, const NcmMhiContexts *contexts,
                        volatile LONG *stopFlag, NcmRddmEvidence *rddm)
{
    ULONGLONG start = KeQueryInterruptTime();
    ULONG bhi = window->bhiOffset;

    rddm->status = (ULONG)STATUS_IO_TIMEOUT;
    do {
        if (stopFlag && *stopFlag) {
            rddm->status = (ULONG)STATUS_CANCELLED;
            return;
        }
        rddm->environment = NcmWindowRead(window, bhi + NcmBhiExecEnv);
        rddm->mhiStatus = NcmWindowRead(window, NcmMhiStatusRegister);
        rddm->rxStatus = NcmWindowRead(window, bhi + NcmBhieRxVectorStatus);
        rddm->bhiError = NcmWindowRead(window, bhi + 0x30);
        if (rddm->rxStatus == MAXULONG) {
            rddm->status = (ULONG)STATUS_DEVICE_NOT_CONNECTED;
            return;
        }
        if ((rddm->rxStatus >> 30) == 2 && (rddm->rxStatus & 0x3fffffffu) == rddm->token) {
            KeMemoryBarrier();
            RtlCopyMemory(rddm->header, contexts->arena + NcmMhiRddmOffset,
                          sizeof(rddm->header));
            rddm->headerBytes = sizeof(rddm->header);
            // The crash context continues in the Q6 SRAM, and the firmware
            // log lives in the event trace buffers further down the dump.
            RtlCopyMemory(rddm->q6,
                          contexts->arena + NcmMhiRddmOffset + NcmRddmQ6WindowOffset,
                          sizeof(rddm->q6));
            rddm->q6Bytes = sizeof(rddm->q6);
            RtlCopyMemory(rddm->trace,
                          contexts->arena + NcmMhiRddmOffset + NcmRddmTraceOffset,
                          sizeof(rddm->trace));
            rddm->traceBytes = sizeof(rddm->trace);
            rddm->status = STATUS_SUCCESS;
            return;
        }
        NcmDelayMs(10);
    } while (KeQueryInterruptTime() - start < 3000ULL * 10000);
}

static NTSTATUS NcmMhiReadyTransition(NcmMhiWindow *window,
                                       PDEVICE_OBJECT pdo, ULONG *evidence,
                                       NcmMhiContexts *contexts,
                                       volatile LONG *stopFlag, NcmRddmEvidence *rddm)
{
    ULONG ctrl, status, config, eventDb;
    ULONGLONG start, limit, controlWp;
    NTSTATUS result;

    start = KeQueryInterruptTime();
    for (;;) {
        if (stopFlag && *stopFlag) {
            result = STATUS_CANCELLED;
            goto done;
        }
        ctrl = NcmWindowRead(window, NcmMhiCtrlRegister);
        status = NcmWindowRead(window, NcmMhiStatusRegister);
        if (ctrl == MAXULONG || status == MAXULONG) {
            result = STATUS_DEVICE_NOT_CONNECTED;
            goto done;
        }
        if (status & NcmMhiStatusSysErrMask) {
            evidence[NcmMhiProbeFlags] |= NcmMhiProbeFlagSysErr;
            result = STATUS_IO_DEVICE_ERROR;
            goto done;
        }
        if (!(ctrl & NcmMhiCtrlResetMask) &&
            (status & NcmMhiStatusReadyMask) != 0) {
            evidence[NcmMhiProbeFlags] |= NcmMhiProbeFlagReady;
            break;
        }
        if (KeQueryInterruptTime() - start >= 15000ULL * 10000) {
            result = STATUS_IO_TIMEOUT;
            goto done;
        }
        NcmDelayMs(10);
    }
    evidence[NcmMhiProbeWaitMs] = (ULONG)((KeQueryInterruptTime() - start) / 10000);

    // The capability registers describe what the running firmware supports.
    evidence[NcmMhiProbeVersion] =
        NcmWindowRead(window, NcmMhiVersionRegister);
    evidence[NcmMhiProbeRegLength] =
        NcmWindowRead(window, NcmMhiRegLengthRegister);
    evidence[NcmMhiProbeChanDbOffset] =
        NcmWindowRead(window, NcmMhiChanDbOffsetRegister);
    evidence[NcmMhiProbeEventDbOffset] =
        NcmWindowRead(window, NcmMhiEventDbOffsetRegister);
    config = NcmWindowRead(window, NcmMhiConfigRegister);
    evidence[NcmMhiProbeConfigBefore] = config;
    evidence[NcmMhiProbeStatusBefore] = status;
    evidence[NcmMhiProbeCtrlBefore] = ctrl;
    evidence[NcmMhiProbeExecEnvBefore] =
        NcmWindowRead(window, window->bhiOffset + NcmBhiExecEnv);
    eventDb = evidence[NcmMhiProbeEventDbOffset];
    if (evidence[NcmMhiProbeVersion] != 0x01000000 ||
        evidence[NcmMhiProbeRegLength] < NcmMhiDataLimitHigher + sizeof(ULONG) ||
        evidence[NcmMhiProbeRegLength] > window->mapped ||
        evidence[NcmMhiProbeChanDbOffset] != 0x300 || eventDb != 0x700 ||
        (ULONGLONG)eventDb + NcmMhiEventCount * sizeof(ULONGLONG) > window->mapped ||
        config == MAXULONG || evidence[NcmMhiProbeExecEnvBefore] != 1) {
        result = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto done;
    }

    // 2. Allocate the device space and publish the contexts.
    result = NcmMhiContextsPrepare(pdo, contexts);
    if (!NT_SUCCESS(result))
        goto done;
    if (stopFlag && *stopFlag) {
        NcmMhiContextsFree(contexts);
        result = STATUS_CANCELLED;
        goto done;
    }
    rddm->token = NcmArmRddm(window, contexts);
    evidence[NcmMhiProbeFlags] |= NcmMhiProbeFlagContexts;
    KeMemoryBarrier();
    config = (config & 0xff00ffffu) | (NcmMhiEventCount << 16);
    NcmWindowWrite(window, NcmMhiConfigRegister, config);
    evidence[NcmMhiProbeConfigAfter] = NcmWindowRead(window, NcmMhiConfigRegister);
    // The endpoint address window covers the whole 32-bit device address
    // space. qcwlan64.sys MHIInitMMIO (0x1402172d0) writes 0 to MHICTRLBASE
    // and MHIDATABASE and 0xffffffff to MHICTRLLIMIT and MHIDATALIMIT; the
    // Linux ath12k driver does the same with iova_start/iova_stop. The WLFW
    // memory the firmware asks for is not part of the ring allocation, so a
    // window clipped to the common buffer leaves it unreachable.
    limit = (ULONGLONG)(ULONG)NcmMhiWindowLimit;
    if (evidence[NcmMhiProbeConfigAfter] != config ||
        !NcmWindowWritePair(window, NcmMhiCcAbapLower,
                            contexts->device + NcmMhiChannelContextOffset,
                            &evidence[NcmMhiProbeCcAbapLow]) ||
        !NcmWindowWritePair(window, NcmMhiEcAbapLower,
                            contexts->device + NcmMhiEventContextOffset,
                            &evidence[NcmMhiProbeEcAbapLow]) ||
        !NcmWindowWritePair(window, NcmMhiCrCbapLower,
                            contexts->device + NcmMhiCommandContextOffset,
                            &evidence[NcmMhiProbeCrCbapLow]) ||
        !NcmWindowWritePair(window, NcmMhiCtrlBaseLower, NcmMhiWindowBase,
                            &evidence[NcmMhiProbeCtrlBaseLow]) ||
        !NcmWindowWritePair(window, NcmMhiDataBaseLower, NcmMhiWindowBase,
                            &evidence[NcmMhiProbeDataBaseLow]) ||
        !NcmWindowWritePair(window, NcmMhiCtrlLimitLower, limit,
                            &evidence[NcmMhiProbeCtrlLimitLow]) ||
        !NcmWindowWritePair(window, NcmMhiDataLimitLower, limit,
                            &evidence[NcmMhiProbeDataLimitLow])) {
        result = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto done;
    }

    // The low dword commits the doorbell. No command or data TRE is queued.
    controlWp = NcmMhiControlWritePointer(contexts);
    NcmWindowWrite(window, eventDb + 4, (ULONG)(controlWp >> 32));
    NcmWindowWrite(window, eventDb, (ULONG)controlWp);
    evidence[NcmMhiProbeDbLow] = (ULONG)controlWp;
    evidence[NcmMhiProbeDbHigh] = (ULONG)(controlWp >> 32);
    controlWp = contexts->device + NcmMhiDataEventOffset +
                NcmMhiDataEventBytes - NcmMhiElementBytes;
    NcmWindowWrite(window, eventDb + 12, (ULONG)(controlWp >> 32));
    NcmWindowWrite(window, eventDb + 8, (ULONG)controlWp);

    if (NcmMhiRequestState(window, NcmMhiStateM0) == MAXULONG) {
        result = STATUS_DEVICE_NOT_CONNECTED;
        goto done;
    }
    evidence[NcmMhiProbeCtrlAfter] =
        NcmWindowRead(window, NcmMhiCtrlRegister);

    // Watch the endpoint for a couple of seconds. The state field must
    // become M0 without the system error bit being raised.
    start = KeQueryInterruptTime();
    for (;;) {
        if (stopFlag && *stopFlag) {
            result = STATUS_CANCELLED;
            break;
        }
        status = NcmWindowRead(window, NcmMhiStatusRegister);
        evidence[NcmMhiProbeStatusAfter] = status;
        if (status == MAXULONG) {
            result = STATUS_DEVICE_NOT_CONNECTED;
            break;
        }
        evidence[NcmMhiProbePollCount]++;
        evidence[NcmMhiProbeStateAfter] = (status >> NcmMhiStatusStateShift) & 0xffu;
        if ((status & NcmMhiStatusSysErrMask) ||
            evidence[NcmMhiProbeStateAfter] == NcmMhiStateSysError) {
            evidence[NcmMhiProbeFlags] |= NcmMhiProbeFlagSysErr;
            result = STATUS_IO_DEVICE_ERROR;
            break;
        }
        if (evidence[NcmMhiProbeStateAfter] == NcmMhiStateM0) {
            evidence[NcmMhiProbeFlags] |= NcmMhiProbeFlagM0;
            result = STATUS_SUCCESS;
            break;
        }
        if (KeQueryInterruptTime() - start >= 2000ULL * 10000) {
            result = STATUS_IO_TIMEOUT;
            break;
        }
        NcmDelayMs(1);
    }

    evidence[NcmMhiProbeExecEnvAfter] =
        NcmWindowRead(window, window->bhiOffset + NcmBhiExecEnv);

done:
    evidence[NcmMhiProbeStatus] = (ULONG)result;
    return result;
}

// Completion type 0x21 identifies the command TRE by DMA address and
// returns the completion code in dword0[31:24].
static NTSTATUS NcmMhiProbeCommand(NcmMhiWindow *window, NcmMhiContexts *contexts,
                                  volatile LONG *stopFlag, ULONG *evidence,
                                  ULONG commandWord, ULONG slot, ULONG *cursor)
{
    const ULONG completionType = 0x21u;
    const ULONG completionSuccess = 1u;
    NcmMhiCommandContext *command =
        (NcmMhiCommandContext *)(contexts->arena + NcmMhiCommandContextOffset);
    NcmMhiTre *commandTre = (NcmMhiTre *)(contexts->arena + NcmMhiCommandRingOffset);
    volatile NcmMhiEventContext *event =
        (volatile NcmMhiEventContext *)(contexts->arena + NcmMhiEventContextOffset);
    volatile NcmMhiTre *entries =
        (volatile NcmMhiTre *)(contexts->arena + NcmMhiControlEventOffset);
    const ULONGLONG treAddress = contexts->device + NcmMhiCommandRingOffset +
                                 slot * NcmMhiElementBytes;
    const ULONGLONG controlBase = contexts->device + NcmMhiControlEventOffset;
    const ULONGLONG wp = treAddress + NcmMhiElementBytes;
    ULONG consumed = *cursor;
    ULONGLONG start;

    if (stopFlag && *stopFlag)
        return STATUS_CANCELLED;

    commandTre[slot].dword1 = commandWord;
    command->wp = wp;
    KeMemoryBarrier();
    NcmWindowWrite(window, NcmMhiCrDbHigher, (ULONG)(wp >> 32));
    NcmWindowWrite(window, NcmMhiCrDbLower, (ULONG)wp);
    evidence[NcmCommandDoorbellLow] = (ULONG)wp;
    evidence[NcmCommandDoorbellHigh] = (ULONG)(wp >> 32);
    evidence[NcmCommandFlags] = 1;

    start = KeQueryInterruptTime();
    for (;;) {
        ULONG status = NcmWindowRead(window, NcmMhiStatusRegister);
        ULONGLONG rp = event->rp;
        ULONG produced;

        evidence[NcmCommandMhiStatus] = status;
        if (status == MAXULONG)
            return STATUS_DEVICE_NOT_CONNECTED;
        if (status & NcmMhiStatusSysErrMask)
            return STATUS_IO_DEVICE_ERROR;
        if (stopFlag && *stopFlag)
            return STATUS_CANCELLED;
        if (rp < controlBase || rp - controlBase >= NcmMhiControlEventBytes ||
            (rp - controlBase) % NcmMhiElementBytes)
            return STATUS_DATA_ERROR;
        produced = (ULONG)((rp - controlBase) / NcmMhiElementBytes);
        if (produced < consumed)
            return STATUS_DATA_ERROR;

        // This probe never replenishes the initial credits, so RP cannot wrap.
        KeMemoryBarrier();
        for (; consumed < produced; ++consumed) {
            ULONG dword1 = entries[consumed].dword1;
            ULONG dword0 = entries[consumed].dword0;
            ULONGLONG pointer = entries[consumed].pointer;

            evidence[NcmCommandEventsSeen] = consumed + 1;
            evidence[NcmCommandEventPointerLow] = (ULONG)pointer;
            evidence[NcmCommandEventPointerHigh] = (ULONG)(pointer >> 32);
            evidence[NcmCommandEventDword0] = dword0;
            evidence[NcmCommandEventDword1] = dword1;
            if (((dword1 >> 16) & 0xffu) == completionType && pointer == treAddress) {
                evidence[NcmCommandFlags] |= 2;
                *cursor = consumed + 1;
                return (dword0 >> 24) == completionSuccess
                    ? STATUS_SUCCESS : STATUS_IO_DEVICE_ERROR;
            }
        }
        if (KeQueryInterruptTime() - start >= 2000ULL * 10000)
            return STATUS_IO_TIMEOUT;
        NcmDelayMs(1);
    }
}

static ULONG NcmReadLe16(const UCHAR *bytes)
{
    return (ULONG)bytes[0] | ((ULONG)bytes[1] << 8);
}

static ULONG NcmReadLe32(const UCHAR *bytes)
{
    ULONG value;
    RtlCopyMemory(&value, bytes, sizeof(value));
    return value;
}

// FNV-1a over the captured bytes. It only has to detect a change in the
// captured payload, the dump keeps the bytes themselves.
static ULONG NcmChecksumBytes(const UCHAR *bytes, ULONG length)
{
    ULONG hash = 2166136261u, i;

    for (i = 0; i < length; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

enum {
    NcmQrtrProbeNode = 1,
    NcmQrtrProbePort = 0x4000,
    NcmQmiIndRegisterMsg = 0x20,
    NcmQmiWlanMode = 0x22,
    NcmQmiWlanCfg = 0x23,
    NcmQmiTargetCap = 0x24,
    NcmQmiBdfDownload = 0x25,
    NcmQmiWlanIni = 0x2f,
    NcmQmiHostCapMsg = 0x34,
    NcmQmiRequestMem = 0x35,
    NcmQmiRespondMem = 0x36,
    NcmQmiMemReady = 0x37,
    NcmQmiFwReady = 0x38,
    NcmQmiM3Info = 0x3c,
    NcmQmiPhyCap = 0x57,
    NcmIpcrTxPacketStride = 0x100
};

// The QMI IDL of the WLANFW service caps a board-data request at 6182 bytes.
// That is exactly the 38 bytes of the surrounding TLVs plus a 6144 byte data
// chunk, so the chunk size and the TLV layout are confirmed by the limit.
enum {
    NcmQmiBdfTypeBin = 0,
    NcmQmiBdfTypeElf = 1,
    NcmQmiBdfTypeRegdb = 4,
    NcmQmiBdfChunkBytes = 6144,
    NcmQmiBdfRequestBytes = 6182,
    NcmQmiM3InfoBytes = 18,
    NcmQmiTlvBytes = NcmQmiBdfRequestBytes,
    NcmWlfwBdfFileCount = 2,
    // The calibration identifier the Linux ath12k uses when the target
    // capability response carries no board information. The response of
    // this firmware has no board TLV, so the default is the right value.
    NcmQmiBoardIdDefault = 0xff
};

// The steps of the handshake, in the order the Linux ath12k driver uses
// them: the capability exchange first, then the memory exchange, then the
// board data and finally the address of the M3 firmware. Once the firmware
// announces that it is ready, the WLAN stack is started with three more
// requests: the initialisation, the configuration of the copy engines and
// the mode that switches the stack on.
enum {
    NcmQmiStepPhyCap = 0,
    NcmQmiStepIndRegister,
    NcmQmiStepHostCap,
    NcmQmiStepRespondMem,
    NcmQmiStepTargetCap,
    NcmQmiStepBdf,
    NcmQmiStepM3Info,
    NcmQmiStepWaitFwReady,
    NcmQmiStepWlanIni,
    NcmQmiStepWlanCfg,
    NcmQmiStepWlanMode,
    NcmQmiStepDone
};

// The copy engine layout of the WCN7850. These are the values the Linux
// ath12k driver hands to the firmware in the WLAN configuration request:
// the pipe number, the direction, the number of entries, the maximum size
// of an entry and the flags of every pipe.
enum {
    NcmQmiPipeDirIn = 1,
    NcmQmiPipeDirOut = 2,
    NcmQmiPipeDirInOut = 3,
    NcmQmiPipeDirInOutH2h = 4,
    NcmQmiCeAttrFlags = 0,
    NcmQmiCeAttrDisIntr = 8,
    NcmQmiTargetCeCount = 9,
    NcmQmiServiceCeCount = 14
};

static const ULONG NcmQmiTargetCe[NcmQmiTargetCeCount][5] = {
    { 0, NcmQmiPipeDirOut,      32,  2048, NcmQmiCeAttrFlags },
    { 1, NcmQmiPipeDirIn,       32,  2048, NcmQmiCeAttrFlags },
    { 2, NcmQmiPipeDirIn,       32,  2048, NcmQmiCeAttrFlags },
    { 3, NcmQmiPipeDirOut,      32,  2048, NcmQmiCeAttrFlags },
    { 4, NcmQmiPipeDirOut,     256,   256,
      NcmQmiCeAttrFlags | NcmQmiCeAttrDisIntr },
    { 5, NcmQmiPipeDirIn,       32,  2048, NcmQmiCeAttrFlags },
    { 6, NcmQmiPipeDirInOut,    32, 16384, NcmQmiCeAttrFlags },
    { 7, NcmQmiPipeDirInOutH2h,  0,     0,
      NcmQmiCeAttrFlags | NcmQmiCeAttrDisIntr },
    { 8, NcmQmiPipeDirInOut,    32, 16384, NcmQmiCeAttrFlags }
};

// The service map of the WCN7850: the service identifier, the direction and
// the pipe that carries it. The identifiers are the HTC service groups of
// the Linux driver.
static const ULONG NcmQmiServiceCe[NcmQmiServiceCeCount][3] = {
    { 0x0104, NcmQmiPipeDirOut, 3 },  // WMI data VO, host to target
    { 0x0104, NcmQmiPipeDirIn,  2 },  // WMI data VO, target to host
    { 0x0102, NcmQmiPipeDirOut, 3 },  // WMI data BK, host to target
    { 0x0102, NcmQmiPipeDirIn,  2 },  // WMI data BK, target to host
    { 0x0101, NcmQmiPipeDirOut, 3 },  // WMI data BE, host to target
    { 0x0101, NcmQmiPipeDirIn,  2 },  // WMI data BE, target to host
    { 0x0103, NcmQmiPipeDirOut, 3 },  // WMI data VI, host to target
    { 0x0103, NcmQmiPipeDirIn,  2 },  // WMI data VI, target to host
    { 0x0100, NcmQmiPipeDirOut, 3 },  // WMI control, host to target
    { 0x0100, NcmQmiPipeDirIn,  2 },  // WMI control, target to host
    { 0x0001, NcmQmiPipeDirOut, 0 },  // reserved control, host to target
    { 0x0001, NcmQmiPipeDirIn,  2 },  // reserved control, target to host
    { 0x0300, NcmQmiPipeDirOut, 4 },  // HTT data, host to target
    { 0x0300, NcmQmiPipeDirIn,  1 }   // HTT data, target to host
};

typedef struct {
    ULONG step;
    ULONG bdfIndex;         // 0 = regulatory database, 1 = board data
    ULONG bdfType;          // kind of the file in flight
    ULONG bdfRemaining;     // bytes of the current file that are missing
    ULONG bdfSegId;         // segment counter of the current file
    ULONG bdfFileBytes;     // bytes of the current file already sent
    ULONG bdfChunkBytes;    // bytes carried by the request in flight
    BOOLEAN bdfActive;
    USHORT msgId;           // message id of the request in flight
    ULONG tlvBytes;
    UCHAR tlv[NcmQmiTlvBytes];
    ULONG fileId;           // board id the firmware reported
    NcmFirmwareFile file[NcmWlfwFileCount];
    BOOLEAN filesLoaded;
    NTSTATUS fileStatus;
    PVOID m3Block;
    SIZE_T m3Allocated;
    ULONG m3Address;
    BOOLEAN m3Ready;
    // The handshake step every request belongs to. The trace uses it to
    // name the request that the firmware rejected.
    ULONG stepOf[NcmQmiTraceEntries];
} NcmQmiScript;

static const UCHAR NcmQmiIndRegister[] = {
    0x10, 1, 0, 1,                     // FW ready
    0x15, 4, 0, 0x4c, 0x45, 0x4e, 0x4b, // WLFW client ID
    0x16, 1, 0, 1,                     // Request memory
    0x17, 1, 0, 1,                     // FW memory ready
    0x18, 1, 0, 1,                     // FW init done
    0x1b, 1, 0, 1                      // Calibration done
};

static const UCHAR NcmQmiHostCap[] = {
    0x10, 4, 0, 1, 0, 0, 0,             // One client (u32)
    0x13, 1, 0, 0x0e,                   // Internal sleep clock, PC host and PCIe reset
    0x14, 1, 0, 1,                      // Host supports the board-data exchange
    0x16, 1, 0, 1,                      // M3 loader support (WCN7850 hw2.0)
    0x17, 1, 0, 1,                      // M3 cache support
    0x1a, 1, 0, 0,                      // Calibration not yet done
    0x1c, 1, 0, 0,                      // Default target memory configuration
    0x27, 8, 0, 0x18, 0, 0, 0, 0, 0, 0, 0  // WCN7850 feature bitmap
};

// The smallest request still fits into the short buffer next to the QRTR
// greeting, and the largest one into the dedicated transfer buffer.
C_ASSERT(NcmMhiIpcrTxBufferOffset + NcmIpcrTxPacketStride <= NcmMhiIpcrRxBufferOffset);
C_ASSERT(NcmWlfwMaxMemReplyBytes + 40 <= NcmIpcrTxPacketStride);
C_ASSERT(NcmMhiIpcrTxLargeBytes >= 32 + 7 + NcmQmiBdfRequestBytes);

// Writes a TLV header and returns the cursor behind it. The QMI framing
// uses a one byte type and a two byte little endian length.
static UCHAR *NcmQmiPutTlv(UCHAR *cursor, UCHAR type, ULONG length)
{
    cursor[0] = type;
    cursor[1] = (UCHAR)(length & 0xff);
    cursor[2] = (UCHAR)((length >> 8) & 0xff);
    return cursor + 3;
}

// Loads the three files the handshake needs. They are read once so a
// missing file is reported before the endpoint is asked for board data.
static NTSTATUS NcmQmiLoadFiles(NcmQmiScript *script, PDRIVER_OBJECT driver)
{
    ULONG index;

    if (script->filesLoaded)
        return script->fileStatus;
    script->filesLoaded = TRUE;
    script->fileStatus = STATUS_SUCCESS;
    for (index = 0; index < NcmWlfwFileCount; ++index) {
        NTSTATUS status = NcmLoadWlfwFile(driver, index, &script->file[index]);
        if (!NT_SUCCESS(status)) {
            script->fileStatus = status;
            break;
        }
    }
    return script->fileStatus;
}

// Builds one board-data request. The payload follows the QMI IDL of the
// WLANFW service: the request carries the file id, the number of bytes
// that are still missing, the segment number, the chunk itself and the
// flags that mark the last chunk and the kind of file. The data is a
// variable length byte array, so it is prefixed with its own length.
static ULONG NcmQmiBuildBdf(NcmQmiScript *script)
{
    const NcmFirmwareFile *file = &script->file[script->bdfIndex];
    ULONG type = script->bdfType;
    ULONG remaining = script->bdfRemaining;
    ULONG dataBytes = remaining > NcmQmiBdfChunkBytes ? NcmQmiBdfChunkBytes
                                                      : remaining;
    ULONG offset = file->length - remaining;
    ULONG fileId = script->fileId;
    ULONG segId = script->bdfSegId;
    BOOLEAN last = remaining <= NcmQmiBdfChunkBytes;
    UCHAR *cursor = script->tlv;

    cursor = NcmQmiPutTlv(cursor, 0x01, 1);
    *cursor++ = 1;
    cursor = NcmQmiPutTlv(cursor, 0x10, 4);
    RtlCopyMemory(cursor, &fileId, sizeof(fileId));
    cursor += sizeof(fileId);
    cursor = NcmQmiPutTlv(cursor, 0x11, 4);
    RtlCopyMemory(cursor, &remaining, sizeof(remaining));
    cursor += sizeof(remaining);
    cursor = NcmQmiPutTlv(cursor, 0x12, 4);
    RtlCopyMemory(cursor, &segId, sizeof(segId));
    cursor += sizeof(segId);
    cursor = NcmQmiPutTlv(cursor, 0x13, 2 + dataBytes);
    *cursor++ = (UCHAR)(dataBytes & 0xff);
    *cursor++ = (UCHAR)((dataBytes >> 8) & 0xff);
    RtlCopyMemory(cursor, (PUCHAR)file->bytes + offset, dataBytes);
    cursor += dataBytes;
    cursor = NcmQmiPutTlv(cursor, 0x14, 1);
    *cursor++ = last ? 1 : 0;
    cursor = NcmQmiPutTlv(cursor, 0x15, 1);
    *cursor++ = (UCHAR)type;
    script->tlvBytes = (ULONG)(cursor - script->tlv);
    script->bdfChunkBytes = dataBytes;
    return dataBytes;
}

// Publishes the M3 firmware in memory the endpoint can read. The firmware
// asks for it by address, so the buffer has to be physically contiguous
// below 4 GiB, exactly like the memory it asked for itself.
static NTSTATUS NcmQmiPrepareM3(NcmQmiScript *script)
{
    PHYSICAL_ADDRESS lowest = {0};
    PHYSICAL_ADDRESS highest = {MAXULONG};
    PHYSICAL_ADDRESS boundary = {0};
    NcmFirmwareFile *file = &script->file[NcmWlfwM3File];
    SIZE_T bytes = (SIZE_T)file->length + NcmWlfwAlignment;
    PHYSICAL_ADDRESS physical;
    ULONGLONG aligned;
    PVOID block;

    if (script->m3Ready)
        return STATUS_SUCCESS;
    if (!file->bytes)
        return STATUS_DEVICE_NOT_READY;
    block = MmAllocateContiguousMemorySpecifyCache(bytes, lowest, highest,
                                                   boundary, MmNonCached);
    if (!block)
        return STATUS_INSUFFICIENT_RESOURCES;
    physical = MmGetPhysicalAddress(block);
    aligned = ((ULONGLONG)physical.QuadPart + (NcmWlfwAlignment - 1)) &
              ~((ULONGLONG)NcmWlfwAlignment - 1);
    if (aligned + file->length > (ULONGLONG)physical.QuadPart + bytes) {
        MmFreeContiguousMemorySpecifyCache(block, bytes, MmNonCached);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlCopyMemory((PUCHAR)block + (aligned - (ULONGLONG)physical.QuadPart),
                  file->bytes, file->length);
    script->m3Block = block;
    script->m3Allocated = bytes;
    script->m3Address = (ULONG)aligned;
    script->m3Ready = TRUE;
    return STATUS_SUCCESS;
}

// Publishes the address and the size of the M3 firmware.
static VOID NcmQmiBuildM3Info(NcmQmiScript *script)
{
    ULONGLONG address = script->m3Address;
    ULONG size = script->file[NcmWlfwM3File].length;
    UCHAR *cursor = script->tlv;

    cursor = NcmQmiPutTlv(cursor, 0x01, 8);
    RtlCopyMemory(cursor, &address, sizeof(address));
    cursor += sizeof(address);
    cursor = NcmQmiPutTlv(cursor, 0x02, 4);
    RtlCopyMemory(cursor, &size, sizeof(size));
    cursor += sizeof(size);
    script->tlvBytes = (ULONG)(cursor - script->tlv);
}

// The first request of the WLAN start sequence. It only asks the firmware
// to turn its log on. The optional flag of the QMI encoding is not part of
// the wire format, so the request carries a single byte.
static VOID NcmQmiBuildWlanIni(NcmQmiScript *script)
{
    UCHAR *cursor = script->tlv;

    cursor = NcmQmiPutTlv(cursor, 0x10, 1);
    *cursor++ = 1;
    script->tlvBytes = (ULONG)(cursor - script->tlv);
}

// The configuration of the WLAN stack. It tells the firmware which copy
// engines it owns, how they are connected to the services and which host
// version speaks to it. The arrays are prefixed with their own length as a
// single byte, exactly like the Linux QMI encoder writes them.
static VOID NcmQmiBuildWlanCfg(NcmQmiScript *script)
{
    static const ULONG shadow[] = {0x01b80400, 0x01b85400, 0x01b8540c,
                                   0x01b86400, 0x01b83400, 0x01b8340c,
                                   0x01b88400};
    UCHAR *cursor = script->tlv;
    ULONG index;

    cursor = NcmQmiPutTlv(cursor, 0x10, 3);
    cursor[0] = 'W';
    cursor[1] = 'I';
    cursor[2] = 'N';
    cursor += 3;

    cursor = NcmQmiPutTlv(cursor, 0x11, 1 + NcmQmiTargetCeCount * 20);
    *cursor++ = (UCHAR)NcmQmiTargetCeCount;
    for (index = 0; index < NcmQmiTargetCeCount; ++index) {
        ULONG field;
        for (field = 0; field < 5; ++field) {
            ULONG value = NcmQmiTargetCe[index][field];
            RtlCopyMemory(cursor, &value, sizeof(value));
            cursor += sizeof(value);
        }
    }

    cursor = NcmQmiPutTlv(cursor, 0x12, 1 + NcmQmiServiceCeCount * 12);
    *cursor++ = (UCHAR)NcmQmiServiceCeCount;
    for (index = 0; index < NcmQmiServiceCeCount; ++index) {
        ULONG field;
        for (field = 0; field < 3; ++field) {
            ULONG value = NcmQmiServiceCe[index][field];
            RtlCopyMemory(cursor, &value, sizeof(value));
            cursor += sizeof(value);
        }
    }

    // Only CE rings built by this diagnostic are listed, in host shadow
    // slot order: CE0 source, CE2 buffers/status, CE3 source,
    // CE1 buffers/status and CE4 source.
    cursor = NcmQmiPutTlv(cursor, 0x17, 1 + sizeof(shadow));
    *cursor++ = (UCHAR)RTL_NUMBER_OF(shadow);
    RtlCopyMemory(cursor, shadow, sizeof(shadow));
    cursor += sizeof(shadow);
    script->tlvBytes = (ULONG)(cursor - script->tlv);
}

// The last request of the WLAN start sequence. Mode zero is the normal
// 802.11 mode, the hardware debug flag stays off.
static VOID NcmQmiBuildWlanMode(NcmQmiScript *script)
{
    UCHAR *cursor = script->tlv;
    ULONG mode = 0;

    cursor = NcmQmiPutTlv(cursor, 0x01, 4);
    RtlCopyMemory(cursor, &mode, sizeof(mode));
    cursor += sizeof(mode);
    cursor = NcmQmiPutTlv(cursor, 0x10, 1);
    *cursor++ = 0;
    script->tlvBytes = (ULONG)(cursor - script->tlv);
}

// Prepares the next request of the handshake. A pending status means the
// endpoint has not sent the indication this step waits for.
static NTSTATUS NcmQmiPrepareNext(NcmQmiScript *script, NcmWlfwMemory *memory,
                                  ULONG *evidence)
{
    for (;;) {
        // The request that is built now becomes the next entry of the
        // trace, so the step it belongs to is remembered here.
        ULONG slot = evidence[NcmIpcrQmiSent];

        if (slot >= NcmQmiTraceEntries)
            return STATUS_INSUFFICIENT_RESOURCES;
        switch (script->step) {
        case NcmQmiStepPhyCap:
            script->stepOf[slot] = script->step;
            script->msgId = NcmQmiPhyCap;
            script->tlvBytes = 0;
            script->step = NcmQmiStepIndRegister;
            return STATUS_SUCCESS;
        case NcmQmiStepIndRegister:
            script->stepOf[slot] = script->step;
            script->msgId = NcmQmiIndRegisterMsg;
            RtlCopyMemory(script->tlv, NcmQmiIndRegister,
                          sizeof(NcmQmiIndRegister));
            script->tlvBytes = sizeof(NcmQmiIndRegister);
            script->step = NcmQmiStepHostCap;
            return STATUS_SUCCESS;
        case NcmQmiStepHostCap:
            script->stepOf[slot] = script->step;
            script->msgId = NcmQmiHostCapMsg;
            RtlCopyMemory(script->tlv, NcmQmiHostCap, sizeof(NcmQmiHostCap));
            script->tlvBytes = sizeof(NcmQmiHostCap);
            script->step = NcmQmiStepRespondMem;
            return STATUS_SUCCESS;
        case NcmQmiStepRespondMem:
            if (!memory->count)
                return STATUS_PENDING;
            if (!memory->replyBytes) {
                // The firmware needs real contiguous physical memory below
                // 4 GiB, not a slice of the ring common buffer.
                NTSTATUS status = NcmWlfwAllocateMemory(memory);
                evidence[NcmIpcrMemAllocStatus] = (ULONG)status;
                if (!NT_SUCCESS(status))
                    return status;
                status = NcmWlfwPrepareMemory(memory);
                evidence[NcmIpcrMemPrepareStatus] = (ULONG)status;
                if (!NT_SUCCESS(status))
                    return status;
                evidence[NcmIpcrMemAddr0Low] = (ULONG)memory->address[0];
                evidence[NcmIpcrMemAddr0High] = (ULONG)(memory->address[0] >> 32);
                if (memory->count > 1) {
                    evidence[NcmIpcrMemAddr1Low] = (ULONG)memory->address[1];
                    evidence[NcmIpcrMemAddr1High] = (ULONG)(memory->address[1] >> 32);
                }
            }
            script->stepOf[slot] = script->step;
            script->msgId = NcmQmiRespondMem;
            RtlCopyMemory(script->tlv, memory->reply, memory->replyBytes);
            script->tlvBytes = memory->replyBytes;
            script->step = NcmQmiStepTargetCap;
            return STATUS_SUCCESS;
        case NcmQmiStepTargetCap:
            if (!evidence[NcmIpcrMemReady])
                return STATUS_PENDING;
            script->stepOf[slot] = script->step;
            script->msgId = NcmQmiTargetCap;
            script->tlvBytes = 0;
            script->step = NcmQmiStepBdf;
            return STATUS_SUCCESS;
        case NcmQmiStepBdf:
            if (!script->bdfActive) {
                if (script->bdfIndex >= NcmWlfwBdfFileCount) {
                    script->step = NcmQmiStepM3Info;
                    break;
                }
                if (!script->file[script->bdfIndex].bytes)
                    return STATUS_DEVICE_NOT_READY;
                script->bdfRemaining = script->file[script->bdfIndex].length;
                script->bdfType = script->bdfIndex == NcmWlfwRegdbFile
                                ? NcmQmiBdfTypeRegdb : NcmQmiBdfTypeElf;
                script->bdfSegId = 0;
                script->bdfFileBytes = 0;
                script->bdfActive = TRUE;
                // The firmware reports the board it runs on; the board data
                // request has to name the same identifier. This firmware
                // sends no board information, so the default identifier of
                // the Linux driver is used.
                script->fileId = evidence[NcmIpcrTargetBoardId];
            }
            NcmQmiBuildBdf(script);
            script->stepOf[slot] = script->step;
            script->msgId = NcmQmiBdfDownload;
            script->bdfFileBytes += script->bdfChunkBytes;
            script->bdfRemaining -= script->bdfRemaining > NcmQmiBdfChunkBytes
                                 ? NcmQmiBdfChunkBytes : script->bdfRemaining;
            script->bdfSegId++;
            if (!script->bdfRemaining) {
                script->bdfActive = FALSE;
                script->bdfIndex++;
            }
            return STATUS_SUCCESS;
        case NcmQmiStepM3Info:
            if (!script->m3Ready) {
                NTSTATUS status = NcmQmiPrepareM3(script);
                if (!NT_SUCCESS(status))
                    return status;
            }
            NcmQmiBuildM3Info(script);
            script->stepOf[slot] = script->step;
            script->msgId = NcmQmiM3Info;
            script->step = NcmQmiStepWaitFwReady;
            return STATUS_SUCCESS;
        case NcmQmiStepWaitFwReady:
            // The firmware announces with an indication that it finished the
            // boot. The WLAN stack is only started after that indication.
            if (!evidence[NcmIpcrFwReady])
                return STATUS_PENDING;
            script->step = NcmQmiStepWlanIni;
            break;
        case NcmQmiStepWlanIni:
            NcmQmiBuildWlanIni(script);
            script->stepOf[slot] = script->step;
            script->msgId = NcmQmiWlanIni;
            script->step = NcmQmiStepWlanCfg;
            return STATUS_SUCCESS;
        case NcmQmiStepWlanCfg:
            NcmQmiBuildWlanCfg(script);
            script->stepOf[slot] = script->step;
            script->msgId = NcmQmiWlanCfg;
            script->step = NcmQmiStepWlanMode;
            return STATUS_SUCCESS;
        case NcmQmiStepWlanMode:
            NcmQmiBuildWlanMode(script);
            script->stepOf[slot] = script->step;
            script->msgId = NcmQmiWlanMode;
            script->step = NcmQmiStepDone;
            return STATUS_SUCCESS;
        default:
            return STATUS_DEVICE_NOT_READY;
        }
    }
}

static VOID NcmRecordMemRequest(const UCHAR *bytes, ULONG length, ULONG *evidence,
                                NcmWlfwMemory *memory, NcmQmiWireEvidence *wire)
{
    ULONG count, index, offset = 1, firstSize = 0, firstType = 0;
    ULONG secondSize = 0, secondType = 0;
    ULONGLONG total = 0;

    if (memory->count || !length || !bytes[0] || bytes[0] > NcmWlfwMaxRegions)
        return;
    count = bytes[0];
    for (index = 0; index < count; ++index) {
        ULONG size, type, configs;
        if (length - offset < 9)
            return;
        size = NcmReadLe32(bytes + offset);
        type = NcmReadLe32(bytes + offset + 4);
        configs = bytes[offset + 8];
        offset += 9;
        if (configs)
            return;
        memory->request[index].size = size;
        memory->request[index].type = type;
        total += size;
        if (index == 0) {
            firstSize = size;
            firstType = type;
        } else if (index == 1) {
            secondSize = size;
            secondType = type;
        }
    }
    if (offset != length || total > MAXULONG)
        return;
    memory->count = count;
    evidence[NcmIpcrMemSegments] = count;
    evidence[NcmIpcrMemFirstSize] = firstSize;
    evidence[NcmIpcrMemFirstType] = firstType;
    evidence[NcmIpcrMemSecondSize] = secondSize;
    evidence[NcmIpcrMemSecondType] = secondType;
    evidence[NcmIpcrMemTotal] = (ULONG)total;
    if (wire && length <= sizeof(wire->request)) {
        RtlCopyMemory(wire->request, bytes, length);
        wire->requestBytes = length;
        wire->requestChecksum = NcmChecksumBytes(bytes, length);
    }
}

static VOID NcmInspectQrtr(const UCHAR *bytes, ULONG length, ULONG *evidence,
                            NcmWlfwMemory *memory, NcmQmiWireEvidence *wire,
                            NcmQmiScript *script, ULONG *trace)
{
    ULONG type, bodyLength, bodyOffset, srcNode, srcPort, dstNode, dstPort;
    ULONG control[5];
    USHORT expectedMsg = script->msgId;

    if (!length)
        return;
    if (bytes[0] == 1 && length >= 32) {
        type = NcmReadLe32(bytes + 4);
        srcNode = NcmReadLe32(bytes + 8);
        srcPort = NcmReadLe32(bytes + 12);
        bodyLength = NcmReadLe32(bytes + 20);
        dstNode = NcmReadLe32(bytes + 24);
        dstPort = NcmReadLe32(bytes + 28);
        bodyOffset = 32;
    } else if (bytes[0] == 3 && length >= 16) {
        type = bytes[1];
        bodyLength = NcmReadLe32(bytes + 4);
        srcNode = NcmReadLe16(bytes + 8);
        srcPort = NcmReadLe16(bytes + 10);
        dstNode = NcmReadLe16(bytes + 12);
        dstPort = NcmReadLe16(bytes + 14);
        bodyOffset = 16 + bytes[3];
    } else {
        return;
    }
    if (bodyOffset > length || bodyLength > length - bodyOffset ||
        bodyLength < sizeof(ULONG))
        return;
    if (type == 1 && evidence[NcmIpcrQmiSent] &&
        srcNode == evidence[NcmIpcrWlfwNode] && srcPort == evidence[NcmIpcrWlfwPort] &&
        dstNode == NcmQrtrProbeNode && dstPort == NcmQrtrProbePort) {
        const UCHAR *qmi = bytes + bodyOffset;
        ULONG remaining, offset = 7;
        ULONG sent = evidence[NcmIpcrQmiSent];
        ULONG result = MAXULONG, error = MAXULONG;
        ULONG msg;
        BOOLEAN memRequest, response;
        if (bodyLength < offset || sent > NcmMhiIpcrRingBytes / NcmMhiElementBytes)
            return;
        msg = NcmReadLe16(qmi + 3);
        memRequest = qmi[0] == 4 && msg == NcmQmiRequestMem;
        response = qmi[0] == 2 && NcmReadLe16(qmi + 1) == sent &&
                   msg == expectedMsg;
        remaining = NcmReadLe16(qmi + 5);
        if (remaining != bodyLength - offset)
            return;
        if (qmi[0] == 4 && msg == NcmQmiFwReady) {
            // The firmware is done with the handshake and the WLAN stack
            // can be started.
            evidence[NcmIpcrFwReady] = 1;
            return;
        }
        if (qmi[0] == 4 && msg == NcmQmiMemReady && memory->replyBytes) {
            evidence[NcmIpcrMemReady] = 1;
            return;
        }
        if (!memRequest && !response)
            return;
        while (remaining >= 3) {
            ULONG tlvLength = NcmReadLe16(qmi + offset + 1);
            if (tlvLength > remaining - 3)
                return;
            if (memRequest && qmi[offset] == 1) {
                NcmRecordMemRequest(qmi + offset + 3, tlvLength, evidence, memory, wire);
                return;
            }
            if (response && qmi[offset] == 2 && tlvLength == 4) {
                result = NcmReadLe16(qmi + offset + 3);
                error = NcmReadLe16(qmi + offset + 5);
            } else if (response && msg == NcmQmiTargetCap) {
                if (qmi[offset] == 0x10 && tlvLength >= 4)
                    evidence[NcmIpcrTargetChipId] = NcmReadLe32(qmi + offset + 3);
                if (qmi[offset] == 0x11 && tlvLength == 4)
                    evidence[NcmIpcrTargetBoardId] = NcmReadLe32(qmi + offset + 3);
                if (qmi[offset] == 0x12 && tlvLength == 4)
                    evidence[NcmIpcrTargetSocId] = NcmReadLe32(qmi + offset + 3);
                // QMI target-capability TLV 0x1c is a fixed array of four
                // {u64 start, u64 size} device-memory ranges. Capture the
                // actual bytes before planning CMEM cookie conversion.
                if (wire && qmi[offset] == 0x1c && tlvLength == 64) {
                    RtlCopyMemory(wire->targetDeviceMemoryTlv, qmi + offset + 3, 64);
                    wire->targetDeviceMemoryTlvBytes = 64;
                }
            }
            offset += 3 + tlvLength;
            remaining -= 3 + tlvLength;
        }
        if (response && !remaining && result != MAXULONG) {
            evidence[NcmIpcrQmiResult] = result;
            evidence[NcmIpcrQmiError] = error;
            evidence[NcmIpcrQmiReceived] = sent;
            // Every answered request is kept in the trace, so a rejected
            // request can be named even when the exchange was long.
            if (trace && sent <= NcmQmiTraceEntries) {
                ULONG slot = (sent - 1) * NcmQmiTraceEntryWords;
                trace[slot] = script->stepOf[sent - 1];
                trace[slot + 1] = msg;
                trace[slot + 2] = result;
                trace[slot + 3] = error;
                evidence[NcmIpcrQmiTraceCount] = sent;
                evidence[NcmIpcrQmiTraceBase] = slot;
            }
        }
        return;
    }
    RtlZeroMemory(control, sizeof(control));
    RtlCopyMemory(control, bytes + bodyOffset, min(bodyLength, sizeof(control)));
    if (type == 2 && control[0] == type) // QRTR HELLO
        evidence[NcmIpcrHelloReceived] = 1;
    if (type == 4 && control[0] == type && bodyLength >= sizeof(control) &&
        control[1] == 0x45) { // QRTR NEW_SERVER for QMI WLFW
        evidence[NcmIpcrWlfwFound] = 1;
        evidence[NcmIpcrWlfwInstance] = control[2];
        evidence[NcmIpcrWlfwNode] = control[3];
        evidence[NcmIpcrWlfwPort] = control[4];
    }
}

static VOID NcmMhiRingDoorbell(NcmMhiWindow *window, ULONG offset, ULONGLONG wp)
{
    KeMemoryBarrier();
    NcmWindowWrite(window, offset + 4, (ULONG)(wp >> 32));
    NcmWindowWrite(window, offset, (ULONG)wp);
}

static NTSTATUS NcmMhiSendQmi(NcmMhiWindow *window, NcmMhiContexts *contexts,
                              NcmMhiChanContext *txContext, ULONG chanDb,
                              NcmMhiTre *tx, ULONG *evidence, USHORT msg,
                              const UCHAR *tlvs, ULONG tlvBytes, ULONG *txNext,
                              UCHAR *qmiSlotBuffer, BOOLEAN *txOutstanding)
{
    ULONG index = evidence[NcmIpcrQmiSent];
    ULONG slot = *txNext;
    ULONG transaction = index + 1;
    ULONG payloadBytes = 7 + tlvBytes;
    ULONG qrtr[] = {
        1, 1, NcmQrtrProbeNode, NcmQrtrProbePort, 0, payloadBytes,
        evidence[NcmIpcrWlfwNode], evidence[NcmIpcrWlfwPort]
    };
    const UCHAR qmi[] = {0, (UCHAR)transaction, 0, (UCHAR)msg, (UCHAR)(msg >> 8),
                         (UCHAR)tlvBytes, (UCHAR)(tlvBytes >> 8)};
    ULONG packetOffset = NcmMhiIpcrTxLargeOffset +
                          (transaction % NcmMhiIpcrTxLargeBuffers) * NcmMhiIpcrTxLargeBytes;
    ULONG bufferIndex = transaction % NcmMhiIpcrTxLargeBuffers;
    UCHAR *packet = contexts->arena + packetOffset;
    ULONGLONG wp = contexts->device + NcmMhiIpcrTxRingOffset +
                   (slot + 1) * NcmMhiElementBytes;

    if (slot >= NcmMhiIpcrRingBytes / NcmMhiElementBytes - 1)
        return STATUS_INSUFFICIENT_RESOURCES;
    // A firmware QMI reply is not a completion of the MHI transfer. Do not
    // overwrite this DMA buffer until its transfer completion was observed.
    if (!NcmIpcrQmiBufferAvailable(qmiSlotBuffer, slot, bufferIndex))
        return STATUS_DEVICE_BUSY;
    RtlCopyMemory(packet, qrtr, sizeof(qrtr));
    RtlCopyMemory(packet + sizeof(qrtr), qmi, sizeof(qmi));
    if (tlvBytes)
        RtlCopyMemory(packet + sizeof(qrtr) + sizeof(qmi), tlvs, tlvBytes);
    tx[slot].pointer = contexts->device + packetOffset;
    tx[slot].dword0 = sizeof(qrtr) + ((payloadBytes + 3) & ~3u);
    tx[slot].dword1 = (2u << 16) | (1u << 9);
    evidence[NcmIpcrQmiSent] = transaction;
    *txNext = slot + 1;
    qmiSlotBuffer[slot] = (UCHAR)(bufferIndex + 1);
    txOutstanding[slot] = TRUE;
    // The endpoint may observe WP independently of the doorbell. Publish the
    // packet, TRE and host ownership before making the new WP visible.
    KeMemoryBarrier();
    txContext->wp = wp;
    NcmMhiRingDoorbell(window, chanDb + NcmMhiIpcrTx * sizeof(ULONGLONG), wp);
    return STATUS_SUCCESS;
}

// QRTR v1 RESUME_TX acknowledges a received packet with confirm_rx set.
// Keep each control packet in its own slot until the probe resets the device.
static NTSTATUS NcmMhiSendResume(NcmMhiWindow *window, NcmMhiContexts *contexts,
                                NcmMhiChanContext *txContext, ULONG chanDb,
                                NcmMhiTre *tx, ULONG *txNext,
                                const UCHAR *received, BOOLEAN *txOutstanding)
{
    ULONG slot = *txNext;
    ULONG srcNode = NcmReadLe32(received + 8);
    ULONG srcPort = NcmReadLe32(received + 12);
    ULONG dstNode = NcmReadLe32(received + 24);
    ULONG dstPort = NcmReadLe32(received + 28);
    ULONG packet[] = {1, 7, dstNode, dstPort, 0, 20, srcNode, srcPort,
                      7, dstNode, dstPort, 0, 0};
    ULONG offset = NcmMhiIpcrTxBufferOffset + slot * 64;
    ULONGLONG wp;
    C_ASSERT(NcmMhiIpcrTxBufferOffset +
             (NcmMhiIpcrRingBytes / NcmMhiElementBytes) * 64 <=
             NcmMhiIpcrRxBufferOffset);
    if (slot >= NcmMhiIpcrRingBytes / NcmMhiElementBytes - 1)
        return STATUS_INSUFFICIENT_RESOURCES;
    RtlCopyMemory(contexts->arena + offset, packet, sizeof(packet));
    tx[slot].pointer = contexts->device + offset;
    tx[slot].dword0 = sizeof(packet);
    tx[slot].dword1 = (2u << 16) | (1u << 9);
    wp = contexts->device + NcmMhiIpcrTxRingOffset +
         (slot + 1) * NcmMhiElementBytes;
    *txNext = slot + 1;
    txOutstanding[slot] = TRUE;
    KeMemoryBarrier();
    txContext->wp = wp;
    NcmMhiRingDoorbell(window, chanDb + NcmMhiIpcrTx * sizeof(ULONGLONG), wp);
    return STATUS_SUCCESS;
}

static VOID NcmMhiRecordRp(ULONG *evidence, ULONGLONG rp)
{
    evidence[0] = (ULONG)rp;
    evidence[1] = (ULONG)(rp >> 32);
}

// The WLAN start sequence has three requests. The stage tells how far the
// sequence got, so a failure can be named without reading the trace.
static VOID NcmRecordWlanStage(ULONG *evidence, ULONG step)
{
    switch (step) {
    case NcmQmiStepWlanIni:
        evidence[NcmIpcrWlanStage] = 1;
        break;
    case NcmQmiStepWlanCfg:
        evidence[NcmIpcrWlanStage] = 2;
        break;
    case NcmQmiStepWlanMode:
        evidence[NcmIpcrWlanStage] = 3;
        break;
    case NcmQmiStepDone:
        evidence[NcmIpcrWlanStage] = 4;
        break;
    default:
        break;
    }
}

// Keeps the result and the error code of every request of the WLAN start
// sequence, because the generic fields only hold the last answer.
static VOID NcmRecordWlanResult(ULONG *evidence, NcmQmiScript *script,
                                 ULONG answered)
{
    ULONG step;

    if (!answered || answered > NcmQmiTraceEntries)
        return;
    step = script->stepOf[answered - 1];
    switch (step) {
    case NcmQmiStepWlanIni:
        evidence[NcmIpcrWlanIniResult] = evidence[NcmIpcrQmiResult];
        evidence[NcmIpcrWlanIniError] = evidence[NcmIpcrQmiError];
        break;
    case NcmQmiStepWlanCfg:
        evidence[NcmIpcrWlanCfgResult] = evidence[NcmIpcrQmiResult];
        evidence[NcmIpcrWlanCfgError] = evidence[NcmIpcrQmiError];
        break;
    case NcmQmiStepWlanMode:
        evidence[NcmIpcrWlanModeResult] = evidence[NcmIpcrQmiResult];
        evidence[NcmIpcrWlanModeError] = evidence[NcmIpcrQmiError];
        break;
    default:
        break;
    }
}

// The handshake step of a request that was already sent. The step counter
// of the script has already moved on, so the step is read back from the
// trace.
static ULONG NcmQmiStepOfRequest(NcmQmiScript *script, ULONG answered)
{
    if (!answered || answered > NcmQmiTraceEntries)
        return NcmQmiStepDone;
    return script->stepOf[answered - 1];
}

// Owner-backed diagnostic state. It is not sufficient to resume service
// without the remaining channel state and serialized lifetime management.
typedef struct {
    ULONG consumed;
    ULONG reportedConsumed;
    NcmIpcrEventRing eventRing;
    ULONG txNext;
    ULONG rxNext;
    BOOLEAN rxOutstanding[NcmMhiIpcrRingBytes / NcmMhiElementBytes];
    BOOLEAN txOutstanding[NcmMhiIpcrRingBytes / NcmMhiElementBytes];
    UCHAR qmiSlotBuffer[NcmMhiIpcrRingBytes / NcmMhiElementBytes];
    BOOLEAN captured;
} NcmIpcrRuntime;

// A service pass must fail closed before using its rings when cancellation or
// a fatal MHI condition is visible. This check does not serialize teardown.
static NTSTATUS NcmMhiServiceCheck(NcmMhiWindow *window, volatile LONG *stopFlag,
                                   ULONG *mhiStatus)
{
    if (!window || !mhiStatus)
        return STATUS_INVALID_PARAMETER;
    *mhiStatus = MAXULONG;
    if (stopFlag && InterlockedCompareExchange(stopFlag, 0, 0))
        return STATUS_CANCELLED;
    *mhiStatus = NcmWindowRead(window, NcmMhiStatusRegister);
    if (*mhiStatus == MAXULONG)
        return STATUS_DEVICE_NOT_CONNECTED;
    if (*mhiStatus & NcmMhiStatusSysErrMask)
        return STATUS_IO_DEVICE_ERROR;
    return STATUS_SUCCESS;
}

// Caller has fully processed an RP-reported event and exclusively owns the
// ring. A successful return publishes exactly one slot; it does not stop DMA.
static NTSTATUS NcmMhiRecycleIpcrEvent(NcmMhiWindow *window,
                                       volatile NcmMhiEventContext *event,
                                       NcmIpcrEventRing *ring,
                                       ULONGLONG eventBase, ULONG eventDb,
                                       uint32_t produced)
{
    ULONGLONG wp;
    if (!window || !event || !ring ||
        NcmIpcrEventAdvance(ring, produced))
        return STATUS_DATA_ERROR;
    wp = eventBase + (ULONGLONG)ring->write * NcmMhiElementBytes;
    KeMemoryBarrier();
    event->wp = wp;
    NcmMhiRingDoorbell(window, eventDb + sizeof(ULONGLONG), wp);
    return STATUS_SUCCESS;
}

// Repost only a buffer whose RX completion has already been validated and
// consumed. The caller serializes the ring and retains DMA until reset.
static NTSTATUS NcmMhiRepostIpcrRx(NcmMhiWindow *window,
                                  NcmMhiContexts *contexts,
                                  NcmIpcrRuntime *runtime,
                                  NcmMhiChanContext *channel, NcmMhiTre *rx,
                                  ULONG chanDb, ULONG bufferIndex)
{
    ULONG slot, next;
    ULONGLONG wp;
    if (!window || !contexts || !runtime || !channel || !rx ||
        bufferIndex >= NcmMhiIpcrRxBuffers)
        return STATUS_INVALID_PARAMETER;
    slot = runtime->rxNext;
    if (slot >= RTL_NUMBER_OF(runtime->rxOutstanding) ||
        runtime->rxOutstanding[slot])
        return STATUS_DATA_ERROR;
    rx[slot].pointer = contexts->device + NcmMhiIpcrRxBufferOffset +
                       bufferIndex * NcmMhiIpcrRxBufferBytes;
    rx[slot].dword0 = NcmMhiIpcrRxBufferBytes;
    rx[slot].dword1 = (2u << 16) | (1u << 9);
    runtime->rxOutstanding[slot] = TRUE;
    KeMemoryBarrier();
    next = (slot + 1) % (NcmMhiIpcrRingBytes / NcmMhiElementBytes);
    runtime->rxNext = next;
    wp = contexts->device + NcmMhiIpcrRxRingOffset + next * NcmMhiElementBytes;
    channel->wp = wp;
    NcmMhiRingDoorbell(window, chanDb + NcmMhiIpcrRx * sizeof(ULONGLONG), wp);
    return STATUS_SUCCESS;
}

// Service one already validated IPCR RX completion. The packet view remains
// local to this call and must not escape past reposting the DMA buffer.
static NTSTATUS NcmMhiServiceIpcrRx(NcmMhiWindow *window,
                                    NcmMhiContexts *contexts,
                                    NcmIpcrRuntime *runtime,
                                    NcmMhiChanContext *channels,
                                    NcmMhiTre *rx, NcmMhiTre *tx,
                                    ULONG chanDb, ULONG index, ULONG length,
                                    ULONG *evidence, NcmWlfwMemory *memory,
                                    NcmQmiWireEvidence *wire,
                                    NcmQmiScript *script, ULONG *trace)
{
    ULONGLONG bufferBase = contexts->device + NcmMhiIpcrRxBufferOffset;
    ULONGLONG buffer;
    ULONG bufferIndex;
    const UCHAR *packet;
    NTSTATUS status;
    if (index >= RTL_NUMBER_OF(runtime->rxOutstanding) ||
        !runtime->rxOutstanding[index] || length > NcmMhiIpcrRxBufferBytes)
        return STATUS_DATA_ERROR;
    buffer = rx[index].pointer;
    if (buffer < bufferBase ||
        buffer - bufferBase >= NcmMhiIpcrRxBufferBytes * NcmMhiIpcrRxBuffers ||
        (buffer - bufferBase) % NcmMhiIpcrRxBufferBytes)
        return STATUS_DATA_ERROR;
    bufferIndex = (ULONG)((buffer - bufferBase) / NcmMhiIpcrRxBufferBytes);
    runtime->rxOutstanding[index] = FALSE;
    packet = contexts->arena + NcmMhiIpcrRxBufferOffset +
             bufferIndex * NcmMhiIpcrRxBufferBytes;
    if (wire) {
        ULONG slot = wire->frameCount % NcmQmiFrameSlots;
        ULONG copied = min(length, NcmQmiFrameBytes);
        RtlCopyMemory(wire->frame[slot], packet, copied);
        wire->frameLength[slot] = copied;
        ++wire->frameCount;
        if (length >= 32 && wire->qrtrHeaderCount < 32) {
            RtlCopyMemory(wire->qrtrHeaders[wire->qrtrHeaderCount], packet, 32);
            ++wire->qrtrHeaderCount;
        }
    }
    if (++evidence[NcmIpcrRxFrames] == 1) {
        evidence[NcmIpcrRxFirstBytes] = length;
        if (length >= sizeof(ULONG))
            RtlCopyMemory(&evidence[NcmIpcrRxFirstWord], packet, sizeof(ULONG));
    }
    NcmInspectQrtr(packet, length, evidence, memory, wire, script, trace);
    if (length >= 32 && NcmReadLe32(packet) == 1 &&
        NcmReadLe32(packet + 4) == 1 && NcmReadLe32(packet + 16) &&
        NcmReadLe32(packet + 24) == NcmQrtrProbeNode &&
        NcmReadLe32(packet + 28) == NcmQrtrProbePort) {
        status = NcmMhiSendResume(window, contexts, &channels[NcmMhiIpcrTx],
                                  chanDb, tx, &runtime->txNext, packet,
                                  runtime->txOutstanding);
        if (!NT_SUCCESS(status))
            return status;
    }
    return NcmMhiRepostIpcrRx(window, contexts, runtime,
                              &channels[NcmMhiIpcrRx], rx, chanDb, bufferIndex);
}

// Service exactly one event from a validated RP-bounded batch. The caller
// excludes concurrent service/teardown and checks cancellation before entry.
static NTSTATUS NcmMhiServiceIpcrEvent(NcmMhiWindow *window,
                                       NcmMhiContexts *contexts,
                                       NcmIpcrRuntime *runtime,
                                       ULONG chanDb, ULONG eventDb,
                                       uint32_t produced, ULONG *evidence,
                                       NcmWlfwMemory *memory,
                                       NcmQmiWireEvidence *wire,
                                       NcmQmiScript *script, ULONG *trace)
{
    NcmMhiChanContext *channels =
        (NcmMhiChanContext *)(contexts->arena + NcmMhiChannelContextOffset);
    volatile NcmMhiEventContext *events =
        (volatile NcmMhiEventContext *)(contexts->arena + NcmMhiEventContextOffset);
    volatile NcmMhiTre *entries =
        (volatile NcmMhiTre *)(contexts->arena + NcmMhiDataEventOffset);
    NcmMhiTre *rx = (NcmMhiTre *)(contexts->arena + NcmMhiIpcrRxRingOffset);
    NcmMhiTre *tx = (NcmMhiTre *)(contexts->arena + NcmMhiIpcrTxRingOffset);
    ULONGLONG txRing = contexts->device + NcmMhiIpcrTxRingOffset;
    ULONGLONG rxRing = contexts->device + NcmMhiIpcrRxRingOffset;
    ULONGLONG eventBase = contexts->device + NcmMhiDataEventOffset;
    ULONG cursor = runtime->eventRing.consumer;
    ULONG dword1, dword0, channel, length, code;
    ULONGLONG pointer;
    BOOLEAN txEvent, rxEvent;
    NTSTATUS status;
    if (cursor >= NcmMhiDataEventBytes / NcmMhiElementBytes ||
        produced >= NcmMhiDataEventBytes / NcmMhiElementBytes ||
        runtime->txNext >= RTL_NUMBER_OF(runtime->txOutstanding) ||
        cursor == produced)
        return STATUS_DATA_ERROR;
    dword1 = entries[cursor].dword1;
    dword0 = entries[cursor].dword0;
    pointer = entries[cursor].pointer;
    channel = dword1 >> 24;
    length = dword0 & 0xffffu;
    code = dword0 >> 24;
    txEvent = channel == NcmMhiIpcrTx && pointer >= txRing &&
        pointer - txRing < runtime->txNext * NcmMhiElementBytes &&
        (pointer - txRing) % NcmMhiElementBytes == 0 &&
        runtime->txOutstanding[(ULONG)((pointer - txRing) / NcmMhiElementBytes)];
    rxEvent = channel == NcmMhiIpcrRx && pointer >= rxRing &&
        pointer - rxRing < NcmMhiIpcrRingBytes &&
        (pointer - rxRing) % NcmMhiElementBytes == 0 &&
        runtime->rxOutstanding[(ULONG)((pointer - rxRing) / NcmMhiElementBytes)];
    ++evidence[NcmIpcrEventsSeen];
    evidence[NcmIpcrLastDword0] = dword0;
    evidence[NcmIpcrLastDword1] = dword1;
    if (((dword1 >> 16) & 0xffu) == 0x22) {
        if ((channel == NcmMhiIpcrTx &&
             !NcmIpcrCompletionValid(1, txEvent, code, length, 0)) ||
            (channel == NcmMhiIpcrRx &&
             !NcmIpcrCompletionValid(0, rxEvent, code, length,
                                     NcmMhiIpcrRxBufferBytes)))
            return STATUS_DATA_ERROR;
        if (txEvent) {
            ULONG txSlot = (ULONG)((pointer - txRing) / NcmMhiElementBytes);
            if (NcmIpcrTxObserve(runtime->txOutstanding, runtime->qmiSlotBuffer,
                                 RTL_NUMBER_OF(runtime->txOutstanding), txSlot))
                return STATUS_DATA_ERROR;
            ++evidence[NcmIpcrTxEvents];
        } else if (rxEvent) {
            ULONG index = (ULONG)((pointer - rxRing) / NcmMhiElementBytes);
            status = NcmMhiServiceIpcrRx(window, contexts, runtime, channels,
                                         rx, tx, chanDb, index, length,
                                         evidence, memory, wire, script, trace);
            if (status != STATUS_SUCCESS)
                return status;
        }
    }
    return NcmMhiRecycleIpcrEvent(window, &events[1], &runtime->eventRing,
                                  eventBase, eventDb, produced);
}

// Drain the RP-bounded batch for a single serialized IPCR service pass.
// This routine does not create a worker, provide WDI readiness, or shut down.
static NTSTATUS NcmMhiServiceIpcrBatch(NcmMhiWindow *window,
                                       NcmMhiContexts *contexts,
                                       NcmIpcrRuntime *runtime,
                                       volatile LONG *stopFlag,
                                       ULONG chanDb, ULONG eventDb,
                                       ULONG *evidence, NcmWlfwMemory *memory,
                                       NcmQmiWireEvidence *wire,
                                       NcmQmiScript *script, ULONG *trace)
{
    NcmMhiChanContext *channels =
        (NcmMhiChanContext *)(contexts->arena + NcmMhiChannelContextOffset);
    volatile NcmMhiChanContext *txContext = &channels[NcmMhiIpcrTx];
    volatile NcmMhiChanContext *rxContext = &channels[NcmMhiIpcrRx];
    volatile NcmMhiEventContext *dataEvent =
        &((NcmMhiEventContext *)(contexts->arena + NcmMhiEventContextOffset))[1];
    ULONGLONG eventBase = contexts->device + NcmMhiDataEventOffset;
    ULONGLONG txRing = contexts->device + NcmMhiIpcrTxRingOffset;
    ULONGLONG rxRing = contexts->device + NcmMhiIpcrRxRingOffset;
    ULONGLONG rp, txRp, rxRp;
    ULONG mhiStatus;
    uint32_t produced;
    NTSTATUS status = NcmMhiServiceCheck(window, stopFlag, &mhiStatus);
    evidence[NcmIpcrMhiStatus] = mhiStatus;
    if (status != STATUS_SUCCESS)
        return status;
    rp = dataEvent->rp;
    txRp = txContext->rp;
    rxRp = rxContext->rp;
    evidence[NcmIpcrTxRingProgress] = txRp >= txRing && txRp - txRing < NcmMhiIpcrRingBytes
        ? (ULONG)(txRp - txRing) : MAXULONG;
    evidence[NcmIpcrRxRingProgress] = rxRp >= rxRing && rxRp - rxRing < NcmMhiIpcrRingBytes
        ? (ULONG)(rxRp - rxRing) : MAXULONG;
    NcmMhiRecordRp(&evidence[NcmIpcrTxFinalRpLow], txRp);
    NcmMhiRecordRp(&evidence[NcmIpcrRxFinalRpLow], rxRp);
    evidence[NcmIpcrTxState] = txContext->chcfg & 0xff;
    evidence[NcmIpcrRxState] = rxContext->chcfg & 0xff;
    NcmMhiRecordRp(&evidence[NcmIpcrDataEventRpLow], rp);
    if (NcmIpcrEventIndex(eventBase, NcmMhiDataEventBytes / NcmMhiElementBytes,
                          NcmMhiElementBytes, rp, &produced))
        return STATUS_DATA_ERROR;
    KeMemoryBarrier();
    while (runtime->eventRing.consumer != produced) {
        if (stopFlag && InterlockedCompareExchange(stopFlag, 0, 0))
            return STATUS_CANCELLED;
        status = NcmMhiServiceIpcrEvent(window, contexts, runtime, chanDb,
                                         eventDb, produced, evidence,
                                         memory, wire, script, trace);
        if (status != STATUS_SUCCESS)
            return status;
    }
    runtime->consumed = runtime->reportedConsumed = runtime->eventRing.consumer;
    return STATUS_SUCCESS;
}

static NTSTATUS NcmMhiProbeIpcr(NcmMhiWindow *window, NcmMhiContexts *contexts,
                                volatile LONG *stopFlag, ULONG *evidence,
                                ULONG *controlCursor, NcmWlfwMemory *memory,
                                NcmQmiWireEvidence *wire, NcmQmiScript *script,
                                PDRIVER_OBJECT driver, ULONG *trace,
                                NcmIpcrRuntime *runtime, ULONG readyHoldMs)
{
    // Broadcast a QRTR v1 HELLO to the router's control port. The body
    // contains only the HELLO command and zeroed control parameters.
    static const ULONG hello[] = {
        1, 2, NcmQrtrProbeNode, 0xfffffffeu, 0, 20, MAXULONG, 0xfffffffeu,
        2, 0, 0, 0, 0
    };
    NcmMhiChanContext *channels =
        (NcmMhiChanContext *)(contexts->arena + NcmMhiChannelContextOffset);
    NcmMhiEventContext *events =
        (NcmMhiEventContext *)(contexts->arena + NcmMhiEventContextOffset);
    volatile NcmMhiEventContext *dataEvent = &events[1];
    volatile NcmMhiChanContext *txContext = &channels[NcmMhiIpcrTx];
    volatile NcmMhiChanContext *rxContext = &channels[NcmMhiIpcrRx];
    NcmMhiTre *rx = (NcmMhiTre *)(contexts->arena + NcmMhiIpcrRxRingOffset);
    NcmMhiTre *tx = (NcmMhiTre *)(contexts->arena + NcmMhiIpcrTxRingOffset);
    ULONG cmd[NcmCommandWords] = {0};
    ULONG index;
    ULONG chanDb = NcmWindowRead(window, NcmMhiChanDbOffsetRegister);
    const ULONGLONG txRing = contexts->device + NcmMhiIpcrTxRingOffset;
    const ULONGLONG rxRing = contexts->device + NcmMhiIpcrRxRingOffset;
    const ULONGLONG bufferBase = contexts->device + NcmMhiIpcrRxBufferOffset;
    ULONGLONG start, wp;
    ULONG answered = 0;
    ULONG eventDb;
    NcmIpcrEventRing *eventRing = &runtime->eventRing;
    ULONG *txNext = &runtime->txNext;
    BOOLEAN *rxOutstanding = runtime->rxOutstanding;
    BOOLEAN *txOutstanding = runtime->txOutstanding;
    UCHAR *qmiSlotBuffer = runtime->qmiSlotBuffer;
    BOOLEAN fwReadySeen = FALSE;
    BOOLEAN holding = FALSE;
    ULONGLONG holdStart = 0;
    NTSTATUS status;

    RtlZeroMemory(runtime, sizeof(*runtime));
    *txNext = 1; // TRE zero is reserved for HELLO.
    runtime->rxNext = NcmMhiIpcrRxBuffers;
    if (NcmIpcrEventInit(eventRing,
                         NcmMhiDataEventBytes / NcmMhiElementBytes))
        return STATUS_INVALID_PARAMETER;
    eventDb = NcmWindowRead(window, NcmMhiEventDbOffsetRegister);
    if (eventDb != 0x700 ||
        (ULONGLONG)eventDb + 2 * sizeof(ULONGLONG) > window->mapped)
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    // The recycler starts at slot zero with WP at the final slot. Refuse to
    // recycle if the DMA context does not match that exact initial layout.
    if (dataEvent->rbase != contexts->device + NcmMhiDataEventOffset ||
        dataEvent->rlen != NcmMhiDataEventBytes ||
        dataEvent->wp != contexts->device + NcmMhiDataEventOffset +
                         NcmMhiDataEventBytes - NcmMhiElementBytes)
        return STATUS_DATA_ERROR;
    if (chanDb != 0x300)
        return STATUS_DEVICE_CONFIGURATION_ERROR;

    // The board data, the regulatory database and the M3 firmware are read
    // from the driver directory. A missing file is recorded but does not
    // stop the handshake: the step that needs it fails on its own.
    evidence[NcmIpcrFileStatus] = (ULONG)NcmQmiLoadFiles(script, driver);

    evidence[NcmIpcrCommonPhysicalLow] = (ULONG)contexts->physical.QuadPart;
    evidence[NcmIpcrCommonPhysicalHigh] =
        (ULONG)((ULONGLONG)contexts->physical.QuadPart >> 32);
    // The common buffer is handed out with a device address; the arena starts
    // at the 64 KiB aligned offset inside it. The device address has to match
    // the physical address of that same offset, otherwise the firmware would
    // reach a different range than the host believes it owns.
    evidence[NcmIpcrCommonAddressMatch] =
        ((ULONGLONG)contexts->physical.QuadPart +
         (contexts->device - (ULONGLONG)contexts->logical.QuadPart) ==
         contexts->device) ? 1 : 0;

    for (index = 0; index != 2; ++index) {
        NcmMhiChanContext *channel = &channels[NcmMhiIpcrTx + index];
        channel->chtype = index + 1;
        channel->erindex = 1;
        channel->rbase = txRing + index * NcmMhiIpcrRingBytes;
        channel->rlen = NcmMhiIpcrRingBytes;
        channel->rp = channel->rbase;
        channel->wp = channel->rbase;
        channel->chcfg = (2u << 8) | 1u;
    }
    KeMemoryBarrier();
    NcmMhiRecordRp(&evidence[NcmIpcrTxBeforeRpLow], txContext->rp);
    NcmMhiRecordRp(&evidence[NcmIpcrRxBeforeRpLow], rxContext->rp);
    if (txContext->rp != txRing || rxContext->rp != rxRing ||
        txContext->wp != txRing || rxContext->wp != rxRing)
        return STATUS_DATA_ERROR;

    for (index = 0; index != 2; ++index) {
        ULONG channelId = NcmMhiIpcrTx + index;
        ULONG evidenceSlot = NcmIpcrTxStartStatus + index * 2;

        RtlZeroMemory(cmd, sizeof(cmd));
        status = NcmMhiProbeCommand(window, contexts, stopFlag, cmd,
                                    (channelId << 24) | (0x12u << 16),
                                    index + 1, controlCursor);
        evidence[evidenceSlot] = (ULONG)status;
        evidence[evidenceSlot + 1] = cmd[NcmCommandEventDword0] >> 24;
        if (!NT_SUCCESS(status))
            return status;
    }
    NcmMhiRecordRp(&evidence[NcmIpcrTxStartRpLow], txContext->rp);
    NcmMhiRecordRp(&evidence[NcmIpcrRxStartRpLow], rxContext->rp);
    evidence[NcmIpcrMhiStatus] = NcmWindowRead(window, NcmMhiStatusRegister);
    evidence[NcmIpcrTxState] = txContext->chcfg & 0xff;
    evidence[NcmIpcrRxState] = rxContext->chcfg & 0xff;
    if (stopFlag && *stopFlag)
        return STATUS_CANCELLED;
    // The running-state writeback at firmware VA 0x014BA9D0 skips
    // destination words without advancing the DMA source. In that case
    // the RP shadow contains chtype/erindex. Keep it device-owned.
    if ((txContext->rp != txRing && txContext->rp != 0x100000001ULL) ||
        (rxContext->rp != rxRing && rxContext->rp != 0x100000002ULL) ||
        evidence[NcmIpcrTxState] != 2 || evidence[NcmIpcrRxState] != 2 ||
        txContext->rbase != txRing || rxContext->rbase != rxRing ||
        txContext->rlen != NcmMhiIpcrRingBytes || rxContext->rlen != NcmMhiIpcrRingBytes ||
        txContext->wp != txRing || rxContext->wp != rxRing)
        return STATUS_DATA_ERROR;

    for (index = 0; index < NcmMhiIpcrRxBuffers; ++index) {
        rx[index].pointer = bufferBase + index * NcmMhiIpcrRxBufferBytes;
        rx[index].dword0 = NcmMhiIpcrRxBufferBytes;
        rx[index].dword1 = (2u << 16) | (1u << 9); // Transfer, IEOT.
        rxOutstanding[index] = TRUE;
    }
    // Initially publish the receive buffers; each completion returns a credit.
    wp = rxRing + NcmMhiIpcrRxBuffers * NcmMhiElementBytes;
    channels[NcmMhiIpcrRx].wp = wp;
    NcmMhiRingDoorbell(window, chanDb + NcmMhiIpcrRx * sizeof(ULONGLONG), wp);

    RtlCopyMemory(contexts->arena + NcmMhiIpcrTxBufferOffset, hello, sizeof(hello));
    tx->pointer = contexts->device + NcmMhiIpcrTxBufferOffset;
    tx->dword0 = sizeof(hello);
    tx->dword1 = (2u << 16) | (1u << 9);
    txOutstanding[0] = TRUE;
    wp = txRing + NcmMhiElementBytes;
    channels[NcmMhiIpcrTx].wp = wp;
    NcmMhiRingDoorbell(window, chanDb + NcmMhiIpcrTx * sizeof(ULONGLONG), wp);

    start = KeQueryInterruptTime();
    for (;;) {
        status = NcmMhiServiceIpcrBatch(window, contexts, runtime, stopFlag,
                                         chanDb, eventDb, evidence, memory,
                                         wire, script, trace);
        if (status != STATUS_SUCCESS)
            return status;
        // The firmware ready indication ends the boot and starts the WLAN
        // sequence. It arrives without an answer to a request, so the wait
        // for it gets its own timeout window.
        if (!fwReadySeen && evidence[NcmIpcrFwReady]) {
            fwReadySeen = TRUE;
            start = KeQueryInterruptTime();
        }
        // The result of every answered request is kept for the step it
        // belongs to, so the WLAN stage has its own result and error code.
        if (evidence[NcmIpcrQmiReceived] != answered) {
            answered = evidence[NcmIpcrQmiReceived];
            NcmRecordWlanResult(evidence, script, answered);
        }
        // A request that was answered with a failure is the end of the
        // exchange. The trace names the request that was rejected.
        if (evidence[NcmIpcrQmiReceived] && evidence[NcmIpcrQmiResult]) {
            evidence[NcmIpcrQmiStep] = NcmQmiStepOfRequest(script, answered);
            NcmRecordWlanStage(evidence, evidence[NcmIpcrQmiStep]);
            return STATUS_IO_DEVICE_ERROR;
        }
        if (holding && (script->step != NcmQmiStepDone ||
                        evidence[NcmIpcrQmiReceived] != evidence[NcmIpcrQmiSent]))
            return STATUS_DATA_ERROR;
        if (script->step == NcmQmiStepDone &&
            evidence[NcmIpcrQmiReceived] == evidence[NcmIpcrQmiSent]) {
            if (!holding) {
                holding = TRUE;
                holdStart = KeQueryInterruptTime();
            }
            if (KeQueryInterruptTime() - holdStart <
                (ULONGLONG)readyHoldMs * 10000) {
                NcmDelayMs(1);
                continue;
            }
            if (!NcmIpcrTxSnapshotValid(txOutstanding, qmiSlotBuffer,
                    RTL_NUMBER_OF(runtime->txOutstanding), *txNext,
                    NcmMhiIpcrTxLargeBuffers))
                return STATUS_DATA_ERROR;
            // The firmware accepted the mode request and the WLAN stack is
            // running. The host side of the copy engines is not built yet,
            // so this is the end of what the probe can prove.
            NcmRecordWlanStage(evidence, script->step);
            runtime->captured = TRUE;
            return STATUS_SUCCESS;
        }
        if (evidence[NcmIpcrWlfwFound] &&
            evidence[NcmIpcrQmiReceived] == evidence[NcmIpcrQmiSent] &&
            script->step != NcmQmiStepDone &&
            NcmIpcrQmiBufferAvailable(qmiSlotBuffer, *txNext,
                (evidence[NcmIpcrQmiSent] + 1) % NcmMhiIpcrTxLargeBuffers)) {
            // Do not advance the QMI script while its next DMA buffer is
            // device-owned. Continue servicing events until it is returned
            // or the existing exchange deadline expires.
            NTSTATUS next = NcmQmiPrepareNext(script, memory, evidence);
            if (next == STATUS_PENDING) {
                // The endpoint has not sent the indication this step waits
                // for yet.
            } else if (!NT_SUCCESS(next)) {
                evidence[NcmIpcrQmiStep] = script->step;
                NcmRecordWlanStage(evidence, script->step);
                return next;
            } else {
                if (script->msgId == NcmQmiRespondMem) {
                    if (wire) {
                        wire->replyBytes = memory->replyBytes;
                        if (wire->replyBytes <= sizeof(wire->reply)) {
                            RtlCopyMemory(wire->reply, memory->reply, memory->replyBytes);
                            wire->replyChecksum = NcmChecksumBytes(memory->reply,
                                                                   memory->replyBytes);
                        }
                    }
                } else if (script->msgId == NcmQmiBdfDownload) {
                    ++evidence[NcmIpcrBdfChunks];
                    evidence[NcmIpcrBdfType] = script->bdfType;
                    evidence[NcmIpcrBdfFileId] = script->fileId;
                    evidence[NcmIpcrBdfBytes] = script->bdfFileBytes;
                    evidence[NcmIpcrBdfTlvBytes] = script->tlvBytes;
                    if (wire) {
                        ULONG copied = min(script->tlvBytes, sizeof(wire->bdf));
                        RtlCopyMemory(wire->bdf, script->tlv, copied);
                        wire->bdfBytes = script->tlvBytes;
                        wire->bdfChecksum = NcmChecksumBytes(script->tlv,
                                                              script->tlvBytes);
                    }
                } else if (script->msgId == NcmQmiM3Info) {
                    evidence[NcmIpcrM3Status] = (ULONG)STATUS_SUCCESS;
                    evidence[NcmIpcrM3AddressLow] = script->m3Address;
                    // The buffer is allocated below 4 GiB, so the address
                    // has no upper half.
                    evidence[NcmIpcrM3AddressHigh] = 0;
                    evidence[NcmIpcrM3Size] =
                        script->file[NcmWlfwM3File].length;
                } else if (script->msgId == NcmQmiWlanCfg) {
                    evidence[NcmIpcrWlanCfgBytes] = script->tlvBytes;
                    evidence[NcmIpcrWlanStage] = 2;
                    if (wire) {
                        ULONG copied = min(script->tlvBytes, sizeof(wire->wlanCfg));
                        RtlCopyMemory(wire->wlanCfg, script->tlv, copied);
                        wire->wlanCfgBytes = script->tlvBytes;
                        wire->wlanCfgChecksum = NcmChecksumBytes(script->tlv,
                                                                 script->tlvBytes);
                    }
                } else if (script->msgId == NcmQmiWlanIni) {
                    evidence[NcmIpcrWlanStage] = 1;
                } else if (script->msgId == NcmQmiWlanMode) {
                    evidence[NcmIpcrWlanStage] = 3;
                    evidence[NcmIpcrWlanModeValue] = 0;
                }
                evidence[NcmIpcrQmiStep] = script->step;
                status = NcmMhiSendQmi(window, contexts, &channels[NcmMhiIpcrTx],
                                       chanDb, tx, evidence, script->msgId,
                                       script->tlv, script->tlvBytes, txNext,
                                       qmiSlotBuffer, txOutstanding);
                if (!NT_SUCCESS(status))
                    return status;
                evidence[NcmIpcrQmiMax] = evidence[NcmIpcrQmiSent];
                start = KeQueryInterruptTime();
            }
        }
        if (!holding && KeQueryInterruptTime() - start >= 6000ULL * 10000)
            return STATUS_IO_TIMEOUT;
        NcmDelayMs(1);
    }
}

// Follow Linux mhi_fw_load_handler for the ordering after SBL: publish the
// rings and request M0 before letting SBL download the AMSS image via BHIe.
static NTSTATUS NcmBootFirmware(NDIS_HANDLE adapter, NcmBootDma *dma,
                                  const PCI_COMMON_CONFIG *pci, const NcmBhiIo *io,
                                  NcmMhiWindow *window, volatile LONG *stopFlag,
                                  PDEVICE_OBJECT pdo, NcmMhiContexts *contexts,
                                  ULONG *mhiEvidence, ULONG *slot, NcmRddmEvidence *rddm)
{
    NTSTATUS status;

    NcmPowerOnSequence(adapter, window, slot, 0);
    NcmDelayMs(NcmProbeWaitMs);

    status = NcmAttemptSbl(pci, dma, io, window, slot);
    if (!NT_SUCCESS(status))
        return status;
    slot[NcmAttemptFlags] |= NcmAttemptFlagSbl;
    if (NcmWindowRead(window, window->bhiOffset + NcmBhiExecEnv) == 1)
        slot[NcmAttemptFlags] |= NcmAttemptFlagExecEnvSbl;

    // Give the SBL time to settle before the BHIe programming.
    NcmDelayMs(NcmSettleMs);

    status = NcmMhiReadyTransition(window, pdo, mhiEvidence, contexts, stopFlag, rddm);
    if (!NT_SUCCESS(status)) {
        slot[NcmAttemptStatus] = (ULONG)status;
        return status;
    }

    status = NcmAttemptBhie(window, stopFlag, slot,
                            NcmBootDmaVectorAddress(dma),
                            NcmBootDmaVectorBytes(dma));
    if (NT_SUCCESS(status))
        slot[NcmAttemptFlags] |= NcmAttemptFlagBhie;
    slot[NcmAttemptStatus] = (ULONG)status;

    // Wait for the firmware environment only after a matched completion.
    if (NT_SUCCESS(status))
        (void)NcmWaitExecEnv(window, 2, NcmExecEnvTimeoutMs, NULL);
    slot[NcmAttemptExecEnvEnd] = NcmWindowRead(window, window->bhiOffset + NcmBhiExecEnv);
    slot[NcmAttemptMhiStatusEnd] = NcmWindowRead(window, NcmMhiStatusRegister);
    slot[NcmAttemptCtrlEnd] = NcmWindowRead(window, NcmMhiCtrlRegister);
    if (slot[NcmAttemptExecEnvEnd] == 2)
        slot[NcmAttemptFlags] |= NcmAttemptFlagExecEnvFw;
    else if (NT_SUCCESS(status))
        status = STATUS_DEVICE_NOT_READY;
    slot[NcmAttemptStatus] = (ULONG)status;
    return status;
}

#include "servicegate.h"

struct NcmBootResources {
    NDIS_HANDLE adapter;
    volatile LONG *removed;
    NcmMhiWindow window;
    NcmBhiDevice bhiDevice;
    NcmBhiIo bhiIo;
    BOOLEAN bhiDeviceOpen;
    NcmMhiContexts contexts;
    NcmWlfwMemory wlfwMemory;
    NcmCeRxState ce1;
    NcmCeRxState ce2;
    NcmIpcrRuntime ipcr;
    NcmBootDma *bootDma;
    NcmQmiScript *qmiScript;
    NcmDmaOwnership dmaOwnership;
    NcmStartupState startup;
    NcmServiceGate serviceGate;
    volatile LONG ipcrWorkerActive;
    BOOLEAN wmiProbeAttempted;
    BOOLEAN ce1ServiceReady;
    BOOLEAN ce2ServiceReady;
    BOOLEAN quickWmiStartup;
    BOOLEAN httMacFilterTransferred;
    ULONG httStatsTail;
    uint64_t httStatsSequence;
    uint64_t httStatsCookie;
    NcmHttTxStats httTxStats;
    BOOLEAN httStatsInvalid;
    ULONG wmiRuntimeTail;
    NcmScanChannel scanChannels[NcmScanMaxChannels];
    ULONG stationRulesBytes;
    UCHAR stationRules[sizeof(((NcmQmiWireEvidence *)0)->postInitEvents[2])];
    ULONG scanChannelCount;
    ULONG stationTxProducer;
    ULONG stationTxConsumer;
    ULONGLONG stationTxSequence;
    NcmMgmtTxState managementTx;
    NcmHttStationPeer stationPeer;
    NcmRxRecord rxRecords[NcmRxBufferCount];
    NcmRxRefill rxRefill;
    ULONG rxConsumer[NcmReoDestinationRings];
    UCHAR stationRxFrame[NcmRxBufferBytes + 18]; // 802.3 to three-address 802.11 + SNAP
};

static const UCHAR *NcmStationRules(const NcmBootResources *resources,
                                    const NcmQmiWireEvidence *wire, ULONG *bytes)
{
    if (resources->stationRulesBytes) {
        *bytes = resources->stationRulesBytes;
        return resources->stationRules;
    }
    *bytes = wire->postInitEventLengths[2];
    return wire->postInitEvents[2];
}

static ULONG NcmCe2HoldMs(const NcmBootResources *resources)
{
    return resources->quickWmiStartup ? 1000 : 30000;
}

VOID NcmBootResourcesWlfwFailure(const NcmBootResources *resources,
                                ULONG *region, ULONG *reason)
{
    *region = resources->wlfwMemory.failedRegion;
    *reason = resources->wlfwMemory.allocationFailure;
}

// Allocate the ownership container and map BAR0 without publishing DMA.
NTSTATUS NcmBootResourcesCreate(NDIS_HANDLE adapter, volatile LONG *removed,
                                NcmBootResources **result)
{
    NcmBootResources *resources;
    NTSTATUS status;
    if (!result)
        return STATUS_INVALID_PARAMETER;
    *result = NULL;
    if (!adapter || !removed)
        return STATUS_INVALID_PARAMETER;
    resources = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*resources), 'oBpN');
    if (!resources)
        return STATUS_INSUFFICIENT_RESOURCES;
    RtlZeroMemory(resources, sizeof(*resources));
    resources->adapter = adapter;
    resources->removed = removed;
    if (InterlockedCompareExchange(removed, 0, 0)) {
        ExFreePoolWithTag(resources, 'oBpN');
        return STATUS_DEVICE_REMOVED;
    }
    status = NcmMhiWindowOpen(adapter, &resources->window);
    if (!NT_SUCCESS(status)) {
        NcmMhiWindowClose(&resources->window);
        ExFreePoolWithTag(resources, 'oBpN');
        return status;
    }
    *result = resources;
    return STATUS_SUCCESS;
}

typedef struct {
    ULONG control;
    ULONG status;
    ULONG execEnv;
} NcmResetSnapshot;

// Called only after the service worker has stopped issuing new work. This
// routine never frees DMA; failed or unconfirmed reset preserves ownership.
static NTSTATUS NcmBootResourcesStop(NcmBootResources *resources,
                                    NcmResetSnapshot *snapshot)
{
    ULONG before = MAXULONG, after = MAXULONG;
    ULONG waitResult;
    NTSTATUS status;
    NcmMhiWindow *window;
    if (!resources || !snapshot)
        return STATUS_INVALID_PARAMETER;
    snapshot->control = snapshot->status = snapshot->execEnv = MAXULONG;
    // The endpoint and DMA must not be reset or released until its worker is
    // joined, including when a diagnostic wait fails unexpectedly.
    if (NcmWorkerIsActive(&resources->ipcrWorkerActive))
        return STATUS_DEVICE_BUSY;
    if (InterlockedCompareExchange(resources->removed, 0, 0))
        return STATUS_DEVICE_REMOVED;
    window = &resources->window;
    status = NcmPulseSocReset(resources->adapter, &before, &after);
    // A pending/informational status is not proof of a completed reset.
    if (NT_SUCCESS(status) && status != STATUS_SUCCESS)
        status = STATUS_DEVICE_NOT_READY;
    if (!NT_SUCCESS(status))
        return status;
    if (InterlockedCompareExchange(resources->removed, 0, 0))
        return STATUS_DEVICE_REMOVED;
    waitResult = NcmWaitExecEnv(window, 0, NcmProbeWaitMs, resources->removed);
    if (InterlockedCompareExchange(resources->removed, 0, 0))
        return STATUS_DEVICE_REMOVED;
    if (waitResult == MAXULONG)
        return STATUS_DEVICE_NOT_READY;
    if (!waitResult)
        return STATUS_IO_TIMEOUT;
    if (InterlockedCompareExchange(resources->removed, 0, 0))
        return STATUS_DEVICE_REMOVED;
    snapshot->control = NcmWindowRead(window, NcmMhiCtrlRegister);
    snapshot->status = NcmWindowRead(window, NcmMhiStatusRegister);
    snapshot->execEnv = NcmWindowRead(window, window->bhiOffset + NcmBhiExecEnv);
    if (NT_SUCCESS(status) &&
        !NcmResetRegistersQuiescent(snapshot->execEnv, snapshot->status,
                                    snapshot->control))
        status = STATUS_DEVICE_NOT_READY;
    if (NT_SUCCESS(status) &&
        InterlockedCompareExchange(resources->removed, 0, 0))
        status = STATUS_DEVICE_REMOVED;
    if (NT_SUCCESS(status)) {
        (void)NcmDmaConfirmReset(&resources->dmaOwnership, 1);
        (void)NcmStartupMarkStopped(&resources->startup, 1);
        resources->ipcr.captured = FALSE;
    }
    return status;
}

// Finish teardown only after the worker has stopped using the resources.
// This function does not perform a reset. If DMA ownership is unresolved,
// it closes CPU-only views but retains all possibly device-owned allocations.
static VOID NcmBootResourcesFinish(NcmBootResources *resources, BOOLEAN retain)
{
    ULONG i;
    NcmQmiScript *script;
    if (!resources)
        return;
    if (NcmDmaMustRetain(&resources->dmaOwnership))
        retain = TRUE;
    script = resources->qmiScript;
    if (!retain) {
        if (resources->contexts.arena)
            RtlSecureZeroMemory(resources->contexts.arena + NcmWmiRuntimeBufferOffset,
                                NcmWmiRuntimeBufferBytes);
        NcmWlfwFreeMemory(&resources->wlfwMemory);
        if (script && script->m3Block) {
            MmFreeContiguousMemorySpecifyCache(script->m3Block,
                                               script->m3Allocated, MmNonCached);
            script->m3Block = NULL;
        }
        NcmMhiContextsFree(&resources->contexts);
    }
    if (script) {
        for (i = 0; i < NcmWlfwFileCount; ++i)
            NcmReleaseWlfwFile(&script->file[i]);
        if (!retain) {
            ExFreePoolWithTag(script, 'sBpN');
            resources->qmiScript = NULL;
        }
    }
    if (resources->bhiDeviceOpen) {
        NcmBhiDeviceClose(&resources->bhiDevice);
        resources->bhiDeviceOpen = FALSE;
    }
    NcmMhiWindowClose(&resources->window);
    if (!retain) {
        if (resources->bootDma)
            NcmFreeBootDma(resources->bootDma);
        ExFreePoolWithTag(resources, 'oBpN');
    }
}

NTSTATUS NcmBootResourcesReleaseHostOwned(NcmBootResources **owner)
{
    if (!owner || !*owner)
        return STATUS_INVALID_PARAMETER;
    // This API requires external lifetime serialization. A started worker
    // must be joined even if the device has not acquired DMA.
    if (NcmWorkerIsActive(&(*owner)->ipcrWorkerActive))
        return STATUS_DEVICE_BUSY;
    if (NcmDmaMustRetain(&(*owner)->dmaOwnership))
        return STATUS_DEVICE_BUSY;
    NcmBootResourcesFinish(*owner, FALSE);
    *owner = NULL;
    return STATUS_SUCCESS;
}

static int32_t NcmBootShutdownStop(void *owner)
{
    NcmResetSnapshot snapshot = {MAXULONG, MAXULONG, MAXULONG};
    NcmBootResources *resources = owner;
    NTSTATUS status;
    status = NcmBootResourcesStop(resources, &snapshot);
    if (!NT_SUCCESS(status))
        return (int32_t)status;
    if (NcmDmaMustRetain(&resources->dmaOwnership))
        return (int32_t)STATUS_DEVICE_NOT_READY;
    return (int32_t)status;
}

static void NcmBootShutdownRelease(void *owner)
{
    NcmBootResourcesFinish((NcmBootResources *)owner, FALSE);
}

NTSTATUS NcmBootResourcesShutdown(NcmBootResources **owner, int workerStopped)
{
    void *resource;
    NcmBootResources *resources;
    int32_t status;
    if (!owner || !*owner)
        return STATUS_INVALID_PARAMETER;
    // Caller must first join the service worker and exclude all other users,
    // including callers attempting to acquire this gate. The gate is an
    // additional check, not lifetime protection for the owner pointer.
    resources = *owner;
    if (NcmWorkerIsActive(&resources->ipcrWorkerActive))
        return STATUS_DEVICE_BUSY;
    if (!NcmServiceGateShutdown(&resources->serviceGate))
        return STATUS_DEVICE_BUSY;
    resource = resources;
    status = NcmShutdownRun(&resource, workerStopped, NcmBootShutdownStop,
                            NcmBootShutdownRelease);
    if (status >= 0)
        *owner = NULL;
    else
        // Reset may have partly executed: never resume service after failure.
        // A caller that still owns the object may retry shutdown.
        NcmServiceGateShutdownFailed(&resources->serviceGate);
    return (NTSTATUS)status;
}

// Start MHI using an already prepared owner. This does not hand it to WDI,
// run the continuous service loop, or release DMA on failure.
static NTSTATUS NcmBootResourcesStart(NcmBootResources *resources,
                                     PDEVICE_OBJECT pdo, PCI_COMMON_CONFIG *pci,
                                     volatile LONG *stopFlag, NcmProbeDump *dump,
                                     NcmRddmEvidence *rddm, ULONG *controlCursor)
{
    ULONG bootFlags;
    NTSTATUS status;
    if (!resources || !resources->bootDma || !resources->bhiDeviceOpen ||
        !pdo || !pci || !dump || !rddm || !controlCursor)
        return STATUS_INVALID_PARAMETER;
    if (NcmStartupBeginMhi(&resources->startup))
        return STATUS_INVALID_DEVICE_STATE;
    NcmDmaMarkPublished(&resources->dmaOwnership);
    status = NcmBootFirmware(resources->adapter, resources->bootDma, pci,
                             &resources->bhiIo, &resources->window, stopFlag,
                             pdo, &resources->contexts, dump->mhi,
                             dump->attempts[0], rddm);
    if (NT_SUCCESS(status) && status != STATUS_SUCCESS)
        status = STATUS_DEVICE_NOT_READY;
    bootFlags = dump->attempts[0][NcmAttemptFlags];
    dump->final[NcmProbeFinalScenarios] = 1;
    dump->final[NcmProbeFinalSblOk] = !!(bootFlags & NcmAttemptFlagSbl);
    dump->final[NcmProbeFinalBhieOk] = !!(bootFlags & NcmAttemptFlagBhie);
    if (NT_SUCCESS(status) &&
        ((dump->attempts[0][NcmAttemptMhiStatusEnd] &
          (0xff00 | NcmMhiStatusSysErrMask)) !=
         (NcmMhiStateM0 << NcmMhiStatusStateShift)))
        status = STATUS_DEVICE_NOT_READY;
    if (NT_SUCCESS(status)) {
        // AMSS clients must register before channel probing.
        NcmDelayMs(750);
        status = NcmMhiProbeCommand(&resources->window, &resources->contexts,
                                    stopFlag, dump->command, 1u << 16, 0,
                                    controlCursor);
        if (NT_SUCCESS(status) && status != STATUS_SUCCESS)
            status = STATUS_DEVICE_NOT_READY;
        dump->command[NcmCommandStatus] = (ULONG)status;
    }
    (void)NcmStartupFinishMhi(&resources->startup, status == STATUS_SUCCESS);
    return status;
}

// Complete the WLFW/QMI exchange on an already started owner. This only
// establishes the control exchange; it does not assert WDI readiness.
static NTSTATUS NcmBootResourcesStartQmi(NcmBootResources *resources,
                                        PDRIVER_OBJECT driver,
                                        volatile LONG *stopFlag,
                                        NcmProbeDump *dump,
                                        NcmQmiWireEvidence *wire,
                                        ULONG *controlCursor)
{
    ULONG wakeDb = 0x300 + 127 * sizeof(ULONGLONG);
    NcmQmiScript *script;
    NTSTATUS status;
    if (!resources || !driver || !dump || !controlCursor ||
        resources->qmiScript)
        return STATUS_INVALID_PARAMETER;
    if (NcmStartupBeginQmi(&resources->startup))
        return STATUS_INVALID_DEVICE_STATE;
    script = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*script), 'sBpN');
    if (!script) {
        (void)NcmStartupFinishQmi(&resources->startup, 0);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    resources->qmiScript = script;
    RtlZeroMemory(script, sizeof(*script));
    script->fileId = NcmQmiBoardIdDefault;
    NcmMhiRingDoorbell(&resources->window, wakeDb, 1);
    status = NcmMhiProbeIpcr(&resources->window, &resources->contexts,
                             stopFlag, dump->ipcr, controlCursor,
                             &resources->wlfwMemory, wire, script, driver,
                             dump->qmiTrace, &resources->ipcr, 5000);
    if (NT_SUCCESS(status) && status != STATUS_SUCCESS)
        status = STATUS_DEVICE_NOT_READY;
    dump->ipcr[NcmIpcrStatus] = (ULONG)status;
    (void)NcmStartupFinishQmi(&resources->startup, status == STATUS_SUCCESS);
    return status;
}

// One serialized post-QMI control-plane pass. The caller owns the worker and
// all diagnostic buffers for the duration; this does not start a worker or
// imply that WDI or the data path is ready.
static NTSTATUS NcmBootResourcesServiceIpcr(NcmBootResources *resources,
                                            volatile LONG *stopFlag,
                                            NcmProbeDump *dump,
                                            NcmQmiWireEvidence *wire)
{
    NTSTATUS status;
    if (!resources || !dump)
        return STATUS_INVALID_PARAMETER;
    // Caller still owns a stable reference to resources throughout the call.
    if (!NcmServiceGateEnter(&resources->serviceGate))
        return STATUS_DEVICE_BUSY;
    if (!resources->qmiScript ||
        resources->startup.phase != NcmStartQmiReady ||
        !resources->ipcr.captured)
        status = STATUS_DEVICE_NOT_READY;
    else if (InterlockedCompareExchange(resources->removed, 0, 0))
        status = STATUS_DEVICE_REMOVED;
    else
        status = NcmMhiServiceIpcrBatch(&resources->window, &resources->contexts,
                                        &resources->ipcr, stopFlag, 0x300, 0x700,
                                        dump->ipcr, &resources->wlfwMemory, wire,
                                        resources->qmiScript, dump->qmiTrace);
    NcmServiceGateLeave(&resources->serviceGate);
    return status;
}

// The same serialized worker services CE2 after the diagnostic WMI setup.
// Frames are consumed in-place and recycled only after credit accounting.
// This is not yet a WDI BSS/data indication path.
typedef struct {
    const UCHAR *mac; // A map verifies the MAC. An unmap verifies the known ID.
    uint32_t id;
    BOOLEAN confirmed;
} NcmHttPeerWatch;

typedef struct {
    ULONG event;
    ULONG tag;
    ULONG value;
    BOOLEAN received;
    BOOLEAN scanStarted;
    BOOLEAN scanFailed;
    BOOLEAN (*match)(PVOID context, const UCHAR *frame, ULONG bytes, UCHAR endpoint);
    PVOID context;
    BOOLEAN transferComplete;
    NcmHttPeerWatch *peerWatch;
    BOOLEAN scan11dEnabled;
    BOOLEAN scan11dSubmitted;
    uint32_t scan11dCountry;
} NcmWmiRuntimeReply;

static BOOLEAN NcmWmiRuntimeReplyComplete(const NcmWmiRuntimeReply *reply)
{
    if (!reply)
        return TRUE;
    if (!reply->peerWatch)
        return reply->received;
    return reply->peerWatch->confirmed && (reply->received || (!reply->event && !reply->match));
}

static NTSTATUS NcmBootResourcesAdoptCe1(NcmBootResources *resources,
                                         volatile LONG *stopFlag, const NcmQmiWireEvidence *wire)
{
    const NcmCeRxLayout *layout = &NcmCe1Layout;
    const NcmMhiContexts *contexts = &resources->contexts;
    ULONG *descriptors;
    volatile ULONG *statuses;
    ULONG consumed, i;

    if (wire->httProbeStatus != STATUS_SUCCESS)
        return STATUS_SUCCESS;
    if ((stopFlag && InterlockedCompareExchange(stopFlag, 0, 0)) ||
        InterlockedCompareExchange(resources->removed, 0, 0))
        return STATUS_CANCELLED;
    if (!contexts->dpExtraArena || !resources->window.map ||
        resources->window.mapped < layout->consumerRegister + sizeof(ULONG) ||
        wire->httCapturedCount > RTL_NUMBER_OF(wire->httCapturedLengths))
        return STATUS_DEVICE_DATA_ERROR;
    // The version probe and snapshot advanced the consumer without reposting.
    consumed = 1 + wire->httCapturedCount;
    if (NcmCeRxAdopt(&resources->ce1, 512, consumed))
        return STATUS_DEVICE_DATA_ERROR;
    descriptors = (ULONG *)(contexts->dpExtraArena + layout->descriptors);
    statuses = (volatile ULONG *)(contexts->dpExtraArena + layout->statuses);
    for (i = 0; i < consumed; ++i) {
        ULONGLONG address = contexts->dpExtraDevice + layout->buffers + i * 2048;
        ULONG slot = (NcmCeRxPosted + i) * 2;
        statuses[i * 4] &= 0xffffu;
        descriptors[slot] = (ULONG)address;
        descriptors[slot + 1] = (ULONG)(address >> 32);
    }
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(resources->window.map + layout->producerRegister),
                         resources->ce1.producer * 2);
    resources->ce1ServiceReady = TRUE;
    return STATUS_SUCCESS;
}

static NTSTATUS NcmBootResourcesServiceCe1(NcmBootResources *resources,
                                           volatile LONG *stopFlag, const NcmQmiWireEvidence *wire,
                                           NcmHttPeerWatch *peerWatch)
{
    const NcmCeRxLayout *layout = &NcmCe1Layout;
    const NcmMhiContexts *contexts = &resources->contexts;
    const ULONG endpoint = (NcmReadLe32(wire->htcConnectResponse + 12) >> 8) & 0xff;
    const volatile ULONG *remote;
    ULONG i;

    if (!resources->ce1ServiceReady)
        return STATUS_SUCCESS;
    remote = (const volatile ULONG *)(contexts->dpExtraArena + layout->remote);
    for (i = 0; i < NcmCeRxPosted; ++i) {
        uint32_t slot;
        PUCHAR frame;
        ULONG head, bytes;
        int available;
        if (stopFlag && InterlockedCompareExchange(stopFlag, 0, 0))
            return STATUS_CANCELLED;
        if (InterlockedCompareExchange(resources->removed, 0, 0))
            return STATUS_DEVICE_REMOVED;
        head = remote[1];
        KeMemoryBarrier();
        available = NcmCeRxNext(contexts->dpExtraArena, layout, &resources->ce1,
                                 head, &slot, &frame, &bytes);
        if (available < 0)
            return STATUS_DEVICE_DATA_ERROR;
        if (!available)
            break;
        if (peerWatch && !peerWatch->confirmed) {
            int match = peerWatch->mac
                ? NcmHttMatchPeerMap(frame, bytes, (UCHAR)endpoint, peerWatch->mac, &resources->stationPeer)
                : NcmHttMatchPeerUnmap(frame, bytes, (UCHAR)endpoint, peerWatch->id);
            if (!match) {
                peerWatch->confirmed = TRUE;
                NcmTraceWdi(NcmTraceHttPeerConfirmed, 0, peerWatch->mac ? 1 : 2);
                if (peerWatch->mac)
                    peerWatch->id = resources->stationPeer.id;
            }
        }
        (void)NcmHttObserveStationUnmap(&resources->stationPeer, frame, bytes, (UCHAR)endpoint);
        if (resources->httStatsCookie && !resources->httTxStats.done &&
            NcmHttReadTxStats(&resources->httTxStats, frame, bytes, (UCHAR)endpoint,
                               resources->httStatsCookie) < 0)
            resources->httStatsInvalid = TRUE;
        if (bytes >= 12 && frame[0] == endpoint) {
            ULONG payload = NcmReadLe32(frame) >> 16;
            ULONG trailer = (frame[1] & 2) ? frame[4] : 0;
            if (payload >= 4 && payload <= bytes - 8 && trailer <= payload - 4) {
                ULONG type = frame[8];
                if (type == 3 || type == 4 || type == 0x1e || type == 0x1f || type == 0x2b)
                    NcmTraceWdi(NcmTraceHttPeerEvent, 0, type);
            }
        }
        RtlSecureZeroMemory(frame, bytes);
        if (NcmCeRxRecycle(contexts->dpExtraArena, contexts->dpExtraDevice,
                            resources->window.map, layout, &resources->ce1, slot))
            return STATUS_DEVICE_DATA_ERROR;
    }
    return STATUS_SUCCESS;
}

static NTSTATUS NcmBootResourcesServiceCe2(NcmBootResources *resources,
                                           volatile LONG *stopFlag,
                                           NcmQmiWireEvidence *wire,
                                           NcmIpcrWorkerStats *stats,
                                           NcmWmiBeaconSink beaconSink,
                                           PVOID sinkContext, NcmWmiRuntimeReply *reply)
{
    volatile ULONG *remoteWords;
    ULONG i;
    if (!resources->ce2ServiceReady)
        return STATUS_SUCCESS;
    if (!wire || !stats || !resources->contexts.arena || !resources->window.map ||
        resources->window.mapped < 0x908)
        return STATUS_DEVICE_NOT_READY;
    ++stats->ce2Passes;
    remoteWords = (volatile ULONG *)(resources->contexts.arena + 0x44000);
    for (i = 0; i < 32; ++i) {
        uint32_t bufferIndex;
        PUCHAR frame;
        ULONG bytes, head;
        int available;
        if (stopFlag && InterlockedCompareExchange(stopFlag, 0, 0))
            return STATUS_CANCELLED;
        if (InterlockedCompareExchange(resources->removed, 0, 0))
            return STATUS_DEVICE_REMOVED;
        KeMemoryBarrier();
        head = remoteWords[1];
        available = NcmCeRxNext(resources->contexts.arena, &NcmCe2Layout,
                               &resources->ce2, head, &bufferIndex, &frame, &bytes);
        if (available < 0)
            return STATUS_DEVICE_DATA_ERROR;
        if (!available)
            return STATUS_SUCCESS;
        ++stats->ce2Completions;
        NcmTrackWmiCredits(wire, frame, bytes);
        if (wire->wmiCreditParseErrors)
            return STATUS_DEVICE_DATA_ERROR;
        if (reply && bytes >= 20 && wire->wmiConnectResponseBytes >= 16 &&
            (NcmReadLe32(frame) & 0xffu) ==
            ((NcmReadLe32(wire->wmiConnectResponse + 12) >> 8) & 0xffu) &&
            (NcmReadLe32(frame) >> 16) >= 12 &&
            (NcmReadLe32(frame) >> 16) <= bytes - 8) {
            ULONG eventId = NcmReadLe32(frame + 8) & 0xffffffu;
            if (reply->scan11dSubmitted && !reply->scan11dCountry)
                reply->scan11dCountry = NcmWmi11dCountry(frame, bytes, frame[0]);
            if (reply->match) {
                if (reply->match(reply->context, frame, bytes, frame[0]))
                    reply->received = TRUE;
            } else if (eventId == reply->event && reply->event != 0x3001) {
                if (NcmReadLe32(frame + 12) == reply->tag &&
                    NcmReadLe32(frame + 16) == reply->value)
                    reply->received = TRUE;
            } else if (eventId == 0x3001 && reply->event == eventId &&
                       !reply->received) {
                NcmWmiScanEvent event;
                if (NcmWmiParseScanEvent(frame, bytes, frame[0], 1,
                                         reply->value, 0, &event) == 0) {
                    NcmTraceWdi(NcmTraceScanFirmware, event.reason, event.type);
                    if (event.type & 8)
                        NcmTraceWdi(NcmTraceScanChannel, 0, event.frequency);
                    if (event.type & NcmScanStarted)
                        reply->scanStarted = TRUE;
                    if (event.type & (NcmScanCompleted | NcmScanStartFailed)) {
                        reply->received = TRUE;
                        reply->scanFailed = !reply->scanStarted ||
                                            (event.type & NcmScanStartFailed) ||
                                            event.reason != 0;
                    }
                }
            }
        }
        if (beaconSink && bytes >= 12 && wire->wmiConnectResponseBytes >= 16 &&
            (NcmReadLe32(frame) & 0xffu) ==
            ((NcmReadLe32(wire->wmiConnectResponse + 12) >> 8) & 0xffu)) {
            NcmBeacon beacon;
            if (!NcmWmiParseBeacon(frame, bytes, &beacon)) {
                if (beacon.vht80.centerMhz) {
                    uint32_t restrictions;
                    ULONG rulesBytes;
                    const UCHAR *rules = NcmStationRules(resources, wire, &rulesBytes);
                    NcmVht80Policy policy = NcmWmiVht80Policy(rules,
                        rulesBytes, beacon.frequency,
                        beacon.vht80.centerMhz, NULL, &restrictions);
                    NcmTraceWdi(NcmTraceScanVht80, beacon.frequency,
                                ((ULONG)policy << 16) | beacon.vht80.centerMhz);
                    if (restrictions)
                        NcmTraceWdi(NcmTraceScanVht80Restriction, beacon.frequency, restrictions);
                }
                beaconSink(sinkContext, frame, bytes);
            }
        }
        if (NcmCeRxRecycle(resources->contexts.arena, resources->contexts.device,
                            resources->window.map, &NcmCe2Layout, &resources->ce2, bufferIndex))
            return STATUS_DEVICE_DATA_ERROR;
        ++stats->ce2Reposted;
    }
    return STATUS_SUCCESS;
}

typedef struct {
    const NcmWmiStationDatapath *datapath;
    PVOID context;
    ULONGLONG deadline;
    ULONG peerId;
    ULONG rxSkipWords[NcmReoDestinationRings];
    UCHAR bssid[6];
    ULONG installedKeys;
    NcmWdiCcmpKey keys[5]; /* PTK and the four GTK indices */
    ULONGLONG rxPacketNumber[5][NcmRxCcmpTrafficClasses];
    BOOLEAN finalResponseSent;
    BOOLEAN authorized;
} NcmStationLink;

struct NcmIpcrDiagnosticWorker {
    NcmBootResources *resources;
    volatile LONG *stopFlag;
    NcmProbeDump *dump;
    NcmQmiWireEvidence *wire;
    NcmWmiBeaconSink beaconSink;
    PVOID sinkContext;
    VOID (*completed)(PVOID);
    PVOID completedContext;
    KEVENT stopEvent;
    PKEVENT stationTxReady;  // Borrowed synchronization event owned by the adapter.
    PEX_TIMER datapathTimer;
    ULONGLONG datapathActiveUntil;
    KEVENT resourcesReleased;
    HANDLE thread;
    NTSTATUS status;
    NcmIpcrWorkerStats stats;
    KSPIN_LOCK stationLock;
    BOOLEAN stationStopped;
    NcmStationTask stationTask;
    BOOLEAN stationExists;
    UCHAR stationMac[6];
    UCHAR stationPendingMac[6];
    BOOLEAN stationMacPending;
    BOOLEAN stationHt20;
    BOOLEAN station11dAttempted;
    ULONG station11dStatus;
    uint32_t station11dCountry;
    ULONG stationRegionalStatus;
    ULONG stationRegionalEvent;
    ULONG stationRegionalTag;
    BOOLEAN stationRegionalAttempted;
    BOOLEAN stationRegionalReceived;
    ULONG stationRegionalBytes;
    uint32_t stationRegionalPolicies[NcmWifiVht80CenterCount];
    uint32_t stationHt20Sgi;
    NcmWmiStationComplete stationComplete;
    const NcmWmiStationDatapath *stationDatapath;
    NcmStationLink link;
    UCHAR stationDisconnectBssid[6];
    UCHAR stationAssocRequest[512];
    UCHAR stationAssocResponse[NcmWdiAssocBodyMax];
    ULONG stationAssocRequestBytes;
    ULONG stationAssocResponseBytes;
    NcmWdiCcmpKeys stationKeys;
    NcmWmiStationComplete stationKeysComplete;
    PVOID stationKeysContext;
    volatile LONG stationKeysCancelled;
    PVOID stationContext;
    ULONG scanSequence;
    ULONG scanTimeMs;
    ULONG connectionSequence;
    volatile LONG scanCancelRequested;
    NcmWdiStationTarget stationTarget;
    NcmStationAttempt *stationAttempt;
};

ULONG NcmIpcrWorkerCopyStationRules(NcmIpcrDiagnosticWorker *worker, UCHAR *buffer,
                                    ULONG capacity)
{
    ULONG bytes;
    KIRQL irql;
    const UCHAR *rules;
    if (!worker || !buffer)
        return 0;
    KeAcquireSpinLock(&worker->stationLock, &irql);
    rules = NcmStationRules(worker->resources, worker->wire, &bytes);
    if (bytes > capacity || bytes > sizeof(worker->resources->stationRules))
        bytes = 0;
    if (bytes)
        RtlCopyMemory(buffer, rules, bytes);
    KeReleaseSpinLock(&worker->stationLock, irql);
    return bytes;
}

// The worker owns this timer and uses it only for authorized traffic.
// Ordinary relative waits can round a short delay up to a system clock tick.
static NTSTATUS NcmWaitStationDatapath(NcmIpcrDiagnosticWorker *worker, LONGLONG dueTime,
                                       BOOLEAN wakeOnTx)
{
    LARGE_INTEGER fallback;
    PVOID objects[] = {&worker->stopEvent, worker->datapathTimer, worker->stationTxReady};
    ULONG count = wakeOnTx && worker->stationTxReady ? 3 : 2;
    NTSTATUS status;

    if (!worker->datapathTimer) {
        fallback.QuadPart = dueTime;
        return KeWaitForSingleObject(&worker->stopEvent, Executive, KernelMode, FALSE, &fallback);
    }
    ExSetTimer(worker->datapathTimer, dueTime, 0, NULL);
    status = KeWaitForMultipleObjects(count, objects, WaitAny,
                                       Executive, KernelMode, FALSE, NULL, NULL);
    if (status != STATUS_WAIT_1)
        ExCancelTimer(worker->datapathTimer, NULL);
    return status == STATUS_WAIT_0 ? STATUS_SUCCESS : STATUS_TIMEOUT;
}

// Single command at a time. Do not reuse the common buffer unless CE3 has
// advanced to the new tail. The resource owner retains DMA on any failure.
static NTSTATUS NcmWmiRuntimeCommand(NcmBootResources *resources,
                                     volatile LONG *stopFlag,
                                     NcmIpcrDiagnosticWorker *worker,
                                     NcmProbeDump *dump, NcmQmiWireEvidence *wire,
                                     ULONG command, const uint32_t *payload,
                                     ULONG words, NcmWmiRuntimeReply *reply)
{
    enum { RingWords = 32 * 4 };
    NcmIpcrWorkerStats stats = {0};
    const ULONG endpoint = (NcmReadLe32(wire->wmiConnectResponse + 12) >> 8) & 0xff;
    const BOOLEAN scan = command == 0x3001;
    const BOOLEAN vdevStart = command == 0x5003;
    const BOOLEAN peerDelete = command == 0x6002;
    ULONG timeoutMs = scan ? 6000 : 1000;
    ULONGLONG deadline;
    volatile ULONG *consumer = (volatile ULONG *)(resources->contexts.arena + 0x57000);
    ULONG tail = resources->wmiRuntimeTail;
    ULONG next = (tail + 4) % RingWords;
    BOOLEAN submitted = FALSE;
    BOOLEAN cancelSent = FALSE;
    BOOLEAN bufferInFlight = FALSE;
    ULONGLONG countryDeadline = 0;

    if (vdevStart || peerDelete || command == NcmWmiCurrentCountryCmd)
        timeoutMs = 3000;
    deadline = KeQueryInterruptTime() + (ULONGLONG)timeoutMs * 10000;
    if (!endpoint || !resources->contexts.arena ||
        !resources->window.map || resources->window.mapped < 0x90c ||
        (scan && (!worker || !reply)))
        return STATUS_DEVICE_NOT_READY;
    if (tail >= RingWords || (tail & 3) || !words ||
        words > NcmWmiRuntimeBufferBytes / sizeof(ULONG) - 3)
        return STATUS_INVALID_PARAMETER;
    do {
        NTSTATUS status;
        BOOLEAN cancel = scan && InterlockedCompareExchange(&worker->scanCancelRequested, 0, 0);
        if (worker && KeReadStateEvent(&worker->stopEvent))
            return STATUS_CANCELLED;
        if (cancel && !submitted)
            return STATUS_CANCELLED;
        status = NcmBootResourcesServiceIpcr(resources, stopFlag, dump, wire);
        if (status != STATUS_SUCCESS)
            return status;
        status = NcmBootResourcesServiceCe2(resources, stopFlag, wire,
                                            worker ? &worker->stats : &stats,
                                            scan && submitted && !cancel ? worker->beaconSink : NULL,
                                            scan && submitted && !cancel ? worker->sinkContext : NULL,
                                            submitted ? reply : NULL);
        if (status != STATUS_SUCCESS)
            return status;
        status = NcmBootResourcesServiceCe1(resources, stopFlag, wire,
                                             submitted && reply ? reply->peerWatch : NULL);
        if (status != STATUS_SUCCESS)
            return status;
        KeMemoryBarrier();
        if (!submitted) {
            if (*consumer != tail)
                return STATUS_DEVICE_DATA_ERROR;
            if (wire->wmiCreditsAvailable) {
                if (NcmSendWmiProbe(&resources->contexts, wire, resources->window.map,
                                    endpoint, tail / 4, NcmWmiRuntimeBufferOffset,
                                    command, payload, words))
                    return STATUS_DEVICE_DATA_ERROR;
                submitted = TRUE;
                bufferInFlight = TRUE;
                if (scan)
                    NcmTraceWdi(NcmTraceScanPublished, 0, tail);
            }
        } else if (*consumer == next) {
            if (bufferInFlight) {
                // CE3 has consumed the published transfer. Only now may the
                // host clear its staging buffer or use it for another command.
                KeMemoryBarrier();
                RtlSecureZeroMemory(resources->contexts.arena + NcmWmiRuntimeBufferOffset,
                                    NcmWmiRuntimeBufferBytes);
                bufferInFlight = FALSE;
            }
            resources->wmiRuntimeTail = next;
            if (reply)
                reply->transferComplete = TRUE;
            if (NcmWmiRuntimeReplyComplete(reply)) {
                if (cancel)
                    return STATUS_CANCELLED;
                if (scan && reply->scanFailed)
                    return STATUS_UNSUCCESSFUL;
                if (!scan || !reply->scan11dSubmitted || reply->scan11dCountry)
                    return STATUS_SUCCESS;
                if (!countryDeadline)
                    countryDeadline = min(deadline, KeQueryInterruptTime() + 1200ULL * 10000);
                if (KeQueryInterruptTime() >= countryDeadline)
                    return STATUS_SUCCESS;
            }
            if (cancel && !cancelSent && wire->wmiCreditsAvailable) {
                const uint32_t stop[] = {0x004e0014, 1, reply->value, 0, 0, wire->vdevPdevId};
                if (NcmSendWmiProbe(&resources->contexts, wire, resources->window.map,
                                    endpoint, next / 4, NcmWmiRuntimeBufferOffset, 0x3002,
                                    stop, RTL_NUMBER_OF(stop)))
                    return STATUS_DEVICE_DATA_ERROR;
                next = (next + 4) % RingWords;
                cancelSent = TRUE;
                bufferInFlight = TRUE;
                deadline = min(deadline, KeQueryInterruptTime() + 500ULL * 10000);
            } else if (scan && !cancel && reply->scan11dEnabled && !reply->scan11dSubmitted &&
                       reply->scanStarted && !reply->received && wire->wmiCreditsAvailable) {
                uint32_t start[NcmWmi11dStartWords];
                NcmWmiBuild11dStart(start, 0);
                if (NcmSendWmiProbe(&resources->contexts, wire, resources->window.map,
                                    endpoint, next / 4, NcmWmiRuntimeBufferOffset,
                                    NcmWmi11dStartCmd, start, RTL_NUMBER_OF(start)))
                    return STATUS_DEVICE_DATA_ERROR;
                next = (next + 4) % RingWords;
                bufferInFlight = TRUE;
                reply->scan11dSubmitted = TRUE;
            }
        }
        NcmDelayMs(1);
    } while (KeQueryInterruptTime() < deadline);
    if (countryDeadline && !bufferInFlight)
        return InterlockedCompareExchange(&worker->scanCancelRequested, 0, 0) ?
            STATUS_CANCELLED : STATUS_SUCCESS;
    if (vdevStart)
        NcmTraceWdi(NcmTraceVdevStartTimeout, (ULONG)STATUS_IO_TIMEOUT,
                     !submitted ? 0 : (bufferInFlight ? 1 : 2));
    if (peerDelete)
        NcmTraceWdi(NcmTracePeerDeleteTimeout, (ULONG)STATUS_IO_TIMEOUT,
                     !submitted ? 0 : (bufferInFlight ? 1 : 2));
    return STATUS_IO_TIMEOUT;
}

typedef struct {
    const NcmWdiStationTarget *target;
    const UCHAR *mac;
    uint32_t descriptor;
    ULONG pdev;
    ULONG firmwareStatus;
    uint32_t dot11Status;
    uint32_t aid;
    BOOLEAN association;
    BOOLEAN txDone;
    BOOLEAN responseReceived;
    NcmDot11AssocRates rates;
    PUCHAR responseBody;
    ULONG responseBodyBytes;
} NcmMgmtExchange;

enum { NcmStationListenInterval = 10 };

static BOOLEAN NcmMatchManagementExchange(PVOID context, const UCHAR *frame,
                                          ULONG bytes, UCHAR endpoint)
{
    NcmMgmtExchange *exchange = context;
    uint32_t pdev, status;
    NcmMgmtRx rx;
    if (!NcmWmiMatchMgmtTxCompletion(frame, bytes, endpoint, exchange->descriptor,
                                     &status, &pdev) && pdev == exchange->pdev) {
        exchange->firmwareStatus = status;
        exchange->txDone = TRUE;
    }
    if (!exchange->responseReceived && !NcmWmiParseMgmtRx(frame, bytes, &rx) &&
        rx.frequency == exchange->target->frequency) {
        int match = exchange->association
            ? NcmDot11MatchAssocResponse(frame + rx.offset, rx.bytes, exchange->target->bssid,
                                         exchange->mac, &exchange->dot11Status, &exchange->aid)
            : NcmDot11MatchAuthResponse(frame + rx.offset, rx.bytes, exchange->target->bssid,
                                        exchange->mac, &exchange->dot11Status);
        exchange->responseReceived = match == 0;
        if (exchange->responseReceived && exchange->association && !exchange->dot11Status) {
            (void)NcmDot11ParseAssocRates(frame + rx.offset, rx.bytes, &exchange->rates);
            if (rx.bytes >= 24 && rx.bytes - 24 <= NcmWdiAssocBodyMax) {
                exchange->responseBodyBytes = rx.bytes - 24;
                RtlCopyMemory(exchange->responseBody, frame + rx.offset + 24, exchange->responseBodyBytes);
            }
        }
    }
    return exchange->txDone && (exchange->firmwareStatus || exchange->responseReceived);
}

static NTSTATUS NcmExchangeManagement(NcmIpcrDiagnosticWorker *worker, BOOLEAN association,
                                       NcmStationAttempt *attempt, NcmDot11AssocRates *rates)
{
    enum { FramesOffset = 0x5e000, FrameCapacity = 512 };
    NcmBootResources *resources = worker->resources;
    NcmMgmtExchange exchange = {0};
    NcmWmiRuntimeReply reply = {0};
    uint32_t slot, completedSlot, words, command[26];
    ULONGLONG address;
    PUCHAR frame;
    USHORT sequence = (USHORT)((worker->connectionSequence * 2 + association) & 0xfff);
    int length;
    NTSTATUS status;
    NcmDot11AssocPhy phy = worker->stationHt20 ? NcmDot11AssocHt20 : NcmDot11AssocErp;
    ULONG vhtRxCapabilities = 0;
    if (worker->stationHt20Sgi)
        phy = NcmDot11AssocHt20Sgi;

    C_ASSERT(FramesOffset + NcmMgmtTxSlots * FrameCapacity <= NcmMhiRddmVectorOffset);
    exchange.target = &worker->stationTarget;
    if (exchange.target->vht80.centerMhz)
        phy = NcmDot11AssocVht80;
    if (association && phy == NcmDot11AssocVht80) {
        ULONG local = NcmWmiBaseVhtCapabilities(worker->wire->wmiEvents[1],
                                                worker->wire->wmiEventLengths[1]);
        ULONG advertised = (local >> NcmDot11VhtAmpduShift) & 7u;
        ULONG vhtAmpduExponent = min(advertised, NcmDot11VhtRxAmpduMaxExponent);
        vhtRxCapabilities = (vhtAmpduExponent << NcmDot11VhtAmpduShift) |
                            (local & NcmDot11VhtRxFeatures);
        NcmTraceWdi(NcmTraceStationVhtAmpdu, advertised, vhtAmpduExponent);
    }
    exchange.mac = worker->stationMac;
    exchange.association = association;
    exchange.pdev = worker->wire->vdevPdevId;
    if (association)
        exchange.responseBody = worker->stationAssocResponse;
    if (NcmMgmtTxReserve(&resources->managementTx, &slot, &exchange.descriptor))
        return STATUS_INSUFFICIENT_RESOURCES;
    frame = resources->contexts.arena + FramesOffset + slot * FrameCapacity;
    address = resources->contexts.device + FramesOffset + slot * FrameCapacity;
    length = association
        ? NcmDot11BuildAssocRequest(frame, FrameCapacity, exchange.target->bssid,
                                   exchange.mac, sequence, NcmStationListenInterval, exchange.target->ssid,
                                   exchange.target->ssidBytes, 1, phy, vhtRxCapabilities)
        : NcmDot11BuildAuthOpen(frame, FrameCapacity, exchange.target->bssid,
                               exchange.mac, sequence);
    if (length < 0 ||
        NcmWmiBuildMgmtTx(command, RTL_NUMBER_OF(command), &words, 0,
                           exchange.descriptor, 0, // On the configured vdev channel.
                           address, frame, (uint32_t)length)) {
        NcmMgmtTxCancelUnpublished(&resources->managementTx, slot, exchange.descriptor);
        return STATUS_INVALID_PARAMETER;
    }
    if (NcmMgmtTxPublish(&resources->managementTx, slot, exchange.descriptor))
        return STATUS_INVALID_DEVICE_STATE;
    if (association) {
        C_ASSERT(FrameCapacity <= sizeof(worker->stationAssocRequest));
        worker->stationAssocRequestBytes = (ULONG)length - 24;
        RtlCopyMemory(worker->stationAssocRequest, frame + 24, worker->stationAssocRequestBytes);
    }
    reply.match = NcmMatchManagementExchange;
    reply.context = &exchange;
    status = NcmWmiRuntimeCommand(resources, worker->stopFlag, worker, worker->dump,
                                   worker->wire, 0x7008, command, words, &reply);
    NcmTraceWdi(association ? NcmTraceAssocExchange : NcmTraceAuthExchange,
                 (ULONG)status, (reply.transferComplete ? 1u : 0u) |
                 (exchange.txDone ? 2u : 0u) | (exchange.responseReceived ? 4u : 0u));
    if (exchange.txDone)
        NcmTraceWdi(NcmTraceMgmtCompletion, exchange.firmwareStatus, association);
    if (exchange.txDone) {
        if (NcmMgmtTxComplete(&resources->managementTx, exchange.descriptor,
                              &completedSlot) || completedSlot != slot)
            return STATUS_DEVICE_DATA_ERROR;
        RtlSecureZeroMemory(frame, (SIZE_T)length);
    }
    if (exchange.responseReceived) {
        attempt->dot11Status = exchange.dot11Status;
        attempt->aid = exchange.aid;
        if (rates)
            *rates = exchange.rates;
    }
    if (association)
        worker->stationAssocResponseBytes = exchange.responseBodyBytes;
    if (status == STATUS_SUCCESS && (exchange.dot11Status || exchange.firmwareStatus))
        return STATUS_CONNECTION_REFUSED;
    if (status == STATUS_IO_TIMEOUT && reply.transferComplete && exchange.txDone &&
        !exchange.responseReceived)
        return STATUS_NETWORK_UNREACHABLE;
    return status;
}

static BOOLEAN NcmMatchVdevStart(PVOID context, const UCHAR *frame, ULONG bytes,
                                  UCHAR endpoint)
{
    uint32_t request, status;
    if (NcmWmiParseVdevStartResponse(frame, bytes, endpoint, 0, &request, &status))
        return FALSE;
    NcmTraceWdi(NcmTraceVdevStartResponse, status, request);
    if (request != 0)
        return FALSE;
    *(uint32_t *)context = status;
    return TRUE;
}

static BOOLEAN NcmMatchStationPeerDelete(PVOID context, const UCHAR *frame,
                                         ULONG bytes, UCHAR endpoint)
{
    return NcmWmiMatchPeerDelete(frame, bytes, endpoint, context) == 0;
}

static BOOLEAN NcmMatchStationPeerAssoc(PVOID context, const UCHAR *frame,
                                        ULONG bytes, UCHAR endpoint)
{
    const NcmPeerAssoc *peer = context;
    return NcmWmiMatchPeerAssocConf(frame, bytes, endpoint, peer->vdevId, peer->mac) == 0;
}

static NTSTATUS NcmConfigureStationRxFilter(NcmIpcrDiagnosticWorker *worker)
{
    enum { SourceRing = 0x104000, ConsumerOffset = 0x10c000, FilterOffset = 0x10d180,
           SourceSlot = 3, PreviousTail = SourceSlot * 4, NextTail = PreviousTail + 4 };
    NcmBootResources *resources = worker->resources;
    NcmMhiContexts *contexts = &resources->contexts;
    NcmQmiWireEvidence *wire = worker->wire;
    const ULONG endpoint = (NcmReadLe32(wire->htcConnectResponse + 12) >> 8) & 0xffu;
    uint32_t message[NcmHttRxFilterWords + 2];
    volatile ULONG *consumer;
    ULONG *descriptor;
    ULONGLONG dma, deadline;

    if (resources->httMacFilterTransferred)
        return STATUS_SUCCESS;
    if (!endpoint || wire->httAuxStatus[0] != STATUS_SUCCESS ||
        !contexts->dpExtraArena || contexts->dpExtraBytes < FilterOffset + sizeof(message) ||
        !resources->window.map || resources->window.mapped < 0x918)
        return STATUS_DEVICE_NOT_READY;
    if (NcmHttBuildMacRxFilter(message + 2, NcmHttRxFilterWords, 1, NcmRxBufferBytes))
        return STATUS_INVALID_PARAMETER;
    if (InterlockedCompareExchange(resources->removed, 0, 0))
        return STATUS_DEVICE_REMOVED;
    if (KeReadStateEvent(&worker->stopEvent) ||
        (worker->stopFlag && InterlockedCompareExchange(worker->stopFlag, 0, 0)))
        return STATUS_CANCELLED;
    consumer = (volatile ULONG *)(contexts->dpExtraArena + ConsumerOffset);
    KeMemoryBarrier();
    if (*consumer != PreviousTail)
        return STATUS_INVALID_DEVICE_STATE;

    dma = contexts->dpExtraDevice + FilterOffset;
    message[0] = ((sizeof(message) - 8) << 16) | endpoint;
    message[1] = SourceSlot << 8;
    RtlCopyMemory(contexts->dpExtraArena + FilterOffset, message, sizeof(message));
    descriptor = (ULONG *)(contexts->dpExtraArena + SourceRing) + SourceSlot * 4;
    descriptor[0] = (ULONG)dma;
    descriptor[1] = (ULONG)(dma >> 32) | ((ULONG)sizeof(message) << 16);
    descriptor[2] = endpoint;
    descriptor[3] = 0;
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(resources->window.map + 0x914), NextTail);

    deadline = KeQueryInterruptTime() + 1000ULL * 10000;
    do {
        NTSTATUS status;
        if (KeReadStateEvent(&worker->stopEvent))
            return STATUS_CANCELLED;
        status = NcmBootResourcesServiceIpcr(resources, worker->stopFlag, worker->dump, wire);
        if (status != STATUS_SUCCESS)
            return status;
        KeMemoryBarrier();
        if (*consumer == NextTail) {
            resources->httStatsTail = NextTail;
            resources->httMacFilterTransferred = TRUE;
            return STATUS_SUCCESS;
        }
        NcmDelayMs(1);
    } while (KeQueryInterruptTime() < deadline);
    return STATUS_IO_TIMEOUT;
}

static VOID NcmCollectStationTxStats(NcmIpcrDiagnosticWorker *worker, ULONG phase)
{
    enum { SourceRing = 0x104000, ConsumerOffset = 0x10c000,
           StatsOffset = 0x10d200, RingWords = 2048 * 4 };
    NcmBootResources *resources = worker->resources;
    NcmMhiContexts *contexts = &resources->contexts;
    const ULONG endpoint = (NcmReadLe32(worker->wire->htcConnectResponse + 12) >> 8) & 0xff;
    uint32_t message[NcmHttTxStatsWords + 2] = {0};
    ULONG tail = resources->httStatsTail, next = (tail + 4) % RingWords, i;
    const volatile ULONG *consumer;
    ULONG *descriptor;
    ULONGLONG dma, deadline;
    NTSTATUS status = STATUS_DEVICE_NOT_READY;

    if (!endpoint || !resources->httMacFilterTransferred || !resources->ce1ServiceReady ||
        !contexts->dpExtraArena || contexts->dpExtraBytes < StatsOffset + sizeof(message) ||
        !resources->window.map || resources->window.mapped < 0x918)
        goto report;
    consumer = (const volatile ULONG *)(contexts->dpExtraArena + ConsumerOffset);
    KeMemoryBarrier();
    if (*consumer != tail || KeReadStateEvent(&worker->stopEvent) ||
        InterlockedCompareExchange(resources->removed, 0, 0))
        goto report;
    dma = contexts->dpExtraDevice + StatsOffset;
    if ((dma >> 40) ||
        NcmHttBuildTxStats(message + 2, worker->wire->vdevPdevId, ++resources->httStatsSequence))
        goto report;

    RtlZeroMemory(&resources->httTxStats, sizeof(resources->httTxStats));
    resources->httStatsInvalid = FALSE;
    resources->httStatsCookie = resources->httStatsSequence;
    message[0] = ((sizeof(message) - 8) << 16) | endpoint;
    message[1] = ((tail / 4) & 0xff) << 8;
    RtlCopyMemory(contexts->dpExtraArena + StatsOffset, message, sizeof(message));
    descriptor = (ULONG *)(contexts->dpExtraArena + SourceRing) + tail;
    descriptor[0] = (ULONG)dma;
    descriptor[1] = (ULONG)(dma >> 32) | ((ULONG)sizeof(message) << 16);
    descriptor[2] = endpoint;
    descriptor[3] = 0;
    resources->httStatsTail = next;
    KeMemoryBarrier();
    WRITE_REGISTER_ULONG((PULONG)(resources->window.map + 0x914), next);

    deadline = KeQueryInterruptTime() + 250ULL * 10000;
    do {
        if (KeReadStateEvent(&worker->stopEvent)) {
            status = STATUS_CANCELLED;
            break;
        }
        status = NcmBootResourcesServiceCe1(resources, worker->stopFlag, worker->wire, NULL);
        if (status != STATUS_SUCCESS)
            break;
        if (resources->httStatsInvalid) {
            status = STATUS_DEVICE_DATA_ERROR;
            break;
        }
        if (*consumer == next && resources->httTxStats.done) {
            for (i = 0; i < NcmHttStatsCount; ++i)
                if (resources->httTxStats.present & (1u << i))
                    NcmTraceWdi(NcmTraceStationTxStats, resources->httTxStats.counters[i],
                                (phase << 8) | (i + 1));
            break;
        }
        status = STATUS_IO_TIMEOUT;
        NcmDelayMs(1);
    } while (KeQueryInterruptTime() < deadline);
    resources->httStatsCookie = 0;
report:
    NcmTraceWdi(NcmTraceStationTxStats, (ULONG)status, phase << 8);
}

static NTSTATUS NcmConfirmStationPeer(NcmIpcrDiagnosticWorker *worker,
                                      const NcmDot11AssocRates *rates, ULONG aid)
{
    enum { PeerNeedsFourWayHandshake = 0x04 };
    NcmPeerAssoc peer = {0};
    NcmWmiRuntimeReply reply = {0};
    uint32_t command[NcmPeerAssocMaxWords], words;
    C_ASSERT(NcmLegacyRates <= NcmPeerAssocMaxRates);
    RtlCopyMemory(peer.mac, worker->stationTarget.bssid, sizeof(peer.mac));
    peer.associationId = aid;
    // Firmware's PEER_AUTH authorizes data, which must wait for WPA2.
    peer.peerFlags = PeerNeedsFourWayHandshake;
    peer.capabilities = rates->capabilities;
    peer.listenInterval = NcmStationListenInterval;
    peer.rateCount = rates->rateCount;
    if (worker->stationHt20 || worker->stationTarget.vht80.centerMhz) {
        peer.htMcs = rates->htMcs;
        peer.htAmpdu = rates->htAmpdu;
        peer.ht20Sgi = worker->stationHt20Sgi && rates->ht20Sgi;
    }
    if (worker->stationTarget.vht80.centerMhz) {
        ULONG local = NcmWmiBaseVhtCapabilities(worker->wire->wmiEvents[1],
                                                worker->wire->wmiEventLengths[1]);
        if (!rates->vhtPresent)
            return STATUS_NOT_SUPPORTED;
        peer.vht80 = TRUE;
        peer.htLdpc = rates->htLdpc;
        peer.vhtRxMcsMap = rates->vhtRxMcsMap;
        peer.vhtTxMcsMap = rates->vhtTxMcsMap;
        NcmTraceWdi(NcmTraceStationVhtMcs, peer.vhtRxMcsMap, peer.vhtTxMcsMap);
        peer.vhtCapabilities = rates->vhtCapabilities;
        if (!(local & NcmDot11VhtSgi80))
            peer.vhtCapabilities &= ~NcmDot11VhtSgi80;
        NcmTraceWdi(NcmTraceStationVhtSgi80, (local & NcmDot11VhtSgi80 ? 1u : 0u) |
                    (rates->vhtCapabilities & NcmDot11VhtSgi80 ? 2u : 0u),
                    !!(peer.vhtCapabilities & NcmDot11VhtSgi80));
    }
    RtlCopyMemory(peer.rates, rates->rates, sizeof(rates->rates));
    if (NcmWmiBuildPeerAssoc(command, RTL_NUMBER_OF(command), &words, &peer))
        return STATUS_NOT_SUPPORTED;
    if (peer.htMcs && !peer.vht80)
        NcmTraceWdi(NcmTraceStationHt20Sgi, worker->stationHt20Sgi, peer.ht20Sgi);
    reply.match = NcmMatchStationPeerAssoc;
    reply.context = &peer;
    return NcmWmiRuntimeCommand(worker->resources, worker->stopFlag, worker,
                                 worker->dump, worker->wire, 0x6005, command, words, &reply);
}

typedef struct {
    const volatile uint32_t *entries;
    ULONG producer;
    ULONG words;
    ULONG tailRegister;
} NcmReoSnapshot;

static BOOLEAN NcmReadReoSnapshot(NcmBootResources *resources, ULONG ring,
                                  NcmReoSnapshot *snapshot)
{
    NcmReoDestinationStorage storage;
    NcmDpRingSpec spec;
    const UCHAR *arena;
    ULONG bytes;
    if (InterlockedCompareExchange(resources->removed, 0, 0) ||
        NcmDpLocateReoStorage(ring, &storage) ||
        NcmDpCommonRingSpec(&spec, NcmDpReoDestination, ring))
        return FALSE;
    arena = storage.extraArena ? resources->contexts.dpExtraArena : resources->contexts.dpArena;
    bytes = storage.extraArena ? resources->contexts.dpExtraBytes : resources->contexts.dpBytes;
    if (!arena || storage.ringOffset > bytes || spec.ringBytes > bytes - storage.ringOffset ||
        storage.producerOffset > bytes || sizeof(uint32_t) > bytes - storage.producerOffset)
        return FALSE;
    snapshot->entries = (const volatile uint32_t *)(arena + storage.ringOffset);
    snapshot->words = spec.ringBytes / sizeof(uint32_t);
    snapshot->tailRegister = 0x80000 + (spec.location.r2 & 0x7ffff) + 4;
    snapshot->producer = *(const volatile uint32_t *)(arena + storage.producerOffset);
    KeMemoryBarrier();
    return snapshot->producer < snapshot->words &&
           snapshot->producer % NcmReoDestinationWords == 0;
}

typedef struct {
    NcmIpcrDiagnosticWorker *worker;
    ULONG peerId;
    NTSTATUS status;
    BOOLEAN inFlight;
    BOOLEAN firmwareDiscard;
    BOOLEAN finalDiscarded;
} NcmStationEapolTx;

static NDIS_STATUS NcmSendHostStationFrame(PVOID context, const UCHAR *packet, ULONG bytes, ULONG exemption);

static NTSTATUS NcmReleaseReoEntries(NcmBootResources *resources, ULONG tailRegister,
                                     ULONG previous, ULONG cursor)
{
    PUCHAR map = resources->window.map;
    ULONG window, selected;
    NTSTATUS status = STATUS_DEVICE_NOT_CONNECTED;
    if (!map || resources->window.mapped < NcmBarMapLimit ||
        (ULONGLONG)tailRegister + sizeof(ULONG) > resources->window.mapped)
        return STATUS_BUFFER_TOO_SMALL;
    if (InterlockedCompareExchange(resources->removed, 0, 0))
        return STATUS_DEVICE_REMOVED;
    window = READ_REGISTER_ULONG((PULONG)(map + 0x310c));
    if (window != MAXULONG) {
        selected = (window & ~0x3fu) | 0x40000014u;
        // TX completion polling can already own the REO register window.
        if (window != selected)
            WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), selected);
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
        if ((window == selected || READ_REGISTER_ULONG((PULONG)(map + 0x310c)) == selected) &&
            READ_REGISTER_ULONG((PULONG)(map + tailRegister)) == previous &&
            !InterlockedCompareExchange(resources->removed, 0, 0)) {
            WRITE_REGISTER_ULONG((PULONG)(map + tailRegister), cursor);
            if (READ_REGISTER_ULONG((PULONG)(map + tailRegister)) == cursor)
                status = STATUS_SUCCESS;
        }
        if (window != selected && !InterlockedCompareExchange(resources->removed, 0, 0))
            WRITE_REGISTER_ULONG((PULONG)(map + 0x310c), window);
    }
    return status;
}

enum NcmStationRxReject {
    NcmStationRxRejectFormat,
    NcmStationRxRejectKey,
    NcmStationRxRejectReplay,
    NcmStationRxRejectCount
};

static ULONG NcmCopyAuthorizedStationFrame(NcmIpcrDiagnosticWorker *worker,
                                           const UCHAR *buffer, ULONG capacity, ULONG reoBytes,
                                           ULONG rejected[NcmStationRxRejectCount],
                                           ULONG *replayRetries)
{
    NcmStationLink *link = &worker->link;
    NcmBootResources *resources = worker->resources;
    NcmRxCcmpPacket packet;
    ULONG bytes, slot;
    ULONGLONG *last;
    if (!link->authorized)
        return 0;
    bytes = NcmRxCopyStationCcmp(resources->stationRxFrame, sizeof(resources->stationRxFrame),
                                  buffer, capacity, reoBytes, worker->stationMac, link->bssid, &packet);
    if (!bytes) {
        ++rejected[NcmStationRxRejectFormat];
        return 0;
    }
    slot = packet.group ? packet.keyIndex + 1 : 0;
    last = &link->rxPacketNumber[slot][packet.trafficClass];
    if (!(link->installedKeys & (1u << slot)) || link->keys[slot].index != packet.keyIndex) {
        ++rejected[NcmStationRxRejectKey];
        RtlSecureZeroMemory(resources->stationRxFrame, bytes);
        return 0;
    }
    if (packet.packetNumber <= *last || packet.packetNumber <= link->keys[slot].receiveSequence) {
        ++rejected[NcmStationRxRejectReplay];
        if (resources->stationRxFrame[1] & 0x08) // 802.11 Retry
            ++*replayRetries;
        link->datapath->record(link->context, NcmStationRxReplay);
        RtlSecureZeroMemory(resources->stationRxFrame, bytes);
        return 0;
    }
    *last = packet.packetNumber;
    return bytes;
}

enum { NcmStationRxBatch = 64 };

static NTSTATUS NcmServiceStationReceive(NcmIpcrDiagnosticWorker *worker, ULONG *processed)
{
    NcmBootResources *resources = worker->resources;
    NcmStationLink *link = &worker->link;
    const ULONG sampleLimit = link->authorized ? NcmStationRxBatch : 16;
    const NcmMhiContexts *contexts = &resources->contexts;
    NcmRxRefill *refill = &resources->rxRefill;
    NcmDpLinkAddress *refillRing;
    volatile ULONG *head, *tail;
    ULONG ring, reason, sampled = 0, valid = 0, eapol = 0, copied = 0;
    ULONG eligible = 0, attempted = 0, queued = 0, refillRefreshes = 0, refillRecovered = 0;
    ULONG rejected[NcmStationRxRejectCount] = {0};
    ULONG replayRetries = 0, acceptedRetries = 0;
    if (processed)
        *processed = 0;
    if (!resources->quickWmiStartup || worker->wire->httRxSetupStatus != STATUS_SUCCESS)
        return STATUS_SUCCESS;
    if (!contexts->dpExtraArena || contexts->dpExtraBytes < NcmRxRefillTail + sizeof(ULONG))
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    refillRing = (NcmDpLinkAddress *)(contexts->dpExtraArena + NcmRxRefillOffset);
    head = (volatile ULONG *)(contexts->dpExtraArena + NcmRxRefillHead);
    tail = (volatile ULONG *)(contexts->dpExtraArena + NcmRxRefillTail);
    for (ring = 0; ring < NcmReoDestinationRings && sampled < sampleLimit; ++ring) {
        NcmReoSnapshot snapshot;
        const ULONG eligibleBefore = eligible;
        const ULONG replayBefore = rejected[NcmStationRxRejectReplay];
        ULONG previous = resources->rxConsumer[ring], cursor = previous;
        if (!NcmReadReoSnapshot(resources, ring, &snapshot) || cursor == snapshot.producer)
            continue;
        if (cursor >= snapshot.words || NcmRxRefillObserve(refill, *tail))
            return STATUS_DEVICE_DATA_ERROR;
        KeMemoryBarrier();
        while (cursor != snapshot.producer && sampled < sampleLimit) {
            uint32_t descriptor[NcmReoDestinationWords], bytes;
            ULONG i;
            int slot;
            BOOLEAN deliver = link->datapath && !link->rxSkipWords[ring] && !resources->stationPeer.unmapped;
            for (i = 0; i < NcmReoDestinationWords; ++i)
                descriptor[i] = snapshot.entries[cursor + i];
            slot = NcmRxReoBuffer(descriptor, resources->rxRecords, NcmRxBufferCount, &bytes);
            if (slot >= 0) {
                const NcmRxRecord *record = &resources->rxRecords[slot];
                ULONGLONG offset = record->deviceAddress - contexts->dpExtraDevice;
                PUCHAR buffer;
                NcmRxMsdu msdu;
                if (offset > contexts->dpExtraBytes ||
                    record->bytes > contexts->dpExtraBytes - offset)
                    return STATUS_DEVICE_DATA_ERROR;
                // Refresh a stale tail before deferring a completed RX entry.
                if (!refill->consumed[slot]) {
                    if (!link->authorized)
                        break;
                    ++refillRefreshes;
                    if (NcmRxRefillObserve(refill, *tail))
                        return STATUS_DEVICE_DATA_ERROR;
                    if (!refill->consumed[slot])
                        break;
                    ++refillRecovered;
                    KeMemoryBarrier();
                }
                buffer = contexts->dpExtraArena + (SIZE_T)offset;
                ++valid;
                if (deliver && bytes) {
                    ULONG frameBytes;
                    BOOLEAN handshake = !link->authorized &&
                                        NcmRxReadMsdu(buffer, record->bytes, bytes, &msdu) == 0 &&
                                        NcmRxIsEapol(&msdu);
                    if (handshake) {
                        ++eapol;
                        frameBytes = NcmRxCopyStationEapol(resources->stationRxFrame,
                            sizeof(resources->stationRxFrame), &msdu, worker->stationMac, link->bssid);
                    } else {
                        frameBytes = NcmCopyAuthorizedStationFrame(worker, buffer, record->bytes,
                                                                    bytes, rejected, &replayRetries);
                    }
                    if (link->authorized)
                        ++eligible;
                    if (frameBytes) {
                        NDIS_STATUS status = link->datapath->receive(link->context,
                            resources->stationRxFrame, frameBytes);
                        if (handshake) {
                            ++copied;
                            NcmTraceWdi(NcmTraceTalReceiveIndicate, (ULONG)status, frameBytes);
                        } else if (link->authorized) {
                            if (resources->stationRxFrame[1] & 0x08)
                                ++acceptedRetries;
                            ++attempted;
                            if (status == NDIS_STATUS_SUCCESS)
                                ++queued;
                        }
                        RtlSecureZeroMemory(resources->stationRxFrame, frameBytes);
                    }
                }
                RtlSecureZeroMemory(buffer, record->bytes);
                if (NcmRxRefillRepost(refill, (ULONG)slot, record, &refillRing[refill->head]))
                    return STATUS_DEVICE_DATA_ERROR;
            }
            ++sampled;
            if (link->rxSkipWords[ring])
                link->rxSkipWords[ring] -= NcmReoDestinationWords;
            cursor = (cursor + NcmReoDestinationWords) % snapshot.words;
        }
        if (cursor != previous) {
            NTSTATUS status;
            if (InterlockedCompareExchange(resources->removed, 0, 0) ||
                KeReadStateEvent(&worker->stopEvent))
                return STATUS_CANCELLED;
            status = NcmReleaseReoEntries(resources, snapshot.tailRegister, previous, cursor);
            if (status != STATUS_SUCCESS)
                return status;
            resources->rxConsumer[ring] = cursor;
            KeMemoryBarrier();
            *head = refill->head * NcmRxRefillWords;
            if (eligible > eligibleBefore) {
                // Per-ring counts fit in 16 bits because a pass visits at most 64 entries.
                ULONG replays = rejected[NcmStationRxRejectReplay] - replayBefore;
                NcmTraceWdi(NcmTraceStationRxRing, ring,
                            (replays << 16) | (eligible - eligibleBefore));
            }
        }
    }
    if (sampled) {
        if (link->authorized) {
            link->datapath->flushReceive(link->context);
            worker->datapathActiveUntil = KeQueryInterruptTime() + 20ULL * 10000;
        }
        NcmTraceWdi(NcmTraceReoReceive, valid, sampled);
        NcmTraceWdi(NcmTraceReoEapol, eapol, valid);
        NcmTraceWdi(NcmTraceWdiEapol, copied, eapol);
    }
    if (replayRetries || acceptedRetries)
        NcmTraceWdi(NcmTraceStationRxRetry, replayRetries, acceptedRetries);
    if (attempted)
        NcmTraceWdi(NcmTraceStationRxSubmit, attempted, queued);
    if (eligible)
        NcmTraceWdi(NcmTraceStationRxValidate, eligible, attempted);
    for (reason = 0; reason < NcmStationRxRejectCount; ++reason)
        if (rejected[reason])
            NcmTraceWdi(NcmTraceStationRxDiscard, reason, rejected[reason]);
    if (refillRefreshes)
        NcmTraceWdi(NcmTraceStationRxRefill, refillRefreshes, refillRecovered);
    if (processed)
        *processed = sampled;
    return STATUS_SUCCESS;
}

// Only a matching WBM release returns this staging buffer to the worker.
static NTSTATUS NcmSendStationFrame(NcmIpcrDiagnosticWorker *worker, ULONG peerId,
                                    const UCHAR *packet, ULONG bytes, BOOLEAN protectedFrame,
                                    BOOLEAN ethernet, BOOLEAN rawExtended, ULONG tid,
                                    NcmStationEapolTx *tx)
{
    enum { RingWords = NcmDpStationTxRingEntries * NcmDpTxWords, FrameOffset = 0x10e000,
           ExtOffset = 0x10f000, TclOffset = 0x58000, TclRemote = 0x59000,
           WbmOffset = 0, WbmRemote = 0x1000,
           BankRegister = 0x00a4408c, BankOpenCipher = 7 << 3,
           BankCcmpCipher = 6 << 3, BankNative = 1 << 1, BankEthernet = 2 << 1,
           BankIndexLookup = 1 << 9,
           BankStation = (1 << 11) | (1 << 14) };
    NcmBootResources *resources = worker->resources;
    NcmMhiContexts *contexts = &resources->contexts;
    NcmDpRingLocation tcl, wbm;
    const volatile ULONG *sourceTail, *destinationHead, *completion;
    PUCHAR mmio = resources->window.map, frame;
    ULONGLONG sptOffset, token, started;
    uint64_t *spt;
    uint32_t descriptor[NcmDpTxWords], result[NcmDpTxWords], kind, reason, completedPeer;
    ULONG oldWindow, window, bank, bankId = NcmDpStationTxBanks, value;
    ULONG cookie, txNext, rxNext, i;
    ULONG bankConfig = BankStation | (resources->stationPeer.hasAst ? BankIndexLookup : 0) |
                       (ethernet ? BankEthernet : BankNative) |
                       (protectedFrame ? BankCcmpCipher : BankOpenCipher);
    ULONG frameBytes = packet && bytes >= 26 && packet[0] == 0x88 ? bytes - 2 : bytes;
    uint32_t *extension = NULL;
    NTSTATUS status;

    C_ASSERT(FrameOffset + NcmDpStationTxMaxBytes <= 0x110000);
    tx->inFlight = FALSE;
    tx->firmwareDiscard = FALSE;
    if (!packet || bytes < 24 || bytes > NcmDpStationTxMaxBytes ||
        (ethernet && (protectedFrame || rawExtended || !NcmDot11IsWpa2FinalEapol(packet, bytes))) ||
        (rawExtended && (protectedFrame || ethernet ||
                         !NcmDot11IsWpa2FinalEapol(packet, bytes))))
        return STATUS_INVALID_PARAMETER;
    if (ethernet)
        frameBytes = bytes - NcmEapolEthernetHeaderDelta;
    C_ASSERT(ExtOffset + NcmDpStationTxExtBytes <= 0x110000);
    if (InterlockedCompareExchange(resources->removed, 0, 0) || KeReadStateEvent(&worker->stopEvent))
        return STATUS_CANCELLED;
    if (worker->wire->cmemSptAddressLow < contexts->dpDevice ||
        !contexts->dpArena || !contexts->arena || !contexts->dpExtraArena ||
        contexts->dpExtraBytes < ExtOffset + NcmDpStationTxExtBytes ||
        NcmDpLocateRing(&tcl, NcmDpTclData, 0) || NcmDpLocateRing(&wbm, NcmDpTxCompletion, 0))
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    sptOffset = worker->wire->cmemSptAddressLow - contexts->dpDevice;
    if (sptOffset > contexts->dpBytes || contexts->dpBytes - sptOffset < 4096 ||
        resources->stationTxSequence >= UINT64_C(0xffffffffff))
        return STATUS_INSUFFICIENT_RESOURCES;
    cookie = (ULONG)(resources->stationTxSequence % 511) + 1;
    token = UINT64_C(0x4e434d0000000000) | (resources->stationTxSequence + 1);
    spt = (uint64_t *)(contexts->dpArena + (SIZE_T)sptOffset);
    txNext = (resources->stationTxProducer + NcmDpTxWords) % RingWords;
    rxNext = (resources->stationTxConsumer + NcmDpTxWords) % RingWords;
    sourceTail = (const volatile ULONG *)(contexts->arena + TclRemote);
    destinationHead = (const volatile ULONG *)(contexts->dpArena + WbmRemote);
    completion = (const volatile ULONG *)(contexts->dpArena + WbmOffset) + resources->stationTxConsumer;
    if (!mmio || resources->window.mapped < NcmBarMapLimit)
        return STATUS_BUFFER_TOO_SMALL;
    oldWindow = READ_REGISTER_ULONG((PULONG)(mmio + 0x310c));
    if (oldWindow == MAXULONG)
        return STATUS_DEVICE_NOT_CONNECTED;
    window = (oldWindow & ~0x3fu) | 0x40000014u;
    WRITE_REGISTER_ULONG((PULONG)(mmio + 0x310c), window);
    status = STATUS_DEVICE_CONFIGURATION_ERROR;
    if (READ_REGISTER_ULONG((PULONG)(mmio + 0x310c)) != window)
        goto restore;
    NcmTraceWdi(NcmTraceStationTxCursors, *sourceTail, *destinationHead);
    if (*sourceTail != resources->stationTxProducer || *destinationHead != resources->stationTxConsumer ||
        spt[cookie]) {
        NcmTraceWdi(NcmTraceStationTxPrepare, (ULONG)status, spt[cookie] ? 2 : 1);
        goto restore;
    }
    bank = 0x80000 + (BankRegister & 0x7ffff);
    for (i = 0; i < NcmDpStationTxBanks; ++i) {
        value = READ_REGISTER_ULONG((PULONG)(mmio + bank + 4 * i));
        NcmTraceWdi(NcmTraceStationTxBank, value, i);
        if (value == bankConfig) {
            bankId = i;
            break;
        }
        if ((!value || value == BankOpenCipher) && bankId == NcmDpStationTxBanks)
            bankId = i;
    }
    if (bankId == NcmDpStationTxBanks) {
        NcmTraceWdi(NcmTraceStationTxPrepare, (ULONG)status, 3);
        goto restore;
    }
    if (rawExtended) {
        extension = (uint32_t *)(contexts->dpExtraArena + ExtOffset);
        if (NcmDpBuildStationTxExtData(extension, contexts->dpExtraDevice + FrameOffset,
                                       frameBytes) ||
            NcmDpBuildStationTxExt(descriptor, contexts->dpExtraDevice + ExtOffset,
                                   cookie, worker->wire->vdevPdevId, bankId, tid,
                                   resources->stationPeer.astIndex, resources->stationPeer.astHash)) {
            status = STATUS_INVALID_PARAMETER;
            goto restore;
        }
        NcmTraceWdi(NcmTraceStationTxPrepare, (ULONG)STATUS_SUCCESS, 7);
    } else if (NcmDpBuildStationTx(descriptor, contexts->dpExtraDevice + FrameOffset,
                                   cookie, frameBytes, worker->wire->vdevPdevId, bankId, tid,
                                   resources->stationPeer.astIndex, resources->stationPeer.astHash)) {
        status = STATUS_INVALID_PARAMETER;
        goto restore;
    }
    WRITE_REGISTER_ULONG((PULONG)(mmio + bank + 4 * bankId), bankConfig);
    value = READ_REGISTER_ULONG((PULONG)(mmio + bank + 4 * bankId));
    NcmTraceWdi(NcmTraceStationTxBank, value, bankId);
    if (value != bankConfig) {
        NcmTraceWdi(NcmTraceStationTxPrepare, (ULONG)status, 4);
        goto restore;
    }
    frame = contexts->dpExtraArena + FrameOffset;
    if (InterlockedCompareExchange(resources->removed, 0, 0) ||
        KeReadStateEvent(&worker->stopEvent) ||
        (worker->stopFlag && InterlockedCompareExchange(worker->stopFlag, 0, 0))) {
        status = STATUS_CANCELLED;
        goto restore;
    }
    if (ethernet) {
        if (NcmDot11CopyFinalEapolEthernet(frame, NcmDpStationTxMaxBytes, packet, bytes,
                                            worker->link.bssid, worker->stationMac) != frameBytes) {
            status = STATUS_INVALID_PARAMETER;
            goto restore;
        }
    } else if (rawExtended) {
        RtlCopyMemory(frame, packet, frameBytes);
    } else if (frameBytes != bytes) {
        RtlCopyMemory(frame, packet, 24);
        RtlCopyMemory(frame + 24, packet + 26, bytes - 26);
        frame[0] = 0x08;
    } else {
        RtlCopyMemory(frame, packet, bytes);
    }
    if (protectedFrame)
        frame[1] |= 0x40;
    spt[cookie] = token;
    ++resources->stationTxSequence;
    RtlCopyMemory(contexts->arena + TclOffset + resources->stationTxProducer * sizeof(ULONG),
                  descriptor, sizeof(descriptor));
    KeMemoryBarrier();
    tx->inFlight = TRUE;
    WRITE_REGISTER_ULONG((PULONG)(mmio + 0x80000 + (tcl.r2 & 0x7ffff)), txNext);
    started = KeQueryInterruptTime();
    status = STATUS_IO_TIMEOUT;
    do {
        ULONG tail = *sourceTail, head = *destinationHead;
        KeMemoryBarrier();
        if (InterlockedCompareExchange(resources->removed, 0, 0) ||
            KeReadStateEvent(&worker->stopEvent) ||
            (worker->stopFlag && InterlockedCompareExchange(worker->stopFlag, 0, 0))) {
            status = STATUS_CANCELLED;
            goto restore;
        }
        if ((tail != resources->stationTxProducer && tail != txNext) ||
            (head != resources->stationTxConsumer && head != rxNext)) {
            status = STATUS_DEVICE_DATA_ERROR;
            goto restore;
        }
        if (tail == txNext && head == rxNext) {
            for (i = 0; i < NcmDpTxWords; ++i)
                result[i] = completion[i];
            if (NcmDpReadStationTxCompletion(result, cookie, token, &kind, &reason, &completedPeer)) {
                status = STATUS_DEVICE_DATA_ERROR;
                goto restore;
            }
            NcmTraceWdi(NcmTraceStationTxRelease, kind, reason);
            WRITE_REGISTER_ULONG((PULONG)(mmio + 0x80000 + (wbm.r2 & 0x7ffff) + 4), rxNext);
            resources->stationTxProducer = txNext;
            resources->stationTxConsumer = rxNext;
            RtlSecureZeroMemory(frame, frameBytes);
            if (extension)
                RtlSecureZeroMemory(extension, NcmDpStationTxExtBytes);
            spt[cookie] = 0;
            tx->inFlight = FALSE;
            tx->firmwareDiscard = kind == 3 && reason == 1;
            // HTT firmware OK is also an acknowledged transmit. The peer
            // field is meaningful under the TQM layout, not HTT firmware.
            status = (reason == 0 && (kind == 3 || (kind == 0 && completedPeer == peerId)))
                ? STATUS_SUCCESS : STATUS_NETWORK_UNREACHABLE;
            break;
        }
        if (protectedFrame) {
            ULONG processed = 0;
            // RX uses the same BAR window and restores the selected page.
            // Leave the TX descriptor owned by the device until WBM returns it.
            NTSTATUS receive = NcmBootResourcesServiceCe1(resources, worker->stopFlag,
                                                          worker->wire, NULL);
            if (receive == STATUS_SUCCESS)
                receive = NcmServiceStationReceive(worker, &processed);
            if (receive != STATUS_SUCCESS) {
                status = receive;
                goto restore;
            }
            if (processed)
                continue;
            if (NcmWaitStationDatapath(worker, -1000, FALSE) == STATUS_SUCCESS) {
                status = STATUS_CANCELLED;
                goto restore;
            }
        } else {
            NcmDelayMs(1);
        }
    } while (KeQueryInterruptTime() - started < 500ULL * 10000);

restore:
    if (extension && !tx->inFlight)
        RtlSecureZeroMemory(extension, NcmDpStationTxExtBytes);
    if (!InterlockedCompareExchange(resources->removed, 0, 0)) {
        WRITE_REGISTER_ULONG((PULONG)(mmio + 0x310c), oldWindow);
        if (READ_REGISTER_ULONG((PULONG)(mmio + 0x310c)) != oldWindow)
            status = STATUS_DEVICE_CONFIGURATION_ERROR;
    }
    return status;
}

enum { NcmTxBatchOffset = 0x121000, NcmTxBatchStride = 0x1000,
       NcmTxBatchArenaBytes = NcmTxBatchOffset + NcmDpStationTxSlots * NcmTxBatchStride };

typedef struct {
    uint32_t descriptor[NcmDpTxWords];
    uint64_t token;
    ULONG cookie, bytes, request;
} NcmTxBatchEntry;

static VOID NcmSendProtectedBatch(PVOID context, NcmDpStationTxFrame *frames, ULONG count)
{
    enum { TclOffset = 0x58000, TclRemote = 0x59000, WbmRemote = 0x1000,
           RingWords = NcmDpStationTxRingEntries * NcmDpTxWords,
           BankBase = 0x80000 + (0x00a4408c & 0x7ffff), OpenBank = 7 << 3,
           NativeCcmpStation = (1 << 1) | (6 << 3) | (1 << 11) | (1 << 14) };
    NcmStationEapolTx *tx = context;
    NcmIpcrDiagnosticWorker *worker = tx->worker;
    NcmBootResources *resources = worker->resources;
    NcmMhiContexts *contexts = &resources->contexts;
    NcmTxBatchEntry entries[NcmDpStationTxSlots] = {0};
    NcmDpRingLocation tcl, wbm;
    PUCHAR mmio = resources->window.map, batch;
    const volatile ULONG *tail, *head;
    uint64_t *spt, sptOffset, deadline;
    ULONG original, selected, bank = NcmDpStationTxBanks, i, n = 0, remaining;
    BOOLEAN retriedAfterRx = FALSE, polled = FALSE;
    ULONGLONG publishedAt, firstObserved = 0, qpc;
    ULONG producer = resources->stationTxProducer, consumer = resources->stationTxConsumer;
    ULONG config = NativeCcmpStation | (resources->stationPeer.hasAst ? 1u << 9 : 0);
    NTSTATUS status = STATUS_DEVICE_CONFIGURATION_ERROR;

    C_ASSERT(NcmDpStationTxMaxBytes <= NcmTxBatchStride);
    C_ASSERT(NcmDpStationTxSlots < NcmDpStationTxRingEntries);
    C_ASSERT(NcmDpStationTxSlots < NcmDpStationTxCookieCount);
    if (!worker->link.authorized || !(worker->link.installedKeys & 1) ||
        resources->stationPeer.unmapped || count < 2 || count > NcmDpStationTxSlots ||
        !contexts->arena || !contexts->dpArena || !contexts->dpExtraArena ||
        contexts->dpExtraBytes < NcmTxBatchArenaBytes ||
        worker->wire->cmemSptAddressLow < contexts->dpDevice ||
        !mmio || resources->window.mapped < NcmBarMapLimit ||
        InterlockedCompareExchange(resources->removed, 0, 0) ||
        KeReadStateEvent(&worker->stopEvent) ||
        NcmDpLocateRing(&tcl, NcmDpTclData, 0) || NcmDpLocateRing(&wbm, NcmDpTxCompletion, 0))
        return;
    sptOffset = worker->wire->cmemSptAddressLow - contexts->dpDevice;
    if (sptOffset > contexts->dpBytes || contexts->dpBytes - sptOffset < 4096 ||
        resources->stationTxSequence > UINT64_C(0xffffffffff) - count)
        return;
    spt = (uint64_t *)(contexts->dpArena + (SIZE_T)sptOffset);
    tail = (const volatile ULONG *)(contexts->arena + TclRemote);
    head = (const volatile ULONG *)(contexts->dpArena + WbmRemote);
    if (NcmDpStationTxDistance(producer, *tail, 0) ||
        NcmDpStationTxDistance(consumer, *head, 0))
        return;

    original = READ_REGISTER_ULONG((PULONG)(mmio + 0x310c));
    if (original == MAXULONG)
        return;
    selected = (original & ~0x3fu) | 0x40000014u;
    WRITE_REGISTER_ULONG((PULONG)(mmio + 0x310c), selected);
    if (READ_REGISTER_ULONG((PULONG)(mmio + 0x310c)) != selected)
        goto restore;
    for (i = 0; i < NcmDpStationTxBanks; ++i) {
        ULONG value = READ_REGISTER_ULONG((PULONG)(mmio + BankBase + 4 * i));
        if (value == config) {
            bank = i;
            break;
        }
        if ((!value || value == OpenBank) && bank == NcmDpStationTxBanks)
            bank = i;
    }
    if (bank == NcmDpStationTxBanks)
        goto restore;
    WRITE_REGISTER_ULONG((PULONG)(mmio + BankBase + 4 * bank), config);
    if (READ_REGISTER_ULONG((PULONG)(mmio + BankBase + 4 * bank)) != config)
        goto restore;

    batch = contexts->dpExtraArena + NcmTxBatchOffset;
    for (i = 0; i < count; ++i) {
        const UCHAR *packet = frames[i].frame;
        ULONG bytes = frames[i].bytes;
        int tid;
        ULONGLONG sequence = resources->stationTxSequence + n;
        NcmTxBatchEntry *entry = &entries[n];
        PUCHAR frame = batch + n * NcmTxBatchStride;
        if (frames[i].exemption != WDI_EXEMPT_NO_EXEMPTION || bytes > NcmDpStationTxMaxBytes)
            continue;
        tid = NcmDot11StationDataTid(packet, bytes, worker->link.bssid, worker->stationMac);
        if (tid < 0)
            continue;
        entry->cookie = (ULONG)(sequence % NcmDpStationTxCookieCount) + 1;
        entry->token = UINT64_C(0x4e434d0000000000) | (sequence + 1);
        entry->bytes = packet[0] == 0x88 ? bytes - 2 : bytes;
        entry->request = i;
        if (spt[entry->cookie] ||
            NcmDpBuildStationTx(entry->descriptor, contexts->dpExtraDevice +
                                NcmTxBatchOffset + n * NcmTxBatchStride, entry->cookie,
                                entry->bytes, worker->wire->vdevPdevId, bank, (ULONG)tid,
                                resources->stationPeer.astIndex, resources->stationPeer.astHash))
            goto cancelUnpublished;
        if (entry->bytes != bytes) {
            RtlCopyMemory(frame, packet, 24);
            RtlCopyMemory(frame + 24, packet + 26, bytes - 26);
            frame[0] = 0x08;
        } else {
            RtlCopyMemory(frame, packet, bytes);
        }
        frame[1] |= 0x40;
        ++n;
    }
    if (!n)
        goto restore;
    if (InterlockedCompareExchange(resources->removed, 0, 0) ||
        KeReadStateEvent(&worker->stopEvent) ||
        (worker->stopFlag && InterlockedCompareExchange(worker->stopFlag, 0, 0)))
        goto cancelUnpublished;
    for (i = 0; i < n; ++i) {
        spt[entries[i].cookie] = entries[i].token;
        RtlCopyMemory(contexts->arena + TclOffset + producer * sizeof(ULONG),
                      entries[i].descriptor, sizeof(entries[i].descriptor));
        producer = (producer + NcmDpTxWords) % RingWords;
    }
    resources->stationTxSequence += n;
    KeMemoryBarrier();
    tx->inFlight = TRUE;
    publishedAt = KeQueryInterruptTimePrecise(&qpc);
    WRITE_REGISTER_ULONG((PULONG)(mmio + 0x80000 + (tcl.r2 & 0x7ffff)), producer);
    remaining = n;
    deadline = KeQueryInterruptTime() + 500ULL * 10000;
    do {
        ULONG source = *tail, destination = *head, received = 0;
        int available;
        KeMemoryBarrier();
        if (InterlockedCompareExchange(resources->removed, 0, 0) ||
            KeReadStateEvent(&worker->stopEvent) ||
            (worker->stopFlag && InterlockedCompareExchange(worker->stopFlag, 0, 0))) {
            status = STATUS_CANCELLED;
            break;
        }
        available = NcmDpStationTxDistance(consumer, destination, remaining);
        if (available < 0 || NcmDpStationTxDistance(resources->stationTxProducer, source, n) < 0) {
            status = STATUS_DEVICE_DATA_ERROR;
            break;
        }
        // Ensure TCL has consumed this batch before allowing any slot reuse.
        if (source == producer) {
            ULONG drainedFrom = consumer;
            if (available > 0 && remaining == n)
                firstObserved = KeQueryInterruptTimePrecise(&qpc);
            while (available-- > 0) {
                const volatile ULONG *completion = (const volatile ULONG *)contexts->dpArena + consumer;
                uint32_t result[NcmDpTxWords], kind = 0, reason = 0, peer = 0;
                ULONG word;
                int index;
                for (word = 0; word < NcmDpTxWords; ++word)
                    result[word] = completion[word];
                index = NcmDpStationTxBatchIndex(result, entries[0].cookie, entries[0].token, n);
                if (index < 0 || !entries[index].bytes ||
                    NcmDpReadStationTxCompletion(result, entries[index].cookie, entries[index].token,
                                                 &kind, &reason, &peer)) {
                    status = STATUS_DEVICE_DATA_ERROR;
                    break;
                }
                i = (ULONG)index;
                frames[entries[i].request].status = reason == 0 && (kind == 3 || peer == tx->peerId)
                    ? NDIS_STATUS_SUCCESS : NDIS_STATUS_FAILURE;
                RtlSecureZeroMemory(batch + i * NcmTxBatchStride, entries[i].bytes);
                spt[entries[i].cookie] = 0;
                entries[i].bytes = 0;
                --remaining;
                consumer = (consumer + NcmDpTxWords) % RingWords;
            }
            if (consumer != drainedFrom)
                WRITE_REGISTER_ULONG((PULONG)(mmio + 0x80000 + (wbm.r2 & 0x7ffff) + 4), consumer);
            if (status == STATUS_DEVICE_DATA_ERROR)
                goto restore;
        }
        if (!remaining) {
            ULONGLONG drainedAt = KeQueryInterruptTimePrecise(&qpc);
            // Host observations include polling delays and the TCL consumption gate.
            NcmTraceWdi(NcmTraceStationTxDrain,
                        (ULONG)((firstObserved - publishedAt) / 10),
                        (ULONG)((drainedAt - firstObserved) / 10));
            resources->stationTxProducer = producer;
            resources->stationTxConsumer = consumer;
            tx->inFlight = FALSE;
            status = STATUS_SUCCESS;
            break;
        }
        status = NcmBootResourcesServiceCe1(resources, worker->stopFlag, worker->wire, NULL);
        if (status == STATUS_SUCCESS)
            status = NcmServiceStationReceive(worker, &received);
        if (status != STATUS_SUCCESS)
            break;
        status = STATUS_IO_TIMEOUT;
        // Recheck completions once after a partial RX burst before sleeping.
        if (received && received < NcmStationRxBatch && !retriedAfterRx) {
            retriedAfterRx = TRUE;
            continue;
        }
        retriedAfterRx = FALSE;
        // Sample only DMA cursors. The normal loop validates every completion.
        if (!polled && remaining == NcmDpStationTxSlots && received < NcmStationRxBatch) {
            ULONGLONG now = KeQueryInterruptTimePrecise(&qpc);
            ULONG budget = NcmDpStationTxPollBudget(remaining, now - publishedAt);
            if (budget) {
                ULONG spins = 0;
                polled = TRUE;
                while (++spins <= 4096 && !KeReadStateEvent(&worker->stopEvent) &&
                       !InterlockedCompareExchange(resources->removed, 0, 0) &&
                       (!worker->stopFlag || !InterlockedCompareExchange(worker->stopFlag, 0, 0)) &&
                       (*head == consumer || *tail != producer) &&
                       KeQueryInterruptTimePrecise(&qpc) - now < budget)
                    YieldProcessor();
                continue;
            }
        }
        if (received < NcmStationRxBatch &&
            NcmWaitStationDatapath(worker, -1000, FALSE) == STATUS_SUCCESS) {
            status = STATUS_CANCELLED;
            break;
        }
    } while (KeQueryInterruptTime() < deadline);
    for (i = 0; i < count; ++i)
        if (frames[i].status == NDIS_STATUS_SUCCESS)
            worker->link.datapath->record(worker->link.context, NcmStationTxCompleted);
    worker->datapathActiveUntil = KeQueryInterruptTime() + 20ULL * 10000;
    goto restore;

cancelUnpublished:
    for (i = 0; i < n; ++i)
        RtlSecureZeroMemory(batch + i * NcmTxBatchStride, entries[i].bytes);
restore:
    if (!InterlockedCompareExchange(resources->removed, 0, 0)) {
        WRITE_REGISTER_ULONG((PULONG)(mmio + 0x310c), original);
        if (READ_REGISTER_ULONG((PULONG)(mmio + 0x310c)) != original) {
            tx->inFlight = TRUE; // Stop the worker even if only BAR state is uncertain.
            status = STATUS_DEVICE_CONFIGURATION_ERROR;
        }
    }
    tx->status = status;
}

static BOOLEAN NcmMatchRuntimeEcho(PVOID context, const UCHAR *frame, ULONG bytes, UCHAR endpoint)
{
    return NcmWmiMatchEcho(frame, bytes, endpoint, *(const uint32_t *)context) == 0;
}

static NTSTATUS NcmAuthorizeStationPeer(NcmIpcrDiagnosticWorker *worker)
{
    uint32_t command[NcmPeerAuthorizeWords], echo[NcmWmiEchoWords];
    uint32_t token = 0x8650a100u ^ worker->connectionSequence;
    NcmWmiRuntimeReply reply = {0};
    NTSTATUS status;
    if (NcmWmiBuildPeerAuthorize(command, RTL_NUMBER_OF(command), 0, worker->link.bssid))
        return STATUS_INVALID_PARAMETER;
    status = NcmWmiRuntimeCommand(worker->resources, worker->stopFlag, worker, worker->dump,
                                   worker->wire, 0x6004, command, RTL_NUMBER_OF(command), NULL);
    if (status != STATUS_SUCCESS)
        return status;
    if (worker->resources->stationPeer.unmapped)
        return STATUS_NETWORK_UNREACHABLE;
    // CE consumption releases the staging memory. An echo on this endpoint
    // additionally verifies that the firmware WMI handler is responding.
    NcmWmiBuildEcho(echo, token);
    reply.match = NcmMatchRuntimeEcho;
    reply.context = &token;
    return NcmWmiRuntimeCommand(worker->resources, worker->stopFlag, worker, worker->dump,
                                 worker->wire, 0x1d001, echo, RTL_NUMBER_OF(echo), &reply);
}

static NDIS_STATUS NcmSendHostStationFrame(PVOID context, const UCHAR *packet, ULONG bytes, ULONG exemption)
{
    NcmStationEapolTx *tx = context;
    NcmIpcrDiagnosticWorker *worker = tx->worker;
    BOOLEAN final = FALSE, protectedFrame = worker->link.authorized;
    int tid = 0;
    NTSTATUS sendStatus;
    if (worker->resources->stationPeer.unmapped)
        return NDIS_STATUS_ADAPTER_NOT_READY;
    if (protectedFrame && (worker->link.installedKeys & 1))
        tid = NcmDot11StationDataTid(packet, bytes, worker->link.bssid, worker->stationMac);
    else if (!protectedFrame && NcmDot11IsStationEapol(packet, bytes, worker->link.bssid, worker->stationMac))
        final = NcmDot11IsWpa2FinalEapol(packet, bytes) != 0;
    else
        tid = -1;
    if (tid < 0) {
        NcmTraceWdi(NcmTraceTalSend, (ULONG)NDIS_STATUS_INVALID_DATA, bytes);
        return NDIS_STATUS_INVALID_DATA;
    }
    if (final) {
        NcmTraceWdi(NcmTraceStationTxPrepare, exemption, 10);
        NcmTraceWdi(NcmTraceStationTxPrepare,
                    (worker->link.installedKeys & 1u ? 1u : 0u) |
                    (worker->link.installedKeys & 0x1eu ? 2u : 0u), 11);
    }
    // This station uses Native Wi-Fi encapsulation. The RAW workaround
    // in ath12k applies to unencrypted EAPOL on an Ethernet-mode vdev.
    if (final && exemption != WDI_EXEMPT_ALWAYS)
        return NDIS_STATUS_NOT_SUPPORTED;
    sendStatus = NcmSendStationFrame(worker, tx->peerId, packet, bytes, protectedFrame,
                                      FALSE, FALSE, (ULONG)tid, tx);
    if (protectedFrame)
        worker->datapathActiveUntil = KeQueryInterruptTime() + 20ULL * 10000;
    tx->status = sendStatus;
    tx->finalDiscarded = final && sendStatus == STATUS_NETWORK_UNREACHABLE &&
                         tx->firmwareDiscard;
    NcmTraceWdi(NcmTraceTalSend, (ULONG)sendStatus, bytes);
    if (sendStatus == STATUS_SUCCESS)
        worker->link.datapath->record(worker->link.context, NcmStationTxCompleted);
    if (sendStatus == STATUS_SUCCESS && final)
        worker->link.finalResponseSent = TRUE;
    return (NDIS_STATUS)sendStatus;
}

static NTSTATUS NcmCloseFirmwareLink(NcmIpcrDiagnosticWorker *worker, const UCHAR bssid[6],
                                      ULONG peerId, BOOLEAN started, BOOLEAN up)
{
    const uint32_t down[] = {0x005e0004, 0};
    const uint32_t stop[] = {0x005d0004, 0};
    uint32_t remove[NcmPeerDeleteWords];
    NcmWmiRuntimeReply stopReply = {0x5002, 0x00290004, 0};
    NcmWmiRuntimeReply removeReply = {0};
    NcmHttPeerWatch unmap = {0};
    NTSTATUS status;
    if (NcmWmiBuildPeerDelete(remove, RTL_NUMBER_OF(remove), bssid))
        return STATUS_INVALID_PARAMETER;
    unmap.id = peerId;
    removeReply.match = NcmMatchStationPeerDelete;
    removeReply.context = (PVOID)bssid;
    removeReply.peerWatch = &unmap;
    if (up) {
        status = NcmWmiRuntimeCommand(worker->resources, worker->stopFlag, worker,
                                      worker->dump, worker->wire, 0x5007, down,
                                      RTL_NUMBER_OF(down), NULL);
        NcmTraceWdi(NcmTraceStationCleanup, (ULONG)status, 0x5007);
        if (status != STATUS_SUCCESS)
            return status;
    }
    if (started) {
        status = NcmWmiRuntimeCommand(worker->resources, worker->stopFlag, worker,
                                      worker->dump, worker->wire, 0x5006, stop,
                                      RTL_NUMBER_OF(stop), &stopReply);
        NcmTraceWdi(NcmTraceStationCleanup, (ULONG)status, 0x5006);
        if (status != STATUS_SUCCESS)
            return status;
    }
    unmap.confirmed = worker->resources->stationPeer.unmapped && worker->resources->stationPeer.id == peerId;
    status = NcmWmiRuntimeCommand(worker->resources, worker->stopFlag, worker,
                                  worker->dump, worker->wire, 0x6002, remove,
                                  RTL_NUMBER_OF(remove), &removeReply);
    NcmTraceWdi(NcmTraceStationCleanup, (ULONG)status, 0x6002);
    return status;
}

static NTSTATUS NcmCloseStationLink(NcmIpcrDiagnosticWorker *worker, ULONG reason,
                                    BOOLEAN firmwareCanStop)
{
    NcmStationLink *link = &worker->link;
    NDIS_STATUS peerStatus;
    NTSTATUS status = STATUS_SUCCESS;
    if (!link->datapath)
        return STATUS_SUCCESS;
    peerStatus = link->datapath->stop(link->context);
    NcmTraceWdi(NcmTraceTalPeerStop, (ULONG)peerStatus, 0);
    if (firmwareCanStop)
        status = NcmCloseFirmwareLink(worker, link->bssid, link->peerId, TRUE, TRUE);
    link->datapath->disconnected(link->context, link->bssid, reason);
    RtlSecureZeroMemory(link, sizeof(*link));
    RtlZeroMemory(&worker->resources->stationPeer, sizeof(worker->resources->stationPeer));
    NcmTraceWdi(NcmTraceStationLinkClosed, (ULONG)status, reason);
    if (status == STATUS_SUCCESS && firmwareCanStop && peerStatus != NDIS_STATUS_SUCCESS &&
        peerStatus != NDIS_STATUS_PENDING)
        status = STATUS_DEVICE_NOT_READY;
    return status;
}

static NTSTATUS NcmMaintainStationLink(NcmIpcrDiagnosticWorker *worker)
{
    NcmStationLink *link = &worker->link;
    NcmStationEapolTx tx = {0};
    ULONGLONG sequence = worker->resources->stationTxSequence;
    ULONGLONG started = 0, qpc;
    NTSTATUS status;
    if (!link->datapath)
        return STATUS_SUCCESS;
    if (worker->resources->stationPeer.unmapped) {
        NcmTraceWdi(NcmTraceStationPeerLost, 0, 0);
        return NcmCloseStationLink(worker, NcmStationDisassociatedUnableToMaintain, TRUE);
    }
    if (!link->authorized && KeQueryInterruptTime() >= link->deadline)
        return NcmCloseStationLink(worker, NcmStationDisassociatedUnableToMaintain, TRUE);
    tx.worker = worker;
    tx.peerId = link->peerId;
    if (link->authorized)
        started = KeQueryInterruptTimePrecise(&qpc);
    if (!link->authorized || !link->datapath->serviceTxBatch(link->context, NcmSendProtectedBatch, &tx))
        link->datapath->serviceTx(link->context, NcmSendHostStationFrame, &tx);
    if (link->authorized && worker->resources->stationTxSequence != sequence) {
        ULONGLONG elapsedUs = (KeQueryInterruptTimePrecise(&qpc) - started) / 10;
        ULONG submitted = (ULONG)(worker->resources->stationTxSequence - sequence);
        NcmTraceWdi(NcmTraceStationTxService, (ULONG)min(elapsedUs, MAXULONG), submitted);
    }
    if (tx.inFlight) {
        (void)NcmCloseStationLink(worker, NcmStationDisassociatedUnableToMaintain, FALSE);
        return tx.status;
    }
    // A matching completion reclaimed the DMA buffer. The final response
    // was discarded, so the controlled port cannot open for this attempt.
    if (tx.finalDiscarded) {
        NcmCollectStationTxStats(worker, 1);
        return NcmCloseStationLink(worker, NcmStationDisassociatedUnableToMaintain, TRUE);
    }
    if (!link->authorized && link->finalResponseSent &&
        (link->installedKeys & 1u) && (link->installedKeys & 0x1eu)) {
        status = NcmAuthorizeStationPeer(worker);
        if (status == STATUS_SUCCESS && worker->resources->stationPeer.unmapped)
            status = STATUS_NETWORK_UNREACHABLE;
        NcmTraceWdi(NcmTraceStationAuthorize, (ULONG)status, 0);
        if (status != STATUS_SUCCESS) {
            (void)NcmCloseStationLink(worker, NcmStationDisassociatedUnableToMaintain, FALSE);
            return status;
        }
        link->authorized = TRUE;
        link->datapath->authorize(link->context);
    }
    return STATUS_SUCCESS;
}

typedef struct {
    const UCHAR *peer;
    ULONG index;
    ULONG flags;
    uint32_t status;
} NcmStationKeyReply;

static BOOLEAN NcmMatchStationKey(PVOID context, const UCHAR *frame, ULONG bytes, UCHAR endpoint)
{
    NcmStationKeyReply *key = context;
    return NcmWmiMatchCcmpKey(frame, bytes, endpoint, key->peer, key->index, key->flags, &key->status) == 0;
}

static VOID NcmIpcrWorkerCompleteKeys(NcmIpcrDiagnosticWorker *worker, NTSTATUS status)
{
    KIRQL irql;
    NcmWmiStationComplete complete;
    PVOID context;
    KeAcquireSpinLock(&worker->stationLock, &irql);
    complete = worker->stationKeysComplete;
    context = worker->stationKeysContext;
    worker->stationKeysComplete = NULL;
    worker->stationKeysContext = NULL;
    InterlockedExchange(&worker->stationKeysCancelled, 0);
    RtlSecureZeroMemory(&worker->stationKeys, sizeof(worker->stationKeys));
    KeReleaseSpinLock(&worker->stationLock, irql);
    if (complete)
        complete(context, status);
}

static NTSTATUS NcmIpcrWorkerServiceKeys(NcmIpcrDiagnosticWorker *worker)
{
    static const UCHAR broadcast[6] = {255, 255, 255, 255, 255, 255};
    NcmStationLink *link = &worker->link;
    KIRQL irql;
    ULONG i;
    BOOLEAN pending, remove, pairwiseRemoved = FALSE;
    NTSTATUS status = STATUS_SUCCESS, transport = STATUS_SUCCESS;

    KeAcquireSpinLock(&worker->stationLock, &irql);
    pending = worker->stationKeysComplete != NULL;
    remove = worker->stationKeys.remove != 0;
    KeReleaseSpinLock(&worker->stationLock, irql);
    if (!pending)
        return STATUS_SUCCESS;
    // Give the supplicant's pending response a chance to complete before
    // issuing the initial installs. Key OIDs still require firmware confirmation.
    if (link->datapath && !remove && !link->authorized && !link->finalResponseSent) {
        status = NcmMaintainStationLink(worker);
        if (status != STATUS_SUCCESS)
            return status;
    }
    if (!link->datapath) {
        NcmIpcrWorkerCompleteKeys(worker, remove ? STATUS_SUCCESS : STATUS_INVALID_DEVICE_STATE);
        return STATUS_SUCCESS;
    }
    for (i = 0; i < worker->stationKeys.count; ++i) {
        const NcmWdiCcmpKey *key = &worker->stationKeys.keys[i];
        if (key->hasPeer && RtlCompareMemory(key->peer, link->bssid, sizeof(link->bssid)) != sizeof(link->bssid) &&
            !(key->group && RtlCompareMemory(key->peer, broadcast, sizeof(broadcast)) == sizeof(broadcast))) {
            NcmIpcrWorkerCompleteKeys(worker, STATUS_INVALID_PARAMETER);
            return STATUS_SUCCESS;
        }
    }
    for (i = 0; i < worker->stationKeys.count; ++i) {
        const NcmWdiCcmpKey *key = &worker->stationKeys.keys[i];
        ULONG slot = key->group ? key->index + 1 : 0;
        uint32_t command[NcmInstallCcmpWords];
        ULONG words = remove ? NcmClearCcmpWords : NcmInstallCcmpWords;
        NcmStationKeyReply keyReply = {link->bssid, key->index, key->group, MAXULONG};
        NcmWmiRuntimeReply reply = {0};
        int built;

        if (InterlockedCompareExchange(&worker->stationKeysCancelled, 0, 0)) {
            status = STATUS_CANCELLED;
            break;
        }
        if (remove && !(link->installedKeys & (1u << slot)))
            continue;
        if (!remove && (link->installedKeys & (1u << slot)) &&
            RtlCompareMemory(link->keys[slot].material, key->material, NcmCcmpKeyBytes) == NcmCcmpKeyBytes) {
            if (link->keys[slot].receiveSequence == key->receiveSequence)
                continue; /* Repeated delivery must not reset the replay counter. */
            status = STATUS_INVALID_PARAMETER;
            break;
        }
        built = remove ? NcmWmiClearCcmpKey(command, words, link->bssid, key->index, key->group)
                       : NcmWmiBuildCcmpKey(command, words, link->bssid, key->index, key->group,
                                              key->receiveSequence, key->material);
        if (built) {
            status = STATUS_INVALID_PARAMETER;
            break;
        }
        reply.match = NcmMatchStationKey;
        reply.context = &keyReply;
        /* Record only the key class, never its contents or index. */
        NcmTraceWdi(NcmTraceStationTxPrepare, 0, key->group ? 9 : 8);
        transport = NcmWmiRuntimeCommand(worker->resources, worker->stopFlag, worker,
                                        worker->dump, worker->wire, 0x5009, command,
                                        words, &reply);
        RtlSecureZeroMemory(command, sizeof(command));
        NcmTraceWdi(NcmTraceStationKey, (ULONG)transport, keyReply.status);
        if (transport != STATUS_SUCCESS || keyReply.status) {
            status = transport == STATUS_SUCCESS ? STATUS_DEVICE_CONFIGURATION_ERROR : transport;
            break;
        }
        RtlZeroMemory(link->rxPacketNumber[slot], sizeof(link->rxPacketNumber[slot]));
        if (remove) {
            RtlSecureZeroMemory(&link->keys[slot], sizeof(link->keys[slot]));
            link->installedKeys &= ~(1u << slot);
            pairwiseRemoved = pairwiseRemoved || !slot;
        } else {
            link->keys[slot] = *key;
            link->installedKeys |= 1u << slot;
        }
    }
    if (InterlockedCompareExchange(&worker->stationKeysCancelled, 0, 0))
        status = STATUS_CANCELLED;
    NcmIpcrWorkerCompleteKeys(worker, status);
    if (transport == STATUS_SUCCESS && pairwiseRemoved)
        return NcmCloseStationLink(worker, NcmStationDisassociatedByHost, TRUE);
    return transport;
}

NTSTATUS NcmIpcrWorkerQueueKeys(NcmIpcrDiagnosticWorker *worker, const NcmWdiCcmpKeys *keys,
                               NcmWmiStationComplete complete, PVOID context)
{
    KIRQL irql;
    NTSTATUS status = STATUS_DEVICE_BUSY;
    if (!worker || !keys || !keys->count || keys->count > NcmWdiMaxCcmpKeys || !complete)
        return STATUS_INVALID_PARAMETER;
    KeAcquireSpinLock(&worker->stationLock, &irql);
    if (worker->stationStopped || KeReadStateEvent(&worker->stopEvent)) {
        status = STATUS_DEVICE_NOT_READY;
    } else if (!worker->stationKeysComplete) {
        worker->stationKeys = *keys;
        worker->stationKeysContext = context;
        worker->stationKeysComplete = complete;
        status = STATUS_SUCCESS;
    }
    KeReleaseSpinLock(&worker->stationLock, irql);
    return status;
}

VOID NcmIpcrWorkerCancelKeys(NcmIpcrDiagnosticWorker *worker)
{
    KIRQL irql;
    KeAcquireSpinLock(&worker->stationLock, &irql);
    if (worker->stationKeysComplete)
        InterlockedExchange(&worker->stationKeysCancelled, 1);
    KeReleaseSpinLock(&worker->stationLock, irql);
}

static NTSTATUS NcmAssociateStation(NcmIpcrDiagnosticWorker *worker)
{
    // WMI_VDEV_SET_PARAM_CMD for vdev 0: TX_ENCAP_TYPE = NATIVE_WIFI.
    const uint32_t nativeTx[] = {0x005f000c, 0, 0x30, 1};
    NcmBootResources *resources = worker->resources;
    NcmQmiWireEvidence *wire = worker->wire;
    NcmStationAttempt *attempt = worker->stationAttempt;
    NcmStationLink *link = &worker->link;
    const NcmWdiStationTarget *target = &worker->stationTarget;
    uint32_t create[NcmPeerCreateWords], start[NcmWmiVdevStartWords];
    uint32_t up[NcmVdevUpWords];
    uint32_t startStatus = MAXULONG;
    NcmHttPeerWatch map = {target->bssid};
    NcmWmiRuntimeReply createReply = {0};
    NcmWmiRuntimeReply startReply = {0};
    NcmDot11AssocRates rates = {0};
    ULONG initialRx[NcmReoDestinationRings], ring, rulesBytes;
    const UCHAR *rules = NcmStationRules(resources, wire, &rulesBytes);
    NTSTATUS status;

    attempt->stage = 1;
    attempt->dot11Status = MAXULONG;
    attempt->cleanupStatus = STATUS_DEVICE_NOT_READY;
    RtlZeroMemory(&resources->stationPeer, sizeof(resources->stationPeer));
    if (!resources->ce1ServiceReady ||
        NcmWmiBuildStaVdevStart(start, NcmWmiVdevStartWords,
                                 rules, rulesBytes,
                                 target->frequency, target->vht80.centerMhz,
                                 target->beaconInterval, 1, 2) ||
        NcmWmiBuildPeerCreate(create, RTL_NUMBER_OF(create), target->bssid)) {
        attempt->exchangeStatus = STATUS_NOT_SUPPORTED;
        attempt->cleanupStatus = STATUS_SUCCESS;
        return STATUS_NOT_SUPPORTED;
    }
    worker->stationHt20 = (target->allowedPhy & NcmWdiAllowHt) != 0;
    worker->stationHt20Sgi = 0;
    if (worker->stationHt20 && !target->vht80.centerMhz) {
        uint32_t pdev;
        if (NcmWmiFindSinglePdev(wire->wmiEvents[2], wire->wmiEventLengths[2],
                                 &pdev, &worker->stationHt20Sgi) || pdev != wire->vdevPdevId)
            worker->stationHt20Sgi = 0;
    }
    if (worker->stationHt20)
        start[33] = 5u | (1u << 11); /* MODE_11NG_HT20, ALLOW_HT */
    // Firmware startup uses requestor zero. This worker serializes commands.
    ++worker->connectionSequence;
    createReply.peerWatch = &map;
    startReply.match = NcmMatchVdevStart;
    startReply.context = &startStatus;

    status = NcmWmiRuntimeCommand(resources, worker->stopFlag, worker, worker->dump,
                                   wire, 0x5008, nativeTx, RTL_NUMBER_OF(nativeTx), NULL);
    if (status != STATUS_SUCCESS)
        goto failedTransport;

    status = NcmConfigureStationRxFilter(worker);
    if (status != STATUS_SUCCESS)
        goto failedTransport;
    NcmCollectStationTxStats(worker, 0);

    for (ring = 0; ring < NcmReoDestinationRings; ++ring) {
        NcmReoSnapshot snapshot;
        initialRx[ring] = NcmReadReoSnapshot(resources, ring, &snapshot)
            ? (snapshot.words + snapshot.producer - resources->rxConsumer[ring]) % snapshot.words : 0;
    }

    attempt->stage = 2;
    status = NcmWmiRuntimeCommand(resources, worker->stopFlag, worker, worker->dump,
                                   wire, 0x6001, create, RTL_NUMBER_OF(create), &createReply);
    if (status != STATUS_SUCCESS)
        goto failedTransport;
    attempt->stage = 3;
    status = NcmWmiRuntimeCommand(resources, worker->stopFlag, worker, worker->dump,
                                   wire, 0x5003, start, RTL_NUMBER_OF(start), &startReply);
    if (status != STATUS_SUCCESS)
        goto failedTransport;
    if (startStatus) {
        attempt->exchangeStatus = STATUS_DEVICE_CONFIGURATION_ERROR;
    } else {
        attempt->stage = 4;
        status = NcmExchangeManagement(worker, FALSE, attempt, NULL);
        if (status == STATUS_SUCCESS) {
            attempt->stage = 5;
            attempt->dot11Status = MAXULONG;
            status = NcmExchangeManagement(worker, TRUE, attempt, &rates);
            if (status == STATUS_SUCCESS &&
                ((!rates.htMcs && !(target->allowedPhy & NcmWdiAllowErp)) ||
                 (target->vht80.centerMhz && !rates.vhtPresent)))
                status = STATUS_NOT_SUPPORTED;
            if (status == STATUS_SUCCESS) {
                attempt->stage = 6;
                status = NcmConfirmStationPeer(worker, &rates, attempt->aid);
                if (status == STATUS_SUCCESS) {
                    attempt->stage = 7;
                    if (NcmWmiBuildVdevUp(up, RTL_NUMBER_OF(up), 0, attempt->aid,
                                           target->bssid))
                        status = STATUS_NOT_SUPPORTED;
                    else
                        status = NcmWmiRuntimeCommand(resources, worker->stopFlag, worker,
                                                       worker->dump, wire, 0x5005, up,
                                                       RTL_NUMBER_OF(up), NULL);
                    if (status == STATUS_SUCCESS)
                        attempt->stage = 8;
                }
            }
        }
        if (status != STATUS_SUCCESS && status != STATUS_CONNECTION_REFUSED &&
            status != STATUS_NOT_SUPPORTED && status != STATUS_NETWORK_UNREACHABLE)
            goto failedTransport;
        attempt->exchangeStatus = status;
        if (resources->stationPeer.unmapped) {
            attempt->exchangeStatus = STATUS_NETWORK_UNREACHABLE;
            NcmTraceWdi(NcmTraceStationPeerLost, 0, 0);
        } else if (attempt->stage == 8) {
            NcmWdiAssocFrames frames = {worker->stationAssocRequest, worker->stationAssocRequestBytes,
                                       worker->stationAssocResponse, worker->stationAssocResponseBytes,
                                       target->beacon, target->beaconBytes,
                                       target->vht80.centerMhz ? 8u :
                                       (worker->stationHt20 && rates.htMcs ? 7u : 6u)};
            NDIS_STATUS ready = worker->stationDatapath->start(worker->stationContext, target->bssid, &frames);
            NcmTraceWdi(NcmTraceTalPeerStart, (ULONG)ready, 0);
            if (ready == NDIS_STATUS_SUCCESS) {
                link->datapath = worker->stationDatapath;
                link->context = worker->stationContext;
                link->deadline = KeQueryInterruptTime() + 8000ULL * 10000;
                link->peerId = map.id;
                RtlCopyMemory(link->bssid, target->bssid, sizeof(link->bssid));
                RtlCopyMemory(link->rxSkipWords, initialRx, sizeof(link->rxSkipWords));
                attempt->cleanupStatus = STATUS_PENDING;
                return STATUS_SUCCESS;
            }
            attempt->exchangeStatus = (NTSTATUS)ready;
        }
    }
    status = NcmCloseFirmwareLink(worker, target->bssid, map.id, startStatus == 0, attempt->stage == 8);
    RtlZeroMemory(&resources->stationPeer, sizeof(resources->stationPeer));
    attempt->cleanupStatus = status;
    return status == STATUS_SUCCESS ? attempt->exchangeStatus : status;

failedTransport:
    attempt->exchangeStatus = status;
    return status;
}

NTSTATUS NcmIpcrWorkerQueueStation(NcmIpcrDiagnosticWorker *worker,
                                  NcmStationTask task, const UCHAR *mac,
                                  ULONG scanTimeMs, const NcmWdiStationTarget *target,
                                  NcmStationAttempt *attempt,
                                  const NcmWmiStationDatapath *datapath,
                                  NcmWmiStationComplete complete, PVOID context)
{
    KIRQL irql;
    NTSTATUS status = STATUS_DEVICE_BUSY;
    if (!worker || !complete || ((task == NcmStationCreate || task == NcmStationDisconnect) && !mac) ||
        (task == NcmStationScan && (!scanTimeMs || scanTimeMs > 5000)) ||
        (task == NcmStationConnect && (!target || !attempt || !datapath)))
        return STATUS_INVALID_PARAMETER;
    KeAcquireSpinLock(&worker->stationLock, &irql);
    if (worker->stationStopped || KeReadStateEvent(&worker->stopEvent))
        status = STATUS_DEVICE_NOT_READY;
    else if (!worker->stationComplete) {
        worker->stationTask = task;
        worker->scanTimeMs = scanTimeMs;
        if (task == NcmStationScan)
            InterlockedExchange(&worker->scanCancelRequested, 0);
        worker->stationMacPending = (task == NcmStationCreate || task == NcmStationReset) && mac;
        if (worker->stationMacPending)
            RtlCopyMemory(worker->stationPendingMac, mac, sizeof(worker->stationPendingMac));
        if (task == NcmStationConnect)
            worker->stationTarget = *target;
        if (task == NcmStationDisconnect)
            RtlCopyMemory(worker->stationDisconnectBssid, mac, sizeof(worker->stationDisconnectBssid));
        worker->stationAttempt = attempt;
        worker->stationContext = context;
        worker->stationComplete = complete;
        worker->stationDatapath = datapath;
        status = STATUS_SUCCESS;
    }
    KeReleaseSpinLock(&worker->stationLock, irql);
    return status;
}

VOID NcmIpcrWorkerAbortScan(NcmIpcrDiagnosticWorker *worker)
{
    KIRQL irql;
    KeAcquireSpinLock(&worker->stationLock, &irql);
    if (worker->stationComplete && worker->stationTask == NcmStationScan)
        InterlockedExchange(&worker->scanCancelRequested, 1);
    KeReleaseSpinLock(&worker->stationLock, irql);
}

static VOID NcmIpcrWorkerCompleteStation(NcmIpcrDiagnosticWorker *worker,
                                         NTSTATUS status, BOOLEAN stopping)
{
    KIRQL irql;
    NcmWmiStationComplete complete;
    PVOID context;
    KeAcquireSpinLock(&worker->stationLock, &irql);
    if (stopping)
        worker->stationStopped = TRUE;
    complete = worker->stationComplete;
    context = worker->stationContext;
    worker->stationComplete = NULL;
    worker->stationDatapath = NULL;
    worker->stationContext = NULL;
    worker->stationAttempt = NULL;
    RtlSecureZeroMemory(&worker->stationTarget, sizeof(worker->stationTarget));
    RtlSecureZeroMemory(worker->stationPendingMac, sizeof(worker->stationPendingMac));
    worker->stationMacPending = FALSE;
    RtlSecureZeroMemory(worker->stationDisconnectBssid, sizeof(worker->stationDisconnectBssid));
    RtlSecureZeroMemory(worker->stationAssocRequest, worker->stationAssocRequestBytes);
    RtlSecureZeroMemory(worker->stationAssocResponse, worker->stationAssocResponseBytes);
    worker->stationAssocRequestBytes = 0;
    worker->stationAssocResponseBytes = 0;
    KeReleaseSpinLock(&worker->stationLock, irql);
    if (complete)
        complete(context, status);
}

static NTSTATUS NcmChangeFirmwareStation(NcmIpcrDiagnosticWorker *worker, BOOLEAN create)
{
    NTSTATUS status;
    if (create) {
        uint32_t payload[NcmWmiVdevCreateWords];
        if (NcmWmiBuildStation(payload, RTL_NUMBER_OF(payload), worker->stationMac,
                               worker->wire->vdevPdevId, 2))
            return STATUS_INVALID_PARAMETER;
        status = NcmWmiRuntimeCommand(worker->resources, worker->stopFlag, worker,
                                       worker->dump, worker->wire, 0x5001, payload,
                                       RTL_NUMBER_OF(payload), NULL);
    } else {
        const uint32_t payload[] = {0x00570004, 0};
        NcmWmiRuntimeReply reply = {0x5006, 0x01c20004, 0};
        status = NcmWmiRuntimeCommand(worker->resources, worker->stopFlag, worker,
                                       worker->dump, worker->wire, 0x5002, payload,
                                       RTL_NUMBER_OF(payload), &reply);
    }
    if (status == STATUS_SUCCESS)
        worker->stationExists = create;
    return status;
}

static NTSTATUS NcmStopStation11d(NcmIpcrDiagnosticWorker *worker)
{
    uint32_t stop[NcmWmi11dStopWords];
    NTSTATUS status;
    NcmWmiBuild11dStop(stop, 0);
    status = NcmWmiRuntimeCommand(worker->resources, worker->stopFlag, worker, worker->dump,
                                  worker->wire, NcmWmi11dStopCmd, stop, RTL_NUMBER_OF(stop), NULL);
    NcmTraceWdi(NcmTraceScan11dStop, (ULONG)status, 0);
    return status;
}

static BOOLEAN NcmMatchStationRegionalRules(PVOID context, const UCHAR *frame,
                                             ULONG bytes, UCHAR endpoint)
{
    NcmIpcrDiagnosticWorker *worker = context;
    uint32_t event = NcmReadLe32(frame + 8) & 0xffffffu, i;
    UNREFERENCED_PARAMETER(endpoint);
    if (event != 0x3a001 && event != 0x3a003)
        return FALSE;
    worker->stationRegionalEvent = event;
    worker->stationRegionalTag = NcmReadLe32(frame + 12);
    if (worker->stationRegionalReceived || bytes > sizeof(worker->resources->stationRules) ||
        !NcmWmiMatchesRegionalRules(frame, bytes, worker->station11dCountry))
        return FALSE;
    for (i = 0; i < NcmWifiVht80CenterCount; ++i) {
        uint32_t center = NcmWifiVht80Center(i), flags;
        NcmVht80Policy policy = NcmWmiVht80Policy(frame, bytes, center - 30,
                                                 center, NULL, &flags);
        worker->stationRegionalPolicies[i] = ((ULONG)policy << 16) | flags;
    }
    RtlCopyMemory(worker->resources->stationRules, frame, bytes);
    worker->stationRegionalBytes = bytes;
    worker->stationRegionalReceived = TRUE;
    return TRUE;
}

static VOID NcmTraceStationRegionalRules(const NcmIpcrDiagnosticWorker *worker)
{
    uint32_t i;
    if (worker->stationRegionalEvent)
        NcmTraceWdi(NcmTraceScanRegionalReply, worker->stationRegionalEvent,
                    worker->stationRegionalTag);
    NcmTraceWdi(NcmTraceScanRegionalCountry, worker->stationRegionalStatus,
                worker->stationRegionalReceived ? worker->station11dCountry : 0);
    if (worker->stationRegionalReceived)
        for (i = 0; i < NcmWifiVht80CenterCount; ++i)
            NcmTraceWdi(NcmTraceScanRegionalVht80, NcmWifiVht80Center(i),
                       worker->stationRegionalPolicies[i]);
}

static NTSTATUS NcmProbeStationRegionalRules(NcmIpcrDiagnosticWorker *worker)
{
    uint32_t command[NcmWmiCurrentCountryWords];
    NcmWmiRuntimeReply reply = {0};
    NTSTATUS status;
    if (worker->stationRegionalAttempted ||
        InterlockedCompareExchange(&worker->scanCancelRequested, 0, 0) ||
        NcmWmiBuildCurrentCountry(command, worker->wire->vdevPdevId, worker->station11dCountry))
        return STATUS_SUCCESS;

    worker->stationRegionalAttempted = TRUE;
    reply.match = NcmMatchStationRegionalRules;
    reply.context = worker;
    status = NcmWmiRuntimeCommand(worker->resources, worker->stopFlag, worker, worker->dump,
                                  worker->wire, NcmWmiCurrentCountryCmd, command,
                                  RTL_NUMBER_OF(command), &reply);
    worker->stationRegionalStatus = (ULONG)status;
    if (status == STATUS_SUCCESS && worker->stationRegionalReceived) {
        KIRQL irql;
        KeAcquireSpinLock(&worker->stationLock, &irql);
        worker->resources->stationRulesBytes = worker->stationRegionalBytes;
        KeReleaseSpinLock(&worker->stationLock, irql);
        worker->resources->scanChannelCount = 0;
    }
    NcmTraceStationRegionalRules(worker);
    return status == STATUS_IO_TIMEOUT && reply.transferComplete ? STATUS_SUCCESS : status;
}

static NTSTATUS NcmConfigureRuntimeScan(NcmIpcrDiagnosticWorker *worker)
{
    NcmBootResources *resources = worker->resources;
    NcmQmiWireEvidence *wire = worker->wire;
    uint32_t batch[NcmScanListBatchWords], count, offset;
    ULONG rulesBytes;
    const UCHAR *rules = NcmStationRules(resources, wire, &rulesBytes);
    if (resources->scanChannelCount)
        return STATUS_SUCCESS;
    count = NcmWmiSelectScanChannels(rules, rulesBytes, resources->scanChannels);
    if (!count)
        return STATUS_DEVICE_NOT_READY;
    for (offset = 0; offset < count; offset += NcmScanListBatchChannels) {
        uint32_t words = NcmWmiBuildScanListBatch(batch, RTL_NUMBER_OF(batch), wire->vdevPdevId,
                                                  resources->scanChannels + offset,
                                                  min(count - offset, NcmScanListBatchChannels),
                                                  offset != 0);
        NTSTATUS status;
        if (!words)
            return STATUS_INVALID_PARAMETER;
        status = NcmWmiRuntimeCommand(resources, worker->stopFlag, worker, worker->dump,
                                       wire, 0x3003, batch, words, NULL);
        if (status != STATUS_SUCCESS)
            return status;
    }
    resources->scanChannelCount = count;
    return STATUS_SUCCESS;
}

static NTSTATUS NcmIpcrWorkerServiceStation(NcmIpcrDiagnosticWorker *worker)
{
    KIRQL irql;
    BOOLEAN pending;
    NcmBootResources *resources = worker->resources;
    NTSTATUS status;
    NcmStationTask task;

    KeAcquireSpinLock(&worker->stationLock, &irql);
    pending = worker->stationComplete != NULL;
    KeReleaseSpinLock(&worker->stationLock, irql);
    if (!pending)
        return STATUS_SUCCESS;
    // The queued request remains immutable until this worker completes it.
    task = worker->stationTask;
    if (!resources->quickWmiStartup ||
        (task == NcmStationCreate) == worker->stationExists) {
        NcmIpcrWorkerCompleteStation(worker, STATUS_INVALID_DEVICE_STATE, FALSE);
        return STATUS_SUCCESS;
    }
    if (worker->link.datapath && (task == NcmStationConnect || task == NcmStationScan)) {
        NcmIpcrWorkerCompleteStation(worker, STATUS_DEVICE_BUSY, FALSE);
        return STATUS_SUCCESS;
    }
    if (task == NcmStationDisconnect && worker->link.datapath &&
        RtlCompareMemory(worker->stationDisconnectBssid, worker->link.bssid, sizeof(worker->link.bssid)) !=
        sizeof(worker->link.bssid)) {
        NcmIpcrWorkerCompleteStation(worker, STATUS_INVALID_PARAMETER, FALSE);
        return STATUS_SUCCESS;
    }
    if (task == NcmStationDelete || task == NcmStationReset || task == NcmStationDisconnect) {
        status = NcmCloseStationLink(worker, task == NcmStationReset ? NcmStationDisassociatedByReset :
                                         NcmStationDisassociatedByHost, TRUE);
        if (status != STATUS_SUCCESS || task == NcmStationDisconnect) {
            NcmIpcrWorkerCompleteStation(worker, status, status != STATUS_SUCCESS);
            return status;
        }
    }
    if (task == NcmStationCreate || task == NcmStationDelete) {
        if (task == NcmStationCreate)
            RtlCopyMemory(worker->stationMac, worker->stationPendingMac, sizeof(worker->stationMac));
        status = NcmChangeFirmwareStation(worker, task == NcmStationCreate);
    } else if (task == NcmStationReset) {
        // Retire the firmware vdev before applying a fresh MAC/PHY state.
        status = NcmChangeFirmwareStation(worker, FALSE);
        if (status == STATUS_SUCCESS) {
            if (worker->stationMacPending)
                RtlCopyMemory(worker->stationMac, worker->stationPendingMac, sizeof(worker->stationMac));
            status = NcmChangeFirmwareStation(worker, TRUE);
        }
    } else if (task == NcmStationScan) {
        uint32_t scan[NcmScanFullStartWords], words, i;
        ULONG rulesBytes;
        const UCHAR *rules = NcmStationRules(resources, worker->wire, &rulesBytes);
        const uint32_t domain = NcmWmiRegDomain(rules, rulesBytes);
        const int supports11d = NcmWmiSupports11d(worker->wire->wmiEvents[1],
                                                  worker->wire->wmiEventLengths[1]);
        NcmWmiRuntimeReply reply = {0x3001, 0, 0, FALSE, FALSE, FALSE};
        reply.scan11dEnabled = domain == 0x3030 && supports11d && !worker->station11dAttempted;
        NcmTraceWdi(NcmTraceScanRegDomain, domain, (ULONG)supports11d);
        if (worker->station11dAttempted)
            NcmTraceWdi(NcmTraceScan11dLast, worker->station11dStatus, worker->station11dCountry);
        if (worker->stationRegionalAttempted)
            NcmTraceStationRegionalRules(worker);
        for (i = 0; i < NcmWifiVht80CenterCount; ++i) {
            uint32_t center = NcmWifiVht80Center(i), flags;
            NcmVht80Policy policy = NcmWmiVht80Policy(rules, rulesBytes, center - 30,
                                                      center, NULL, &flags);
            NcmTraceWdi(NcmTraceScanVht80Policy, center, ((ULONG)policy << 16) | flags);
        }
        status = NcmConfigureRuntimeScan(worker);
        if (status != STATUS_SUCCESS) {
            NcmIpcrWorkerCompleteStation(worker, status, TRUE);
            return status;
        }
        words = NcmWmiBuildRuntimeScan(scan, RTL_NUMBER_OF(scan), resources->scanChannels,
                                       resources->scanChannelCount, worker->scanTimeMs);
        if (!words) {
            NcmIpcrWorkerCompleteStation(worker, STATUS_INVALID_PARAMETER, TRUE);
            return STATUS_INVALID_PARAMETER;
        }
        scan[1] = 0xa000 | (++worker->scanSequence & 0x0fff);
        reply.value = scan[1];
        status = NcmWmiRuntimeCommand(resources, worker->stopFlag, worker,
                                      worker->dump, worker->wire, 0x3001,
                                      scan, words, &reply);
        NcmTraceWdi(NcmTraceScanResult, (ULONG)status, (ULONG)reply.scanStarted);
        if (reply.scan11dSubmitted) {
            worker->station11dAttempted = TRUE;
            worker->station11dStatus = (ULONG)(status == STATUS_SUCCESS && !reply.scan11dCountry ?
                                               STATUS_IO_TIMEOUT : status);
            worker->station11dCountry = reply.scan11dCountry;
            NcmTraceWdi(NcmTraceScan11dProbe, worker->station11dStatus, worker->station11dCountry);
            if ((status == STATUS_SUCCESS || status == STATUS_UNSUCCESSFUL ||
                 status == STATUS_CANCELLED) && !KeReadStateEvent(&worker->stopEvent)) {
                NTSTATUS stopStatus = NcmStopStation11d(worker);
                if (stopStatus != STATUS_SUCCESS) {
                    NcmIpcrWorkerCompleteStation(worker, stopStatus, TRUE);
                    return stopStatus;
                }
            }
        }
        if (status == STATUS_SUCCESS || status == STATUS_UNSUCCESSFUL) {
            NTSTATUS regionalStatus = NcmProbeStationRegionalRules(worker);
            if (regionalStatus != STATUS_SUCCESS) {
                NcmIpcrWorkerCompleteStation(worker, regionalStatus, TRUE);
                return regionalStatus;
            }
        }
    } else {
        status = NcmAssociateStation(worker);
        if (status == STATUS_SUCCESS || worker->stationAttempt->cleanupStatus == STATUS_SUCCESS) {
            NcmIpcrWorkerCompleteStation(worker, status, FALSE);
            return STATUS_SUCCESS;
        }
    }
    if (task == NcmStationScan &&
        (status == STATUS_UNSUCCESSFUL ||
         (status == STATUS_CANCELLED && !KeReadStateEvent(&worker->stopEvent) &&
          InterlockedCompareExchange(&worker->scanCancelRequested, 0, 0)))) {
        NcmIpcrWorkerCompleteStation(worker, status, FALSE);
        return STATUS_SUCCESS;
    }
    NcmIpcrWorkerCompleteStation(worker, status, status != STATUS_SUCCESS);
    return status;
}

static VOID NcmIpcrDiagnosticThread(PVOID context)
{
    NcmIpcrDiagnosticWorker *worker = context;
    LARGE_INTEGER interval;
    NTSTATUS status;
    worker->datapathTimer = ExAllocateTimer(NULL, NULL, EX_TIMER_HIGH_RESOLUTION);
    interval.QuadPart = -10000; // 1 ms, or sooner when stopEvent is signaled.
    for (;;) {
        ULONG received;
        if (KeReadStateEvent(&worker->stopEvent)) {
            status = STATUS_SUCCESS;
            break;
        }
        status = NcmIpcrWorkerServiceStation(worker);
        if (status != STATUS_SUCCESS)
            break;
        status = NcmBootResourcesServiceIpcr(worker->resources, worker->stopFlag,
                                              worker->dump, worker->wire);
        if (status != STATUS_SUCCESS)
            break;
        status = NcmBootResourcesServiceCe2(worker->resources, worker->stopFlag,
                                             worker->wire, &worker->stats,
                                             !worker->resources->quickWmiStartup ||
                                             (worker->link.datapath && worker->link.datapath->receiveBeacons(worker->link.context))
                                                ? worker->beaconSink : NULL,
                                             worker->sinkContext,
                                             NULL);
        if (status != STATUS_SUCCESS)
            break;
        status = NcmBootResourcesServiceCe1(worker->resources, worker->stopFlag, worker->wire, NULL);
        if (status != STATUS_SUCCESS)
            break;
        if (worker->link.datapath && worker->resources->stationPeer.unmapped) {
            NcmTraceWdi(NcmTraceStationPeerLost, 0, 0);
            status = NcmCloseStationLink(worker, NcmStationDisassociatedUnableToMaintain, TRUE);
            if (status != STATUS_SUCCESS)
                break;
        }
        status = NcmIpcrWorkerServiceKeys(worker);
        if (status != STATUS_SUCCESS)
            break;
        status = NcmServiceStationReceive(worker, &received);
        if (status != STATUS_SUCCESS)
            break;
        status = NcmMaintainStationLink(worker);
        if (status != STATUS_SUCCESS)
            break;
        // A full receive pass may have left descriptors queued. Revisit the
        // rings immediately, after giving control work and TX their turn.
        if (worker->link.authorized && received == NcmStationRxBatch)
            continue;
        if (worker->link.authorized && KeQueryInterruptTime() < worker->datapathActiveUntil) {
            // Poll after 200 us when this pass received data, and back off
            // to 500 us when an active pass finds the rings empty.
            const LONGLONG dueTime = received ? -2000 : -5000;
            status = NcmWaitStationDatapath(worker, dueTime, TRUE);
        } else if (worker->link.authorized && worker->stationTxReady) {
            PVOID events[] = {&worker->stopEvent, worker->stationTxReady};
            status = KeWaitForMultipleObjects(RTL_NUMBER_OF(events), events, WaitAny,
                                              Executive, KernelMode, FALSE, &interval, NULL);
            if (status == STATUS_WAIT_1)
                continue;
        } else {
            status = KeWaitForSingleObject(&worker->stopEvent, Executive, KernelMode,
                                           FALSE, &interval);
        }
        if (status == STATUS_SUCCESS)
            break;
        if (status != STATUS_TIMEOUT)
            break;
    }
    (void)NcmCloseStationLink(worker, NcmStationDisassociatedByReset, FALSE);
    NcmIpcrWorkerCompleteStation(worker, status == STATUS_SUCCESS
                                  ? STATUS_CANCELLED : status, TRUE);
    NcmIpcrWorkerCompleteKeys(worker, status == STATUS_SUCCESS ? STATUS_CANCELLED : status);
    if (worker->datapathTimer)
        ExDeleteTimer(worker->datapathTimer, TRUE, TRUE, NULL);
    worker->status = status;
    // The completion callback is the final access to caller-owned objects
    // (for example rundown protection) and runs exactly once, before the
    // resourcesReleased signal and thread termination, on every exit path.
    if (worker->completed)
        worker->completed(worker->completedContext);
    // This is the final access to worker and all borrowed resources. The
    // waiter retains them even if waiting for the thread handle fails.
    KeSetEvent(&worker->resourcesReleased, IO_NO_INCREMENT, FALSE);
    PsTerminateSystemThread(STATUS_SUCCESS);
}

// The serialized caller retains all borrowed objects until StopAndJoin returns.
NTSTATUS NcmIpcrWorkerStart(NcmBootResources *resources,
                             volatile LONG *stopFlag,
                             NcmProbeDump *dump, NcmQmiWireEvidence *wire,
                             NcmWmiBeaconSink beaconSink, PVOID sinkContext,
                             VOID (*completed)(PVOID), PVOID completedContext,
                             PKEVENT stationTxReady,
                             NcmIpcrDiagnosticWorker **result)
{
    NcmIpcrDiagnosticWorker *worker;
    OBJECT_ATTRIBUTES attributes;
    NTSTATUS status;
    if (!result || !resources || !dump)
        return STATUS_INVALID_PARAMETER;
    *result = NULL;
    if (KeGetCurrentIrql() != PASSIVE_LEVEL)
        return STATUS_INVALID_DEVICE_STATE;
    if (InterlockedCompareExchange(resources->removed, 0, 0))
        return STATUS_DEVICE_REMOVED;
    if (!resources->qmiScript || resources->startup.phase != NcmStartQmiReady ||
        !resources->ipcr.captured)
        return STATUS_DEVICE_NOT_READY;
    // The caller serializes start against owner destruction. Keep this set
    // until a real thread join succeeds, including wait-failure paths.
    if (!NcmWorkerTryStart(&resources->ipcrWorkerActive))
        return STATUS_DEVICE_BUSY;
    worker = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*worker), 'tIpN');
    if (!worker) {
        NcmWorkerJoined(&resources->ipcrWorkerActive);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(worker, sizeof(*worker));
    worker->resources = resources;
    worker->stopFlag = stopFlag;
    worker->dump = dump;
    worker->wire = wire;
    worker->beaconSink = beaconSink;
    worker->sinkContext = sinkContext;
    worker->completed = completed;
    worker->completedContext = completedContext;
    worker->stationTxReady = stationTxReady;
    worker->status = STATUS_DEVICE_NOT_READY;
    worker->stats.revision = 1;
    KeInitializeEvent(&worker->stopEvent, NotificationEvent, FALSE);
    KeInitializeSpinLock(&worker->stationLock);
    KeInitializeEvent(&worker->resourcesReleased, NotificationEvent, FALSE);
    InitializeObjectAttributes(&attributes, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);
    status = PsCreateSystemThread(&worker->thread, SYNCHRONIZE, &attributes, NULL, NULL,
                                  NcmIpcrDiagnosticThread, worker);
    if (!NT_SUCCESS(status)) {
        ExFreePoolWithTag(worker, 'tIpN');
        NcmWorkerJoined(&resources->ipcrWorkerActive);
        return status;
    }
    *result = worker;
    return STATUS_SUCCESS;
}

NTSTATUS NcmIpcrWorkerQuery(NcmIpcrDiagnosticWorker *worker, NTSTATUS *workerStatus)
{
    PVOID threadObject = NULL;
    LARGE_INTEGER timeout;
    NTSTATUS status;
    if (!worker || !workerStatus)
        return STATUS_INVALID_PARAMETER;
    if (KeGetCurrentIrql() != PASSIVE_LEVEL)
        return STATUS_INVALID_DEVICE_STATE;
    status = ObReferenceObjectByHandle(worker->thread, SYNCHRONIZE, NULL,
                                        KernelMode, &threadObject, NULL);
    if (!NT_SUCCESS(status))
        return status;
    timeout.QuadPart = 0;
    status = KeWaitForSingleObject(threadObject, Executive, KernelMode, FALSE,
                                    &timeout);
    ObDereferenceObject(threadObject);
    if (status == STATUS_TIMEOUT)
        return STATUS_PENDING;
    if (status == STATUS_SUCCESS)
        *workerStatus = worker->status;
    return status;
}

// No new callers may use the worker or borrowed objects during this operation.
// After a successful join, *owner is cleared; on wait failure the context is
// retained because the event notification alone does not prove thread exit.
NTSTATUS NcmIpcrWorkerStopAndJoinTimed(NcmIpcrDiagnosticWorker **owner,
                                       NTSTATUS *workerStatus,
                                       NcmIpcrWorkerStats *stats, ULONG timeoutMs)
{
    NcmIpcrDiagnosticWorker *worker;
    PVOID threadObject = NULL;
    NTSTATUS waitStatus;
    LARGE_INTEGER timeout;
    if (!owner || !*owner || !workerStatus ||
        KeGetCurrentIrql() != PASSIVE_LEVEL)
        return STATUS_INVALID_PARAMETER;
    worker = *owner;
    timeout.QuadPart = -(LONGLONG)timeoutMs * 10000;
    KeSetEvent(&worker->stopEvent, IO_NO_INCREMENT, FALSE);
    waitStatus = ObReferenceObjectByHandle(worker->thread, SYNCHRONIZE, NULL, KernelMode,
                                           &threadObject, NULL);
    if (NT_SUCCESS(waitStatus)) {
        waitStatus = KeWaitForSingleObject(threadObject, Executive, KernelMode,
                                           FALSE, timeoutMs ? &timeout : NULL);
        ObDereferenceObject(threadObject);
    }
    if (waitStatus != STATUS_SUCCESS) {
        if (timeoutMs)
            return waitStatus == STATUS_TIMEOUT ? STATUS_IO_TIMEOUT : waitStatus;
        // A valid non-alertable indefinite wait should not fail. Nonetheless,
        // wait until it stops using borrowed resources. Retain the event and
        // context because signalling does not itself join the system thread.
        KeWaitForSingleObject(&worker->resourcesReleased, Executive, KernelMode,
                              FALSE, NULL);
        return waitStatus;
    }
    ZwClose(worker->thread);
    *workerStatus = worker->status;
    if (stats)
        *stats = worker->stats;
    NcmWorkerJoined(&worker->resources->ipcrWorkerActive);
    ExFreePoolWithTag(worker, 'tIpN');
    *owner = NULL;
    return STATUS_SUCCESS;
}

NTSTATUS NcmIpcrWorkerStopAndJoin(NcmIpcrDiagnosticWorker **owner,
                                  NTSTATUS *workerStatus,
                                  NcmIpcrWorkerStats *stats)
{
    return NcmIpcrWorkerStopAndJoinTimed(owner, workerStatus, stats, 0);
}

// The diagnostic parent retains the owner until the worker has stopped.
// This timed diagnostic does not open WDI or provide a persistent service.
static NTSTATUS NcmBootResourcesRunIpcrWorker(NcmBootResources *resources,
                                              volatile LONG *stopFlag,
                                              NcmProbeDump *dump,
                                              NcmQmiWireEvidence *wire)
{
    NcmIpcrDiagnosticWorker *worker = NULL;
    NTSTATUS status, waitStatus, workerStatus = STATUS_DEVICE_NOT_READY;
    LARGE_INTEGER duration;
    status = NcmIpcrWorkerStart(resources, stopFlag, dump, wire, NULL, NULL,
                                 NULL, NULL, NULL, &worker);
    if (status != STATUS_SUCCESS)
        return status;
    duration.QuadPart = -5000LL * 10000;
    status = KeWaitForSingleObject(&worker->resourcesReleased, Executive,
                                    KernelMode, FALSE, &duration);
    waitStatus = NcmIpcrWorkerStopAndJoin(&worker, &workerStatus, NULL);
    if (waitStatus != STATUS_SUCCESS)
        return waitStatus;
    return (status == STATUS_SUCCESS || status == STATUS_TIMEOUT)
        ? workerStatus : status;
}

// Prepare firmware and DMA without publishing it to the device. The caller
// owns *image and must release it even if a later preparation step fails.
static NTSTATUS NcmBootResourcesPrepare(NcmBootResources *resources,
                                        PDEVICE_OBJECT pdo,
                                        PDRIVER_OBJECT driver,
                                        volatile LONG *stopFlag,
                                        PCI_COMMON_CONFIG *pci, PVOID *image,
                                        BOOLEAN reserveWlfwArena)
{
    ULONG bytes = 0;
    NTSTATUS status;
    if (!resources || !pdo || !driver || !pci || !image || *image ||
        resources->bootDma || resources->bhiDeviceOpen)
        return STATUS_INVALID_PARAMETER;
    status = NcmReadPciConfig(resources->adapter, pci);
    if (!NT_SUCCESS(status))
        return status;
    status = NcmLoadBootImage(driver, image, &bytes);
    if (!NT_SUCCESS(status))
        return status;
    if (reserveWlfwArena) {
        status = NcmWlfwReserveMemory(&resources->wlfwMemory);
        if (!NT_SUCCESS(status))
            return status;
    }
    status = NcmPrepareBootDma(pdo, *image, bytes, &resources->bootDma);
    if (!NT_SUCCESS(status))
        return status;
    status = NcmBhiDeviceOpen(resources->adapter, stopFlag, &resources->bhiDevice);
    if (!NT_SUCCESS(status))
        return status;
    resources->bhiDeviceOpen = TRUE;
    NcmBhiDeviceFillIo(&resources->bhiDevice, &resources->bhiIo);
    resources->bhiIo.timeoutMs = NcmSblTimeoutMs;
    {
        ULONGLONG entryAddress, entryLength;
        if (NcmBootDmaVectorEntry(resources->bootDma, 0,
                                  &entryAddress, &entryLength) &&
            entryLength == NcmSegmentBytes)
            resources->bhiIo.imageBytes = NcmSegmentBytes;
    }
    return STATUS_SUCCESS;
}

// WDI-facing building block only: keep ownership with the caller on both
// success and failure. In particular, a failed boot may have published DMA.
NTSTATUS NcmBootResourcesBringupQmi(NcmBootResources *resources,
                                    PDEVICE_OBJECT pdo, PDRIVER_OBJECT driver,
                                    volatile LONG *stopFlag, NcmProbeDump *dump,
                                    NcmRddmEvidence *rddm,
                                    NcmQmiWireEvidence *wire, BOOLEAN reserveWlfwArena)
{
    PCI_COMMON_CONFIG pci;
    PVOID image = NULL;
    ULONG controlCursor = 0;
    NTSTATUS status;
    if (!resources || !pdo || !driver || !dump || !rddm)
        return STATUS_INVALID_PARAMETER;
    if (KeGetCurrentIrql() != PASSIVE_LEVEL)
        return STATUS_INVALID_DEVICE_STATE;
    if (InterlockedCompareExchange(resources->removed, 0, 0))
        return STATUS_DEVICE_REMOVED;
    if (stopFlag && InterlockedCompareExchange(stopFlag, 0, 0))
        return STATUS_CANCELLED;
    if (resources->window.bhiOffset != 0x100 ||
        resources->window.bhieOffset != 0x224)
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    RtlZeroMemory(dump, sizeof(*dump));
    RtlZeroMemory(rddm, sizeof(*rddm));
    if (wire)
        RtlZeroMemory(wire, sizeof(*wire));
    rddm->status = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->mhi[NcmMhiProbeStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->command[NcmCommandStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->ipcr[NcmIpcrStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->ipcr[NcmIpcrTxStartStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->ipcr[NcmIpcrRxStartStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->ipcr[NcmIpcrMemAllocStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->ipcr[NcmIpcrTargetBoardId] = NcmQmiBoardIdDefault;
    status = NcmBootResourcesPrepare(resources, pdo, driver, stopFlag, &pci, &image,
                                     reserveWlfwArena);
    if (status == STATUS_SUCCESS)
        status = NcmBootResourcesStart(resources, pdo, &pci, stopFlag, dump,
                                       rddm, &controlCursor);
    if (status == STATUS_SUCCESS) {
        status = NcmBootResourcesStartQmi(resources, driver, stopFlag, dump,
                                           wire, &controlCursor);
        if (status == STATUS_IO_DEVICE_ERROR && rddm->token &&
            (!stopFlag || !InterlockedCompareExchange(stopFlag, 0, 0)) &&
            !InterlockedCompareExchange(resources->removed, 0, 0)) {
            ULONG mhi = NcmWindowRead(&resources->window, NcmMhiStatusRegister);
            if (mhi != MAXULONG && (mhi & NcmMhiStatusSysErrMask))
                NcmReadRddm(&resources->window, &resources->contexts, stopFlag, rddm);
        }
    }
    if (image)
        NcmReleaseBootImage(image);
    if (NT_SUCCESS(status) && status != STATUS_SUCCESS)
        status = STATUS_DEVICE_NOT_READY;
    return status;
}

// Serialized diagnostic setup on the same owner that completed QMI. The
// existing CE2 probe services IPCR during its hold; running another IPCR
// worker concurrently would race the shared rings and evidence buffers.
NTSTATUS NcmBootResourcesProbeWmi(NcmBootResources *resources,
                                  volatile LONG *stopFlag, NcmProbeDump *dump,
                                  NcmQmiWireEvidence *wire, BOOLEAN quickStartup)
{
    NcmMhiContexts *contexts;
    NDIS_HANDLE adapter;
    NTSTATUS status;
    ULONG i;
    if (!resources || !dump || !wire)
        return STATUS_INVALID_PARAMETER;
    if (KeGetCurrentIrql() != PASSIVE_LEVEL)
        return STATUS_INVALID_DEVICE_STATE;
    if (NcmWorkerIsActive(&resources->ipcrWorkerActive) ||
        resources->wmiProbeAttempted)
        return STATUS_DEVICE_BUSY;
    if (resources->startup.phase != NcmStartQmiReady || !resources->ipcr.captured)
        return STATUS_DEVICE_NOT_READY;
    if (InterlockedCompareExchange(resources->removed, 0, 0))
        return STATUS_DEVICE_REMOVED;
    resources->wmiProbeAttempted = TRUE;
    resources->quickWmiStartup = quickStartup;
    contexts = &resources->contexts;
    adapter = resources->adapter;
    wire->ceSnapshotStatus = wire->dpSnapshotStatus =
        wire->tclProbeStatus = wire->wbmProbeStatus =
        wire->reoCmdProbeStatus = wire->dpArenaStatus =
        wire->wbmDstProbeStatus = wire->idleProbeStatus =
        wire->reoStatusProbeStatus = wire->dpExtraStatus =
        wire->cmemProbeStatus = wire->cookieConfigStatus =
        wire->rxPrepareStatus = wire->ce0ProbeStatus =
        wire->ce3ProbeStatus = wire->httCeSetupStatus =
        wire->ce1ProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    for (i = 0; i < RTL_NUMBER_OF(wire->commonRingStatus); ++i)
        wire->commonRingStatus[i] = (ULONG)STATUS_DEVICE_NOT_READY;
    wire->wmiInitProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    wire->wmiPostEchoStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    wire->scanProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
    wire->ce2HoldStatus = (ULONG)STATUS_DEVICE_NOT_READY;
#define NCM_WMI_DIAG_STEP(field, expression) do { \
    if (stopFlag && InterlockedCompareExchange(stopFlag, 0, 0)) \
        return STATUS_CANCELLED; \
    status = (expression); \
    wire->field = (ULONG)status; \
    if (status != STATUS_SUCCESS) return status; \
} while (0)
    NCM_WMI_DIAG_STEP(ceSnapshotStatus, NcmSnapshotCeRegisters(adapter, wire));
    NCM_WMI_DIAG_STEP(dpSnapshotStatus, NcmSnapshotDpRegisters(adapter, wire));
    NCM_WMI_DIAG_STEP(tclProbeStatus, NcmProbeDpSourceEmpty(adapter, contexts, wire, 0));
    NCM_WMI_DIAG_STEP(wbmProbeStatus, NcmProbeDpSourceEmpty(adapter, contexts, wire, 1));
    NCM_WMI_DIAG_STEP(reoCmdProbeStatus, NcmProbeDpSourceEmpty(adapter, contexts, wire, 2));
    NCM_WMI_DIAG_STEP(dpArenaStatus, NcmMhiDpAllocate(contexts, 0x7b0000));
    wire->dpArenaDeviceLow = (ULONG)contexts->dpDevice;
    wire->dpArenaDeviceHigh = (ULONG)(contexts->dpDevice >> 32);
    wire->dpArenaBytes = contexts->dpBytes;
    NCM_WMI_DIAG_STEP(wbmDstProbeStatus, NcmProbeDpDestinationEmpty(adapter, contexts, wire, 0));
    NCM_WMI_DIAG_STEP(idleProbeStatus, NcmProbeIdleLinks(adapter, contexts, wire));
    NCM_WMI_DIAG_STEP(reoStatusProbeStatus, NcmProbeDpDestinationEmpty(adapter, contexts, wire, 1));
    NCM_WMI_DIAG_STEP(dpExtraStatus, NcmMhiDpExtraAllocate(contexts, NcmTxBatchArenaBytes));
    wire->dpExtraDeviceLow = (ULONG)contexts->dpExtraDevice;
    wire->dpExtraBytes = contexts->dpExtraBytes;
    for (i = 0; i < RTL_NUMBER_OF(wire->commonRingStatus); ++i) {
        if (stopFlag && InterlockedCompareExchange(stopFlag, 0, 0))
            return STATUS_CANCELLED;
        status = NcmProbeCommonRing(adapter, contexts, wire, i);
        wire->commonRingStatus[i] = (ULONG)status;
        if (status != STATUS_SUCCESS)
            return status;
    }
    NCM_WMI_DIAG_STEP(cmemProbeStatus, NcmProbeCookiePages(adapter, contexts, wire));
    NCM_WMI_DIAG_STEP(cookieConfigStatus, NcmProbeCookieConfig(adapter, wire));
    NCM_WMI_DIAG_STEP(rxPrepareStatus, NcmPrepareRxRing(contexts, wire, resources->rxRecords));
    NcmRxRefillInit(&resources->rxRefill);
    NCM_WMI_DIAG_STEP(ce0ProbeStatus, NcmProbeCeSourceEmpty(adapter, contexts, wire, 0));
    NCM_WMI_DIAG_STEP(ce3ProbeStatus, NcmProbeCeSourceEmpty(adapter, contexts, wire, 3));
    if (wire->rxPreparedCount != 256)
        return STATUS_DEVICE_NOT_READY;
    NCM_WMI_DIAG_STEP(httCeSetupStatus, NcmPrepareHttCe(adapter, contexts));
    NCM_WMI_DIAG_STEP(ce1ProbeStatus, NcmProbeCe2Receive(adapter, contexts, wire,
                                                          stopFlag, &resources->ce2,
                                                          resources, dump));
#undef NCM_WMI_DIAG_STEP
    // CE setup itself may return success even when a later asynchronous
    // diagnostic stage was skipped or failed. Do not promote that to a
    // successful WMI probe without the scan, hold and vdev acknowledgements.
    {
        const uint32_t stages[] = {
            wire->wmiInitProbeStatus, wire->wmiPostEchoStatus,
            wire->scanProbeStatus, wire->ce2HoldStatus, wire->ce2HoldEchoStatus,
            wire->vdevStartProbeStatus, wire->vdevStopProbeStatus,
            wire->vdevDeleteProbeStatus
        };
        const uint32_t acknowledgements[] = {
            wire->ce2HoldEchoReceived, wire->vdevStartReceived,
            wire->vdevStopReceived, wire->vdevDeleteReceived
        };
        if (!NcmWmiProbeComplete(stages, acknowledgements))
            return STATUS_DEVICE_NOT_READY;
    }
    resources->ce2ServiceReady = TRUE;
    if (quickStartup) {
        const uint32_t payload[] = {0x00950004, 0x86504322};
        NcmWmiRuntimeReply reply = {0x1d001, 0x00360004, payload[1], FALSE, FALSE, FALSE};
        resources->wmiRuntimeTail = wire->vdevDeleteTxTail;
        NcmMgmtTxInitialize(&resources->managementTx);
        status = NcmBootResourcesAdoptCe1(resources, stopFlag, wire);
        if (status != STATUS_SUCCESS) {
            resources->ce2ServiceReady = FALSE;
            return status;
        }
        status = NcmWmiRuntimeCommand(resources, stopFlag, NULL, dump, wire,
                                      0x1d001, payload, RTL_NUMBER_OF(payload), &reply);
        if (status != STATUS_SUCCESS) {
            resources->ce1ServiceReady = FALSE;
            resources->ce2ServiceReady = FALSE;
            return status;
        }
    }
    return STATUS_SUCCESS;
}

NTSTATUS NcmRunBootProbe(NDIS_HANDLE adapter, PDEVICE_OBJECT pdo,
                          PDRIVER_OBJECT driver, volatile LONG *stopFlag,
                          volatile LONG *removed,
                          NcmProbeDump *dump, NcmRddmEvidence *rddm,
                          NcmQmiWireEvidence *wire)
{
    NcmMhiWindow *window;
    NcmBootResources *resources = NULL;
    NcmMhiContexts *contexts = NULL;
    PCI_COMMON_CONFIG pci;
    PVOID image = NULL;
    NcmResetSnapshot resetSnapshot = {MAXULONG, MAXULONG, MAXULONG};
    ULONG i, controlCursor = 0;
    NTSTATUS status, resetStatus;
    BOOLEAN retainResources = FALSE;

    RtlZeroMemory(dump, sizeof(*dump));
    if (wire) {
        RtlZeroMemory(wire, sizeof(*wire));
        // STATUS_SUCCESS is zero. A stage that was never attempted must not
        // look successful to later gating or to the diagnostic collector.
        wire->ceSnapshotStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->dpSnapshotStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->tclProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->wbmProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->reoCmdProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->dpArenaStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->wbmDstProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->idleProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->reoStatusProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->dpExtraStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->cmemProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->cookieConfigStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->rxPrepareStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->ce0ProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->ce1ProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->ce3ProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        for (i = 0; i < RTL_NUMBER_OF(wire->commonRingStatus); ++i)
            wire->commonRingStatus[i] = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->wmiInitProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->httCeSetupStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->httProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->httRxSetupStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->wmiPostEchoStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->scanProbeStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->ce2HoldStatus = (ULONG)STATUS_DEVICE_NOT_READY;
        wire->preResetMhiStatus = MAXULONG;
        wire->preResetExecEnv = MAXULONG;
    }
    rddm->status = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->mhi[NcmMhiProbeStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->command[NcmCommandStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->ipcr[NcmIpcrStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->ipcr[NcmIpcrTxStartStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->ipcr[NcmIpcrRxStartStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    dump->ipcr[NcmIpcrMemAllocStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    // The target capability response of this firmware carries no board
    // information, so the driver uses the default calibration identifier,
    // exactly like the Linux ath12k does (ATH12K_BOARD_ID_DEFAULT).
    dump->ipcr[NcmIpcrTargetBoardId] = NcmQmiBoardIdDefault;
    status = NcmBootResourcesCreate(adapter, removed, &resources);
    if (!NT_SUCCESS(status)) {
        dump->final[NcmProbeFinalStatus] = (ULONG)status;
        return status;
    }
    window = &resources->window;
    contexts = &resources->contexts;
    if (window->bhiOffset != 0x100 || window->bhieOffset != 0x224) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
        goto done;
    }
    NcmSnapshot(dump, window);
    dump->final[NcmProbeFinalBhiOffset] = window->bhiOffset;
    dump->final[NcmProbeFinalBhieOffset] = window->bhieOffset;
    dump->final[NcmProbeFinalInitMhiCtrl] =
        NcmWindowRead(window, NcmMhiCtrlRegister);
    dump->final[NcmProbeFinalInitMhiStatus] =
        NcmWindowRead(window, NcmMhiStatusRegister);
    dump->final[NcmProbeFinalInitExecEnv] =
        NcmWindowRead(window, window->bhiOffset + NcmBhiExecEnv);
    dump->final[NcmProbeFinalInitBhiStatus] =
        NcmWindowRead(window, window->bhiOffset + NcmBhiStatus);

    status = NcmBootResourcesPrepare(resources, pdo, driver, stopFlag, &pci, &image, TRUE);
    if (!NT_SUCCESS(status))
        goto done;

    dump->final[NcmProbeFinalVectorLow] = (ULONG)NcmBootDmaVectorAddress(resources->bootDma);
    dump->final[NcmProbeFinalVectorHigh] =
        (ULONG)(NcmBootDmaVectorAddress(resources->bootDma) >> 32);
    dump->final[NcmProbeFinalVectorBytes] = NcmBootDmaVectorBytes(resources->bootDma);
    {
        ULONGLONG entryAddress = 0, entryLength = 0;
        const void *imageWord = NcmBootDmaSegmentData(resources->bootDma, 0);
        if (NcmBootDmaVectorEntry(resources->bootDma, 0, &entryAddress, &entryLength)) {
            dump->attempts[0][NcmAttemptVectorEntry0Addr] = (ULONG)entryAddress;
            dump->attempts[0][NcmAttemptVectorEntry0Length] = (ULONG)entryLength;
            if (entryLength == NcmSegmentBytes)
                resources->bhiIo.imageBytes = NcmSegmentBytes;
        }
        if (imageWord)
            dump->attempts[0][NcmAttemptImageWord] = *(const ULONG *)imageWord;
    }

    status = NcmBootResourcesStart(resources, pdo, &pci, stopFlag, dump,
                                   rddm, &controlCursor);
    if (NT_SUCCESS(status)) {
        // Qualcomm MHIAssertDeviceWake uses channel doorbell 127.
        ULONG wakeDb = 0x300 + 127 * sizeof(ULONGLONG);
        status = NcmBootResourcesStartQmi(resources, driver, stopFlag, dump,
                                          wire, &controlCursor);
        if (status == STATUS_SUCCESS)
            status = NcmBootResourcesRunIpcrWorker(resources, stopFlag, dump,
                                                   wire);
        if (resources->qmiScript) {
            if (NT_SUCCESS(status) && wire && (!stopFlag || !*stopFlag))
                wire->ceSnapshotStatus = (ULONG)NcmSnapshotCeRegisters(adapter, wire);
            if (NT_SUCCESS(status) && wire && wire->ceSnapshotStatus == STATUS_SUCCESS &&
                (!stopFlag || !*stopFlag))
                wire->dpSnapshotStatus = (ULONG)NcmSnapshotDpRegisters(adapter, wire);
            if (NT_SUCCESS(status) && wire && wire->ceSnapshotStatus == STATUS_SUCCESS &&
                wire->dpSnapshotStatus == STATUS_SUCCESS && (!stopFlag || !*stopFlag))
                wire->tclProbeStatus = (ULONG)NcmProbeDpSourceEmpty(adapter, contexts, wire, 0);
            if (NT_SUCCESS(status) && wire && wire->ceSnapshotStatus == STATUS_SUCCESS &&
                wire->dpSnapshotStatus == STATUS_SUCCESS && wire->tclProbeStatus == STATUS_SUCCESS &&
                (!stopFlag || !*stopFlag))
                wire->wbmProbeStatus = (ULONG)NcmProbeDpSourceEmpty(adapter, contexts, wire, 1);
            if (NT_SUCCESS(status) && wire && wire->ceSnapshotStatus == STATUS_SUCCESS &&
                wire->dpSnapshotStatus == STATUS_SUCCESS && wire->tclProbeStatus == STATUS_SUCCESS &&
                wire->wbmProbeStatus == STATUS_SUCCESS && (!stopFlag || !*stopFlag))
                wire->reoCmdProbeStatus = (ULONG)NcmProbeDpSourceEmpty(adapter, contexts, wire, 2);
            if (NT_SUCCESS(status) && wire && wire->ceSnapshotStatus == STATUS_SUCCESS &&
                wire->dpSnapshotStatus == STATUS_SUCCESS && wire->tclProbeStatus == STATUS_SUCCESS &&
                wire->wbmProbeStatus == STATUS_SUCCESS && wire->reoCmdProbeStatus == STATUS_SUCCESS &&
                (!stopFlag || !*stopFlag)) {
                wire->dpArenaStatus = (ULONG)NcmMhiDpAllocate(contexts, 0x7b0000);
                if (wire->dpArenaStatus == STATUS_SUCCESS) {
                    wire->dpArenaDeviceLow = (ULONG)contexts->dpDevice;
                    wire->dpArenaDeviceHigh = (ULONG)(contexts->dpDevice >> 32);
                    wire->dpArenaBytes = contexts->dpBytes;
                    wire->wbmDstProbeStatus = (ULONG)NcmProbeDpDestinationEmpty(adapter, contexts, wire, 0);
                    if (wire->wbmDstProbeStatus == STATUS_SUCCESS) {
                        wire->idleProbeStatus = (ULONG)NcmProbeIdleLinks(adapter, contexts, wire);
                        if (wire->idleProbeStatus == STATUS_SUCCESS)
                            wire->reoStatusProbeStatus = (ULONG)NcmProbeDpDestinationEmpty(adapter, contexts, wire, 1);
                        if (wire->idleProbeStatus == STATUS_SUCCESS &&
                            wire->reoStatusProbeStatus == STATUS_SUCCESS) {
                            ULONG ringIndex;
                            wire->dpExtraStatus = (ULONG)NcmMhiDpExtraAllocate(contexts, NcmTxBatchArenaBytes);
                            if (wire->dpExtraStatus == STATUS_SUCCESS) {
                                wire->dpExtraDeviceLow = (ULONG)contexts->dpExtraDevice;
                                wire->dpExtraBytes = contexts->dpExtraBytes;
                            }
                            for (ringIndex = 0; ringIndex < RTL_NUMBER_OF(wire->commonRingStatus); ++ringIndex)
                                wire->commonRingStatus[ringIndex] = (ULONG)STATUS_NOT_SUPPORTED;
                            for (ringIndex = 0; ringIndex < RTL_NUMBER_OF(wire->commonRingStatus); ++ringIndex) {
                                wire->commonRingStatus[ringIndex] =
                                    (ULONG)NcmProbeCommonRing(adapter, contexts, wire, ringIndex);
                                if (wire->commonRingStatus[ringIndex] != STATUS_SUCCESS)
                                    break;
                            }
                            if (ringIndex == RTL_NUMBER_OF(wire->commonRingStatus) &&
                                (!stopFlag || !*stopFlag)) {
                                wire->cmemProbeStatus = (ULONG)NcmProbeCookiePages(adapter, contexts, wire);
                                if (wire->cmemProbeStatus == STATUS_SUCCESS)
                                    wire->cookieConfigStatus = (ULONG)NcmProbeCookieConfig(adapter, wire);
                                if (wire->cmemProbeStatus == STATUS_SUCCESS &&
                                    wire->cookieConfigStatus == STATUS_SUCCESS)
                                    wire->rxPrepareStatus = (ULONG)NcmPrepareRxRing(contexts, wire,
                                                                                    resources->rxRecords);
                            }
                        }
                    }
                } else {
                    wire->wbmDstProbeStatus = wire->dpArenaStatus;
                }
            }
            if (NT_SUCCESS(status) && wire && wire->ceSnapshotStatus == STATUS_SUCCESS &&
                (!stopFlag || !*stopFlag))
                wire->ce0ProbeStatus = (ULONG)NcmProbeCeSourceEmpty(adapter, contexts, wire, 0);
            if (NT_SUCCESS(status) && wire && wire->ceSnapshotStatus == STATUS_SUCCESS &&
                wire->ce0ProbeStatus == STATUS_SUCCESS && (!stopFlag || !*stopFlag))
                wire->ce3ProbeStatus = (ULONG)NcmProbeCeSourceEmpty(adapter, contexts, wire, 3);
            if (NT_SUCCESS(status) && wire && wire->ce3ProbeStatus == STATUS_SUCCESS &&
                wire->rxPreparedCount == 256 && (!stopFlag || !*stopFlag))
                wire->httCeSetupStatus = (ULONG)NcmPrepareHttCe(adapter, contexts);
            if (NT_SUCCESS(status) && wire && wire->ceSnapshotStatus == STATUS_SUCCESS &&
                wire->ce0ProbeStatus == STATUS_SUCCESS && wire->ce3ProbeStatus == STATUS_SUCCESS &&
                (!stopFlag || !*stopFlag))
                wire->ce1ProbeStatus = (ULONG)NcmProbeCe2Receive(adapter, contexts, wire,
                                                               stopFlag, &resources->ce2,
                                                               resources, dump);
            if (!stopFlag || !*stopFlag)
                NcmMhiRingDoorbell(window, wakeDb, 0);
            dump->ipcr[NcmIpcrStatus] = (ULONG)status;
        }
    }

    if (wire && !InterlockedCompareExchange(removed, 0, 0)) {
        wire->preResetMhiStatus = NcmWindowRead(window, NcmMhiStatusRegister);
        wire->preResetExecEnv = NcmWindowRead(window, window->bhiOffset + NcmBhiExecEnv);
        if (contexts->dpExtraArena && contexts->dpExtraBytes >= 0x110000 &&
            wire->rxPreparedCount == 256) {
            ULONGLONG bufferOffset = (ULONGLONG)wire->rxBuffersDeviceLow -
                                     contexts->dpExtraDevice;
            KeMemoryBarrier();
            wire->rxConsumerFinal = *(volatile ULONG *)(contexts->dpExtraArena + 0x62004);
            if (bufferOffset <= contexts->dpExtraBytes &&
                256 * 2048 <= contexts->dpExtraBytes - bufferOffset) {
                for (i = 0; i < 256; ++i)
                    if (*(volatile ULONG *)(contexts->dpExtraArena + (SIZE_T)bufferOffset + i * 2048))
                        wire->rxBuffersTouched++;
            }
        }
    }
    if (!InterlockedCompareExchange(removed, 0, 0) && rddm->token &&
        (NcmWindowRead(window, NcmMhiStatusRegister) & NcmMhiStatusSysErrMask))
        NcmReadRddm(window, contexts, stopFlag, rddm);

    // Stop the endpoint once more so the common buffers can be released.
    resetStatus = NcmBootResourcesStop(resources, &resetSnapshot);
    dump->final[NcmProbeFinalMhiCtrl] = resetSnapshot.control;
    dump->final[NcmProbeFinalMhiStatus] = resetSnapshot.status;
    dump->final[NcmProbeFinalExecEnv] = resetSnapshot.execEnv;
    dump->final[NcmProbeFinalMhiResetWait] =
        dump->attempts[0][NcmAttemptReadyWait];
    if (!InterlockedCompareExchange(removed, 0, 0)) {
        dump->final[NcmProbeFinalBhieVectorLow] =
            NcmWindowRead(window, window->bhiOffset + NcmBhieVectorAddressLow);
        dump->final[NcmProbeFinalBhieVectorSize] =
            NcmWindowRead(window, window->bhiOffset + NcmBhieVectorBytes);
        dump->final[NcmProbeFinalBhieStatus] =
            NcmWindowRead(window, window->bhiOffset + NcmBhieVectorStatus);
        for (i = 0; i < NcmProbeMhiCoreWords; ++i)
            dump->mhiCore[i] = NcmWindowRead(window, NcmMhiCoreOffsets[i]);
    } else {
        dump->final[NcmProbeFinalBhieVectorLow] = MAXULONG;
        dump->final[NcmProbeFinalBhieVectorSize] = MAXULONG;
        dump->final[NcmProbeFinalBhieStatus] = MAXULONG;
        for (i = 0; i < NcmProbeMhiCoreWords; ++i)
            dump->mhiCore[i] = MAXULONG;
    }
    dump->final[NcmProbeFinalResetStatus] = (ULONG)resetStatus;
    if (NT_SUCCESS(resetStatus)) {
        // Finish will release the resources after confirmed reset.
        dump->ipcr[NcmIpcrMemFreeStatus] = 1;
        dump->final[NcmProbeFinalBuffersReleased] = 1;
    } else {
        // The device may still own these mappings. Retain them until reboot.
        // The M3 buffer is left allocated on purpose: the firmware may still
        // read it while the endpoint did not confirm the reset.
        retainResources = TRUE;
        dump->final[NcmProbeFinalBuffersReleased] = 2;
        dump->ipcr[NcmIpcrMemFreeStatus] = 2;
        if (NT_SUCCESS(status))
            status = resetStatus;
    }

done:
    if (resources && NcmDmaMustRetain(&resources->dmaOwnership))
        retainResources = TRUE;
    dump->final[NcmProbeFinalStatus] = (ULONG)status;
    if (image)
        NcmReleaseBootImage(image);
    NcmBootResourcesFinish(resources, retainResources);
    return status;
}
