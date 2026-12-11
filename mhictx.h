#pragma once
#include <ntddk.h>

// Canonical MHI register offsets relative to BAR0. The map comes from the
// MHI specification (drivers/bus/mhi/host/common.h in the Linux kernel) and
// every entry is confirmed against qcwlan64.sys MHIInitMMIO (0x1402172d0):
//   BAR0+0x00  MMIO length (0x100 on this endpoint)
//   BAR0+0x08  MHI version, must read 0x01000000 after the firmware runs
//   BAR0+0x10  MHICFG
//   BAR0+0x18  CHDBOFF (0x300), BAR0+0x20 ERDBOFF (0x700)
//   BAR0+0x28  BHIOFF (0x100), BAR0+0x2c BHIEOFF (0x224)
//   BAR0+0x38  MHICTRL, BAR0+0x48 MHISTATUS
//   BAR0+0x58/0x5c  CCABAP lower/higher
//   BAR0+0x60/0x64  ECABAP lower/higher
//   BAR0+0x68/0x6c  CRCBAP lower/higher
//   BAR0+0x70/0x74  CRDB lower/higher
//   BAR0+0x80/0x84  MHICTRLBASE lower/higher
//   BAR0+0x88/0x8c  MHICTRLLIMIT lower/higher
//   BAR0+0x98/0x9c  MHIDATABASE lower/higher
//   BAR0+0xa0/0xa4  MHIDATALIMIT lower/higher
enum {
    NcmMhiRegLengthRegister = 0x00,
    NcmMhiVersionRegister = 0x08,
    NcmMhiConfigRegister = 0x10,
    NcmMhiChanDbOffsetRegister = 0x18,
    NcmMhiEventDbOffsetRegister = 0x20,
    NcmMhiBhiOffsetRegister = 0x28,
    NcmMhiBhieOffsetRegister = 0x2c,
    NcmMhiDebugOffsetRegister = 0x30,
    NcmMhiCtrlRegister = 0x38,
    NcmMhiStatusRegister = 0x48,
    NcmMhiCcAbapLower = 0x58,
    NcmMhiCcAbapHigher = 0x5c,
    NcmMhiEcAbapLower = 0x60,
    NcmMhiEcAbapHigher = 0x64,
    NcmMhiCrCbapLower = 0x68,
    NcmMhiCrCbapHigher = 0x6c,
    NcmMhiCrDbLower = 0x70,
    NcmMhiCrDbHigher = 0x74,
    NcmMhiCtrlBaseLower = 0x80,
    NcmMhiCtrlBaseHigher = 0x84,
    NcmMhiCtrlLimitLower = 0x88,
    NcmMhiCtrlLimitHigher = 0x8c,
    NcmMhiDataBaseLower = 0x98,
    NcmMhiDataBaseHigher = 0x9c,
    NcmMhiDataLimitLower = 0xa0,
    NcmMhiDataLimitHigher = 0xa4
};

// MHI state values (enum mhi_state in the Linux kernel). The endpoint
// reports 0xFF in the state field when it enters the system error state.
enum {
    NcmMhiStateReset = 0x0,
    NcmMhiStateReady = 0x1,
    NcmMhiStateM0 = 0x2,
    NcmMhiStateM1 = 0x3,
    NcmMhiStateM2 = 0x4,
    NcmMhiStateM3 = 0x5,
    NcmMhiStateSysError = 0xff
};

// MHICTRL bits: the MHI state lives in bits [15:8] and bit 1 is the reset
// request. qcwlan64.sys 0x14020bd54 writes (state << 8) while keeping the
// other bits, and requests the reset with the literal value 2.
enum {
    NcmMhiCtrlResetMask = 0x2,
    NcmMhiCtrlStateShift = 8
};

// MHISTATUS bits: bit 0 is READY, bit 2 is SYSERR and the state field is
// bits [15:8].
enum {
    NcmMhiStatusReadyMask = 0x1,
    NcmMhiStatusSysErrMask = 0x4,
    NcmMhiStatusStateShift = 8
};

