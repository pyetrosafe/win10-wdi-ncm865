#pragma once
#include <stddef.h>
#include <stdint.h>

enum {
    NcmSblBytes = 0x40000,
    NcmSegmentBytes = 0x80000,
    NcmDmaAlignment = 0x4000
};

// Caller owns these DMA buffers until the device has finished the transfer.
// deviceAddress is the DMA address returned by the OS, not a CPU pointer.
typedef struct {
    void *cpuAddress;
    uint64_t deviceAddress;
    size_t capacity;
} NcmDmaSegment;

typedef struct {
    uint64_t deviceAddress;
    uint64_t length;
} NcmFirmwareVectorEntry;

size_t NcmFirmwareSegmentCount(size_t imageBytes);

// All inputs and outputs must occupy separate buffers. A zero return leaves
// destinations unchanged. On success the return value is the vector byte size.
size_t NcmStageFirmware(const void *image, size_t imageBytes,
                        const NcmDmaSegment *segments, size_t segmentCount,
                        NcmFirmwareVectorEntry *vector, size_t vectorCapacityEntries);
