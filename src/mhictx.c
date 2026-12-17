#include "mhictx.h"

#define NcmMhiAllocationBytes (NcmMhiVisibleBytes + NcmMhiArenaAlignment - 1)

NTSTATUS NcmMhiContextsPrepare(PDEVICE_OBJECT pdo, NcmMhiContexts *contexts)
{
    DEVICE_DESCRIPTION device = {0};
    NcmMhiEventContext *events;
    NcmMhiCommandContext *command;
    PUCHAR base;
    ULONG mapRegisters, offset;
    ULONGLONG logical;

    device.Version = DEVICE_DESCRIPTION_VERSION2;
    device.Master = TRUE;
    device.ScatterGather = TRUE;
    device.Dma32BitAddresses = TRUE;
    // Match the OEM allocator's default 32-bit ceiling for MHI rings.
    device.Dma64BitAddresses = FALSE;
    device.InterfaceType = PCIBus;
    device.MaximumLength = NcmMhiAllocationBytes;
    contexts->adapter = IoGetDmaAdapter(pdo, &device, &mapRegisters);
    if (!contexts->adapter)
        return STATUS_INSUFFICIENT_RESOURCES;

    contexts->allocation = contexts->adapter->DmaOperations->AllocateCommonBuffer(
        contexts->adapter, NcmMhiAllocationBytes, &contexts->logical, FALSE);
    if (!contexts->allocation) {
        NcmMhiContextsFree(contexts);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    logical = (ULONGLONG)contexts->logical.QuadPart;
    offset = (ULONG)((0ULL - logical) & (NcmMhiArenaAlignment - 1));
    if (logical > (ULONGLONG)MAXULONG - offset - (NcmMhiVisibleBytes - 1)) {
        NcmMhiContextsFree(contexts);
        return STATUS_INTEGER_OVERFLOW;
    }
    contexts->device = logical + offset;
    contexts->physical = MmGetPhysicalAddress(contexts->allocation);
    base = (PUCHAR)contexts->allocation + offset;
    contexts->arena = base;
    // Channel contexts will be configured after the firmware enters AMSS.
    RtlZeroMemory(base, NcmMhiVisibleBytes);

    command = (NcmMhiCommandContext *)(base + NcmMhiCommandContextOffset);
    command->rbase = contexts->device + NcmMhiCommandRingOffset;
    command->rlen = NcmMhiCommandRingBytes;
    command->rp = command->rbase;
    command->wp = command->rbase;

    // ath12k primes both software event rings in READY.
    events = (NcmMhiEventContext *)(base + NcmMhiEventContextOffset);
    events[0].ertype = NcmMhiErTypeValid;
    events[0].rbase = contexts->device + NcmMhiControlEventOffset;
    events[0].rlen = NcmMhiControlEventBytes;
    events[0].rp = events[0].rbase;
    events[0].wp = NcmMhiControlWritePointer(contexts);
    events[1].ertype = NcmMhiErTypeValid;
    events[1].intmod = 1u << 16;
    events[1].rbase = contexts->device + NcmMhiDataEventOffset;
    events[1].rlen = NcmMhiDataEventBytes;
    events[1].rp = events[1].rbase;
    events[1].wp = events[1].rbase + events[1].rlen - NcmMhiElementBytes;
    return STATUS_SUCCESS;
}

NTSTATUS NcmMhiDpAllocate(NcmMhiContexts *contexts, ULONG bytes)
{
    ULONGLONG logical, offset;
    ULONG allocationBytes;

    if (!contexts || !contexts->adapter || contexts->dpAllocation || !bytes)
        return STATUS_INVALID_PARAMETER;
    if (bytes > MAXULONG - 63)
        return STATUS_INTEGER_OVERFLOW;
    allocationBytes = bytes + 63;
    if (allocationBytes > NcmMhiAllocationBytes)
        return STATUS_INVALID_BUFFER_SIZE;
    contexts->dpAllocation = contexts->adapter->DmaOperations->AllocateCommonBuffer(
        contexts->adapter, allocationBytes, &contexts->dpLogical, FALSE);
    if (!contexts->dpAllocation)
        return STATUS_INSUFFICIENT_RESOURCES;
    contexts->dpAllocationBytes = allocationBytes;
    logical = (ULONGLONG)contexts->dpLogical.QuadPart;
    offset = (0ULL - logical) & 63;
    if (logical > (ULONGLONG)MAXULONG - offset ||
        logical + offset > (ULONGLONG)MAXULONG - (bytes - 1)) {
        contexts->adapter->DmaOperations->FreeCommonBuffer(
            contexts->adapter, allocationBytes, contexts->dpLogical,
            contexts->dpAllocation, FALSE);
        contexts->dpAllocation = NULL;
        contexts->dpAllocationBytes = 0;
        contexts->dpLogical.QuadPart = 0;
        return STATUS_INTEGER_OVERFLOW;
    }
    contexts->dpDevice = logical + offset;
    contexts->dpArena = (PUCHAR)contexts->dpAllocation + (SIZE_T)offset;
    contexts->dpBytes = bytes;
    RtlZeroMemory(contexts->dpArena, bytes);
    return STATUS_SUCCESS;
}

NTSTATUS NcmMhiDpExtraAllocate(NcmMhiContexts *contexts, ULONG bytes)
{
    ULONGLONG logical, offset;
    ULONG allocationBytes;

    if (!contexts || !contexts->adapter || contexts->dpExtraAllocation || !bytes)
        return STATUS_INVALID_PARAMETER;
    if (bytes > MAXULONG - 63)
        return STATUS_INTEGER_OVERFLOW;
    allocationBytes = bytes + 63;
    if (allocationBytes > NcmMhiAllocationBytes)
        return STATUS_INVALID_BUFFER_SIZE;
    contexts->dpExtraAllocation = contexts->adapter->DmaOperations->AllocateCommonBuffer(
        contexts->adapter, allocationBytes, &contexts->dpExtraLogical, FALSE);
    if (!contexts->dpExtraAllocation)
        return STATUS_INSUFFICIENT_RESOURCES;
    contexts->dpExtraAllocationBytes = allocationBytes;
    logical = (ULONGLONG)contexts->dpExtraLogical.QuadPart;
    offset = (0ULL - logical) & 63;
    if (logical > (ULONGLONG)MAXULONG - offset ||
        logical + offset > (ULONGLONG)MAXULONG - (bytes - 1)) {
        contexts->adapter->DmaOperations->FreeCommonBuffer(
            contexts->adapter, allocationBytes, contexts->dpExtraLogical,
            contexts->dpExtraAllocation, FALSE);
        contexts->dpExtraAllocation = NULL;
        contexts->dpExtraAllocationBytes = 0;
        contexts->dpExtraLogical.QuadPart = 0;
        return STATUS_INTEGER_OVERFLOW;
    }
    contexts->dpExtraDevice = logical + offset;
    contexts->dpExtraArena = (PUCHAR)contexts->dpExtraAllocation + (SIZE_T)offset;
    contexts->dpExtraBytes = bytes;
    RtlZeroMemory(contexts->dpExtraArena, bytes);
    return STATUS_SUCCESS;
}

VOID NcmMhiContextsFree(NcmMhiContexts *contexts)
{
    if (contexts->dpExtraAllocation) {
        contexts->adapter->DmaOperations->FreeCommonBuffer(
            contexts->adapter, contexts->dpExtraAllocationBytes, contexts->dpExtraLogical,
            contexts->dpExtraAllocation, FALSE);
    }
    if (contexts->dpAllocation) {
        contexts->adapter->DmaOperations->FreeCommonBuffer(
            contexts->adapter, contexts->dpAllocationBytes, contexts->dpLogical,
            contexts->dpAllocation, FALSE);
    }
    if (contexts->allocation) {
        contexts->adapter->DmaOperations->FreeCommonBuffer(
            contexts->adapter, NcmMhiAllocationBytes, contexts->logical,
            contexts->allocation, FALSE);
    }
    if (contexts->adapter)
        contexts->adapter->DmaOperations->PutDmaAdapter(contexts->adapter);
    RtlZeroMemory(contexts, sizeof(*contexts));
}

ULONGLONG NcmMhiControlWritePointer(const NcmMhiContexts *contexts)
{
    return contexts->device + NcmMhiControlEventOffset +
           NcmMhiControlEventBytes - NcmMhiElementBytes;
}
