#pragma once
#include <ntddk.h>

typedef struct NcmBootDma NcmBootDma;

// For the started NCM865 PDO. Caller serializes stop/remove and supplies a
// readable kernel image for the duration of Prepare. Failure clears *out.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmPrepareBootDma(PDEVICE_OBJECT pdo, const void *image, SIZE_T bytes,
                           NcmBootDma **out);

// Free only after the device can no longer access these common buffers.
_IRQL_requires_(PASSIVE_LEVEL)
VOID NcmFreeBootDma(NcmBootDma *dma);

// Kernel-only device addresses, valid while dma is owned by the caller.
// BHI uses the first NcmSblBytes of the image; BHIe uses the vector byte size.
ULONGLONG NcmBootDmaSblAddress(const NcmBootDma *dma);
ULONGLONG NcmBootDmaVectorAddress(const NcmBootDma *dma);
ULONGLONG NcmBootDmaLastSegmentAddress(const NcmBootDma *dma);
ULONG NcmBootDmaVectorBytes(const NcmBootDma *dma);

// Read-only views of the staged content, used by the probe evidence dump.
// They prove what the endpoint will actually read. FALSE when the index is
// out of range.
BOOLEAN NcmBootDmaVectorEntry(const NcmBootDma *dma, ULONG index,
                              ULONGLONG *deviceAddress, ULONGLONG *length);
const void *NcmBootDmaSegmentData(const NcmBootDma *dma, ULONG index);