// Match the ath12k WCN7850 geometry: 128 channel slots, a 128-element
// command ring, and 32- and 256-element event rings. Unused slots are zero.
// The 44-byte wire contexts also match qcwlan64.sys MHIInitDevMem.
enum {
    NcmMhiChannelCount = 128,
    NcmMhiEventCount = 2,
    NcmMhiContextBytes = 44,
    NcmMhiChannelContextOffset = 0x24,
    NcmMhiCommandContextOffset = 0x1680,
    NcmMhiEventContextOffset = NcmMhiCommandContextOffset + NcmMhiContextBytes,
    NcmMhiElementBytes = 16,
    NcmMhiCommandRingOffset = 0x1800,
    NcmMhiCommandRingBytes = 128 * NcmMhiElementBytes,
    NcmMhiControlEventOffset = 0x2000,
    NcmMhiControlEventBytes = 32 * NcmMhiElementBytes,
    NcmMhiDataEventOffset = 0x3000,
    NcmMhiDataEventBytes = 256 * NcmMhiElementBytes,
    NcmMhiIpcrTx = 20,
    NcmMhiIpcrRx = 21,
    NcmMhiIpcrTxRingOffset = 0x4000,
    NcmMhiIpcrRxRingOffset = 0x4400,
    NcmMhiIpcrRingBytes = 64 * NcmMhiElementBytes,
    NcmMhiIpcrTxBufferOffset = 0x4800,
    NcmMhiIpcrRxBufferOffset = 0x6000,
    NcmMhiIpcrRxBufferBytes = 8192,
    NcmMhiIpcrRxBuffers = 24,
    // A board-data chunk carries 6144 bytes inside the QMI message, so the
    // request needs a transfer buffer of more than 6 KiB. Those requests get
    // their own region behind the receive buffers. Two buffers are used
    // alternately so a request is never overwritten while the endpoint can
    // still read it.
    NcmMhiIpcrTxLargeOffset = NcmMhiIpcrRxBufferOffset +
                               NcmMhiIpcrRxBufferBytes * NcmMhiIpcrRxBuffers,
    NcmMhiIpcrTxLargeBytes = 0x2000,
    NcmMhiIpcrTxLargeBuffers = 2,
    NcmMhiArenaBytes = NcmMhiIpcrTxLargeOffset +
                       NcmMhiIpcrTxLargeBytes * NcmMhiIpcrTxLargeBuffers,
    NcmMhiArenaAlignment = 0x10000,
    NcmMhiRddmVectorOffset = 0x60000,
    NcmMhiRddmOffset = 0x70000,
    NcmMhiRddmBytes = 0x780000,
    NcmMhiVisibleBytes = NcmMhiRddmOffset + NcmMhiRddmBytes
};

// The MHI control and data windows cover the whole 32-bit device address
// space. qcwlan64.sys MHIInitMMIO (0x1402172d0) writes 0 to MHICTRLBASE and
// MHIDATABASE and 0xffffffff to MHICTRLLIMIT and MHIDATALIMIT, and the
// Linux ath12k driver does the same through iova_start/iova_stop. Any
// allocation outside the common buffer (the WLFW memory the firmware asks
// for, for instance) is unreachable when the window is clipped to the ring
// allocation, and the endpoint answers with the system error state.
enum {
    NcmMhiWindowBase = 0,
    NcmMhiWindowLimit = 0xffffffff
};

enum {
    NcmMhiErTypeValid = 0x1
};

// The device facing contexts. All three have the same 44 byte shape: three
// 32 bit fields followed by four 64 bit ring pointers, which matches both
// struct mhi_chan_ctxt / mhi_event_ctxt / mhi_cmd_ctxt from the Linux
// kernel and the writes performed by qcwlan64.sys
// MHIInitChannelContext (0x14021af20).
#pragma pack(push, 1)
typedef struct {
    ULONG chcfg;
    ULONG chtype;
    ULONG erindex;
    ULONGLONG rbase;
    ULONGLONG rlen;
    ULONGLONG rp;
    ULONGLONG wp;
} NcmMhiChanContext;

typedef struct {
    ULONG intmod;
    ULONG ertype;
    ULONG msivec;
    ULONGLONG rbase;
    ULONGLONG rlen;
    ULONGLONG rp;
    ULONGLONG wp;
} NcmMhiEventContext;

typedef struct {
    ULONG reserved0;
    ULONG reserved1;
    ULONG reserved2;
    ULONGLONG rbase;
    ULONGLONG rlen;
    ULONGLONG rp;
    ULONGLONG wp;
} NcmMhiCommandContext;

typedef struct {
    ULONGLONG pointer;
    ULONG dword0;
    ULONG dword1;
} NcmMhiTre;
#pragma pack(pop)

C_ASSERT(sizeof(NcmMhiChanContext) == NcmMhiContextBytes);
C_ASSERT(sizeof(NcmMhiEventContext) == NcmMhiContextBytes);
C_ASSERT(sizeof(NcmMhiCommandContext) == NcmMhiContextBytes);
C_ASSERT(sizeof(NcmMhiTre) == NcmMhiElementBytes);
C_ASSERT((NcmMhiEventContextOffset + FIELD_OFFSET(NcmMhiEventContext, rp)) % 8 == 0);
C_ASSERT(NcmMhiChannelContextOffset + NcmMhiChannelCount * NcmMhiContextBytes <=
         NcmMhiCommandContextOffset);
