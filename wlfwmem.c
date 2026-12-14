#include "wlfwmem.h"
#include "wlfwrange.h"

NTSTATUS NcmWlfwReserveMemory(NcmWlfwMemory *memory)
{
    PHYSICAL_ADDRESS lowest = {0x834b0000}, highest = {0x844affff}, boundary = {0};
    const SIZE_T bytes = 16 * 1024 * 1024;
    PVOID block;
    if (!memory || memory->reservation || memory->count)
        return STATUS_INVALID_PARAMETER;
    block = MmAllocateContiguousMemorySpecifyCache(bytes, lowest, highest,
                                                   boundary, MmNonCached);
    if (!block) {
        // Compare the exact range used in a successful diagnostic when it is
        // available; neither this range nor the fallback is a proven
        // hardware requirement.
        lowest.QuadPart = 0;
        highest.QuadPart = 0x844fffff;
        block = MmAllocateContiguousMemorySpecifyCache(bytes, lowest, highest,
                                                       boundary, MmNonCached);
    }
    if (!block) {
        highest.QuadPart = 0xffffffff;
        block = MmAllocateContiguousMemorySpecifyCache(bytes, lowest, highest,
                                                       boundary, MmNonCached);
    }
    if (!block)
        return STATUS_INSUFFICIENT_RESOURCES;
    memory->reservation = block;
    memory->reservationPhysical = MmGetPhysicalAddress(block);
    memory->reservationBytes = bytes;
    return STATUS_SUCCESS;
}

// The WLFW memory is not an NDIS common buffer: the firmware reaches it
// with its own DMA engine, so the address handed to the firmware has to be a
// physical address of a physically contiguous range. qcwlan64.sys imports
// MmAllocateContiguousMemorySpecifyCache and allocates every requested
// segment with it, over-allocating by 64 KiB and rounding the physical base
// up to the next 64 KiB boundary. The Linux ath12k driver uses
// dma_alloc_coherent, which is physically contiguous for a PCI device as
// well. A common buffer only guarantees a device address, and that address
// is not necessarily a physical one, so the firmware ends in the system
// error state as soon as it touches the region.
NTSTATUS NcmWlfwAllocateMemory(NcmWlfwMemory *memory)
{
    PHYSICAL_ADDRESS lowest = {0};
    // Firmware memory uses physically contiguous memory below 4 GiB.
    PHYSICAL_ADDRESS highest = {0xffffffff};
    PHYSICAL_ADDRESS boundary = {0};
    ULONG i;

    if (!memory->count || memory->count > NcmWlfwMaxRegions)
        return STATUS_INVALID_DEVICE_STATE;

    if (memory->reservation && memory->count != 2)
        return STATUS_NOT_SUPPORTED;
    if (memory->reservation) {
        ULONGLONG base = (ULONGLONG)memory->reservationPhysical.QuadPart;
        ULONGLONG end = base + memory->reservationBytes;
        ULONGLONG addr1, addr0, end0;
        if (!memory->request[0].size || !memory->request[1].size || end < base)
            return STATUS_INVALID_PARAMETER;
        addr1 = (base + NcmWlfwAlignment - 1) & ~((ULONGLONG)NcmWlfwAlignment - 1);
        addr0 = (addr1 + memory->request[1].size + NcmWlfwAlignment - 1) &
                ~((ULONGLONG)NcmWlfwAlignment - 1);
        end0 = addr0 + memory->request[0].size;
        if (addr1 < base || addr0 < addr1 || end0 < addr0 || end0 > end ||
            end > 0x100000000ULL)
            return STATUS_INSUFFICIENT_RESOURCES;
        RtlZeroMemory(memory->reservation, memory->reservationBytes);
        memory->virtual[0] = memory->virtual[1] = memory->reservation;
        memory->address[0] = addr0;
        memory->address[1] = addr1;
        return STATUS_SUCCESS;
    }

    // Allocate the same requested regions in reverse order to perturb their
    // physical placement; replies remain indexed in firmware-request order.
    for (i = memory->count; i-- > 0;) {
        const NcmWlfwMemRequest *request = &memory->request[i];
        // Diagnostic perturbation: reserve one extra aligned guard region
        // ahead of the firmware-visible range. Keep the advertised size
        // unchanged and the entire range within the driver's allocation.
        SIZE_T bytes = (SIZE_T)request->size + 2 * NcmWlfwAlignment;
        PHYSICAL_ADDRESS physical;
        PHYSICAL_ADDRESS regionHighest = highest;
        ULONGLONG aligned;
        PVOID block;

        // Two consecutive failures used 0x82e70000 for segment 0, while
        // many recent successes used 0x83e80000. Avoid reusing that exact
        // neighborhood as a diagnostic experiment, not as a hardware rule.
        lowest.QuadPart = i == 0 ? 0x82e80000 : 0;
        if (i == 1 && memory->count == 2)
            regionHighest.QuadPart = 0xbfffffff;
        // Diagnostic: observed successful two-segment boots placed segment
        // zero above segment one; the recurrent RESPOND_MEM assertions
        // placed it below. Preserve that ordering without assuming exact
        // physical addresses or publishing memory outside our allocations.
        if (i == 0 && memory->count == 2 && memory->address[1]) {
            ULONGLONG end = memory->address[1] + memory->request[1].size;
            if (end < memory->address[1] || end > (ULONGLONG)highest.QuadPart) {
                NcmWlfwFreeMemory(memory);
                return STATUS_INSUFFICIENT_RESOURCES;
            }
            if (end > (ULONGLONG)lowest.QuadPart)
                lowest.QuadPart = (LONGLONG)end;
        }
        if (!request->size || request->size > (ULONG)(bytes - 2 * NcmWlfwAlignment)) {
            NcmWlfwFreeMemory(memory);
            return STATUS_INVALID_PARAMETER;
        }
        block = MmAllocateContiguousMemorySpecifyCache(bytes, lowest, regionHighest,
                                                       boundary, MmNonCached);
        if (!block) {
            NcmWlfwFreeMemory(memory);
            return STATUS_INSUFFICIENT_RESOURCES;
        }
        physical = MmGetPhysicalAddress(block);
        aligned = ((ULONGLONG)physical.QuadPart + (NcmWlfwAlignment - 1)) &
                  ~((ULONGLONG)NcmWlfwAlignment - 1);
        aligned += NcmWlfwAlignment;
        if (aligned + request->size > (ULONGLONG)physical.QuadPart + bytes) {
            MmFreeContiguousMemorySpecifyCache(block, bytes, MmNonCached);
            NcmWlfwFreeMemory(memory);
            return STATUS_INSUFFICIENT_RESOURCES;
        }
        // The firmware expects a clean region: the calibration database is
        // read before it is written.
        RtlZeroMemory((PUCHAR)block + (aligned - (ULONGLONG)physical.QuadPart),
                      request->size);
        memory->virtual[i] = block;
        memory->physical[i] = physical;
        memory->allocated[i] = bytes;
        memory->address[i] = aligned;
    }
    return STATUS_SUCCESS;
}

