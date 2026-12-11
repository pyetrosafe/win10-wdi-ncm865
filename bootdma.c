#include "bootdma.h"
#include "firmware.h"

// Bound both nonpaged bookkeeping and the total common-buffer commitment.
enum {
    NcmMaxImageBytes = 16 * 1024 * 1024,
    NcmMaxSegments = (NcmMaxImageBytes + NcmSegmentBytes - 1) / NcmSegmentBytes
};
C_ASSERT((NcmDmaAlignment & (NcmDmaAlignment - 1)) == 0);
C_ASSERT(NcmMaxSegments * sizeof(NcmFirmwareVectorEntry) <= NcmSegmentBytes);

typedef struct {
    PVOID base;
    PHYSICAL_ADDRESS logical;
    ULONGLONG address;
    ULONG bytes;
} NcmCommonBuffer;

struct NcmBootDma {
    PDMA_ADAPTER adapter;
    NcmCommonBuffer buffers[NcmMaxSegments + 1]; // image chunks, then vector
    ULONG allocated;
    ULONGLONG sblAddress;
    ULONGLONG vectorAddress;
    ULONGLONG lastSegmentAddress;
    ULONG vectorBytes;
    PVOID vectorCpu;
    PVOID segmentCpu[NcmMaxSegments];
    ULONG segmentCount;
};

static NTSTATUS NcmAllocateSegment(NcmBootDma *dma, ULONG bytes,
                                   NcmDmaSegment *segment)
{
    NcmCommonBuffer *buffer = &dma->buffers[dma->allocated];
    ULONGLONG base;
    ULONG offset;

    // Caller bounds bytes by NcmSegmentBytes and reserves one slot per call.
    buffer->bytes = bytes + NcmDmaAlignment - 1;
    buffer->base = dma->adapter->DmaOperations->AllocateCommonBuffer(
        dma->adapter, buffer->bytes, &buffer->logical, FALSE);
    if (!buffer->base)
        return STATUS_INSUFFICIENT_RESOURCES;
    ++dma->allocated;

    base = (ULONGLONG)buffer->logical.QuadPart;
    offset = (ULONG)((0ULL - base) & (NcmDmaAlignment - 1));
    if (base > UINT64_MAX - offset - (bytes - 1))
        return STATUS_INTEGER_OVERFLOW;
    // Keep boot vectors and all referenced image bytes in the 32-bit DMA
    // aperture. Reject an adapter that does not honor the requested width.
    if (base + offset + bytes - 1 > UINT32_MAX)
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    // Both views refer to the same byte. Only the device view needs 16 KiB
    // alignment; common buffers and this offset preserve vector CPU alignment.
    segment->cpuAddress = (PUCHAR)buffer->base + offset;
    segment->deviceAddress = base + offset;
    buffer->address = base + offset;
    segment->capacity = bytes;
    return STATUS_SUCCESS;
}

VOID NcmFreeBootDma(NcmBootDma *dma)
{
    if (!dma)
        return;
    while (dma->allocated) {
        NcmCommonBuffer *buffer = &dma->buffers[--dma->allocated];
        dma->adapter->DmaOperations->FreeCommonBuffer(dma->adapter, buffer->bytes,
            buffer->logical, buffer->base, FALSE);
    }
    if (dma->adapter)
        dma->adapter->DmaOperations->PutDmaAdapter(dma->adapter);
    ExFreePoolWithTag(dma, 'dBcN');
}