C_ASSERT((NcmMhiChannelContextOffset + NcmMhiIpcrTx * NcmMhiContextBytes) % 64 +
         NcmMhiContextBytes <= 64);
C_ASSERT((NcmMhiChannelContextOffset + NcmMhiIpcrRx * NcmMhiContextBytes) % 64 +
         NcmMhiContextBytes <= 64);
C_ASSERT(NcmMhiEventContextOffset + NcmMhiEventCount * NcmMhiContextBytes <= NcmMhiCommandRingOffset);
C_ASSERT(NcmMhiCommandRingOffset % NcmMhiCommandRingBytes == 0);
C_ASSERT(NcmMhiControlEventOffset % NcmMhiControlEventBytes == 0);
C_ASSERT(NcmMhiDataEventOffset % NcmMhiDataEventBytes == 0);
C_ASSERT(NcmMhiDataEventOffset + NcmMhiDataEventBytes <= NcmMhiIpcrTxRingOffset);
C_ASSERT(NcmMhiIpcrRx < NcmMhiChannelCount);
C_ASSERT(NcmMhiIpcrTxRingOffset % NcmMhiIpcrRingBytes == 0);
C_ASSERT(NcmMhiIpcrRxRingOffset % NcmMhiIpcrRingBytes == 0);
C_ASSERT(NcmMhiIpcrRxRingOffset + NcmMhiIpcrRingBytes <= NcmMhiIpcrTxBufferOffset);
C_ASSERT(NcmMhiIpcrRxBufferOffset + NcmMhiIpcrRxBufferBytes * NcmMhiIpcrRxBuffers <=
         NcmMhiIpcrTxLargeOffset);
C_ASSERT(NcmMhiIpcrTxLargeOffset + NcmMhiIpcrTxLargeBytes * NcmMhiIpcrTxLargeBuffers ==
         NcmMhiArenaBytes);
C_ASSERT(NcmMhiIpcrTxLargeBytes >= 0x2000);
C_ASSERT(NcmMhiRddmVectorOffset >= NcmMhiArenaBytes);
C_ASSERT(NcmMhiRddmOffset >= NcmMhiArenaBytes);
C_ASSERT(NcmMhiRddmOffset % NcmMhiArenaAlignment == 0);

// One contiguous device visible allocation holding every context and ring.
// CCABAP, CRCBAP and ECABAP point into this allocation independently.
typedef struct {
    PDMA_ADAPTER adapter;
    PVOID allocation;
    PUCHAR arena;
    PHYSICAL_ADDRESS logical;
    ULONGLONG device;
    // MmGetPhysicalAddress of the allocation. On this platform the DMA
    // adapter hands out device addresses that are plain physical addresses,
    // so the WLFW memory must be allocated the same way for the firmware to
    // reach it.
    PHYSICAL_ADDRESS physical;
    // Optional datapath common buffer. Owned by this context and, like the
    // MHI arena, must not be freed while the endpoint can still DMA.
    PVOID dpAllocation;
    PUCHAR dpArena;
    PHYSICAL_ADDRESS dpLogical;
    ULONGLONG dpDevice;
    ULONG dpAllocationBytes;
    ULONG dpBytes;
    PVOID dpExtraAllocation;
    PUCHAR dpExtraArena;
    PHYSICAL_ADDRESS dpExtraLogical;
    ULONGLONG dpExtraDevice;
    ULONG dpExtraAllocationBytes;
    ULONG dpExtraBytes;
} NcmMhiContexts;

// Allocates device space and prepares command and event contexts.
// Transfer channels start disabled.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmMhiContextsPrepare(PDEVICE_OBJECT pdo, NcmMhiContexts *contexts);

// Allocates a separate, 64-byte aligned device-visible arena. Call before
// publishing any of its addresses; release only after the endpoint is stopped.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmMhiDpAllocate(NcmMhiContexts *contexts, ULONG bytes);
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmMhiDpExtraAllocate(NcmMhiContexts *contexts, ULONG bytes);

// Releases the allocation. The caller must have stopped the endpoint first.
_IRQL_requires_(PASSIVE_LEVEL)
VOID NcmMhiContextsFree(NcmMhiContexts *contexts);

ULONGLONG NcmMhiControlWritePointer(const NcmMhiContexts *contexts);