VOID NcmWlfwFreeMemory(NcmWlfwMemory *memory)
{
    ULONG i;

    if (memory->reservation) {
        MmFreeContiguousMemorySpecifyCache(memory->reservation,
                                           memory->reservationBytes, MmNonCached);
        memory->reservation = NULL;
        memory->reservationBytes = 0;
        for (i = 0; i < NcmWlfwMaxRegions; ++i) {
            memory->virtual[i] = NULL;
            memory->allocated[i] = 0;
            memory->address[i] = 0;
        }
        return;
    }
    for (i = 0; i < NcmWlfwMaxRegions; ++i) {
        if (memory->virtual[i]) {
            MmFreeContiguousMemorySpecifyCache(memory->virtual[i],
                                               memory->allocated[i], MmNonCached);
            memory->virtual[i] = NULL;
            memory->allocated[i] = 0;
            memory->address[i] = 0;
        }
    }
}

NTSTATUS NcmWlfwPrepareMemory(NcmWlfwMemory *memory)
{
    ULONG i, offset;
    NcmWlfwRange ranges[NcmWlfwMaxRegions];

    if (!memory || !memory->count || memory->count > NcmWlfwMaxRegions || memory->replyBytes)
        return STATUS_INVALID_DEVICE_STATE;
    for (i = 0; i < memory->count; ++i) {
        if (!memory->virtual[i])
            return STATUS_INVALID_DEVICE_STATE;
        ranges[i].allocation = (ULONGLONG)(memory->reservation ?
            memory->reservationPhysical.QuadPart : memory->physical[i].QuadPart);
        ranges[i].allocationBytes = memory->reservation ?
            memory->reservationBytes : memory->allocated[i];
        ranges[i].address = memory->address[i];
        ranges[i].size = memory->request[i].size;
    }
    if (NcmWlfwValidateRanges(ranges, memory->count))
        return STATUS_INVALID_DEVICE_STATE;

    // WLFW RESPOND_MEM: TLV 1, followed by a byte count and packed
    // { le64 address, le32 size, le32 type, u8 restore } descriptors.
    memory->reply[0] = 1;
    memory->reply[1] = (UCHAR)(1 + memory->count * NcmWlfwRegionReplyBytes);
    memory->reply[2] = 0;
    memory->reply[3] = (UCHAR)memory->count;
    offset = 4;
    for (i = 0; i < memory->count; ++i) {
        const NcmWlfwMemRequest *request = &memory->request[i];
        ULONGLONG address = memory->address[i];

        RtlCopyMemory(memory->reply + offset, &address, sizeof(address));
        RtlCopyMemory(memory->reply + offset + 8, &request->size, sizeof(request->size));
        RtlCopyMemory(memory->reply + offset + 12, &request->type, sizeof(request->type));
        memory->reply[offset + 16] = 0;
        offset += NcmWlfwRegionReplyBytes;
    }
    memory->replyBytes = (USHORT)offset;
    return STATUS_SUCCESS;
}