NTSTATUS NcmPrepareBootDma(PDEVICE_OBJECT pdo, const void *image, SIZE_T bytes,
                           NcmBootDma **out)
{
    DEVICE_DESCRIPTION device = {0};
    NcmDmaSegment segments[NcmMaxSegments];
    NcmDmaSegment vector;
    NcmBootDma *dma;
    SIZE_T i, count, staged;
    SIZE_T remaining = bytes;
    ULONG mapRegisters;
    NTSTATUS status;

    if (!out)
        return STATUS_INVALID_PARAMETER;
    *out = NULL;
    count = NcmFirmwareSegmentCount(bytes);
    if (!pdo || !image || !count || bytes > NcmMaxImageBytes)
        return STATUS_INVALID_PARAMETER;

    dma = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*dma), 'dBcN');
    if (!dma)
        return STATUS_INSUFFICIENT_RESOURCES;
    // ExAllocatePool2 zeroes the context (including the ownership count).
    device.Version = DEVICE_DESCRIPTION_VERSION2;
    device.Master = TRUE;
    device.ScatterGather = TRUE;
    device.Dma32BitAddresses = TRUE;
    // Recent SBL transfers above 32 GiB failed while lower addresses worked.
    // Request a 32-bit adapter as a conservative diagnostic, not as proof
    // that 32 GiB is the device's actual hardware limit.
    device.Dma64BitAddresses = FALSE;
    device.InterfaceType = PCIBus;
    device.MaximumLength = NcmSegmentBytes + NcmDmaAlignment - 1;
    dma->adapter = IoGetDmaAdapter(pdo, &device, &mapRegisters);
    if (!dma->adapter) {
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto fail;
    }
    for (i = 0; i < count; ++i) {
        ULONG chunk = (ULONG)min(remaining, NcmSegmentBytes);
        status = NcmAllocateSegment(dma, chunk, &segments[i]);
        if (!NT_SUCCESS(status))
            goto fail;
        remaining -= chunk;
    }
    status = NcmAllocateSegment(dma, (ULONG)(count * sizeof(NcmFirmwareVectorEntry)),
                                &vector);
    if (!NT_SUCCESS(status))
        goto fail;
    staged = NcmStageFirmware(image, bytes, segments, count, vector.cpuAddress, count);
    if (!staged) {
        status = STATUS_INVALID_PARAMETER;
        goto fail;
    }
    dma->sblAddress = segments[0].deviceAddress;
    dma->vectorAddress = vector.deviceAddress;
    dma->lastSegmentAddress = segments[count - 1].deviceAddress;
    dma->vectorBytes = (ULONG)staged;
    dma->vectorCpu = vector.cpuAddress;
    dma->segmentCount = (ULONG)count;
    for (i = 0; i < count; ++i)
        dma->segmentCpu[i] = segments[i].cpuAddress;
    *out = dma;
    return STATUS_SUCCESS;

fail:
    NcmFreeBootDma(dma);
    return status;
}

ULONGLONG NcmBootDmaSblAddress(const NcmBootDma *dma)
{
    return dma->sblAddress;
}

ULONGLONG NcmBootDmaVectorAddress(const NcmBootDma *dma)
{
    return dma->vectorAddress;
}

ULONGLONG NcmBootDmaLastSegmentAddress(const NcmBootDma *dma)
{
    return dma->lastSegmentAddress;
}

ULONG NcmBootDmaVectorBytes(const NcmBootDma *dma)
{
    return dma->vectorBytes;
}

BOOLEAN NcmBootDmaVectorEntry(const NcmBootDma *dma, ULONG index,
                              ULONGLONG *deviceAddress, ULONGLONG *length)
{
    ULONG count;
    const NcmFirmwareVectorEntry *entry;
    if (!dma || !dma->vectorCpu || !deviceAddress || !length)
        return FALSE;
    count = dma->vectorBytes / (ULONG)sizeof(NcmFirmwareVectorEntry);
    if (index >= count)
        return FALSE;
    entry = &((const NcmFirmwareVectorEntry *)dma->vectorCpu)[index];
    *deviceAddress = entry->deviceAddress;
    *length = entry->length;
    return TRUE;
}

const void *NcmBootDmaSegmentData(const NcmBootDma *dma, ULONG index)
{
    if (!dma || index >= dma->segmentCount)
        return NULL;
    return dma->segmentCpu[index];
}
