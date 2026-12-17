#include "firmware.h"
#include <string.h>

typedef char NcmCheckEntrySize[sizeof(NcmFirmwareVectorEntry) == 16 ? 1 : -1];
typedef char NcmCheckLengthOffset[offsetof(NcmFirmwareVectorEntry, length) == 8 ? 1 : -1];

size_t NcmFirmwareSegmentCount(size_t imageBytes)
{
    if (imageBytes < NcmSblBytes || imageBytes > UINT32_MAX) {
        return 0;
    }
    return 1 + (imageBytes - 1) / NcmSegmentBytes;
}

size_t NcmStageFirmware(const void *image, size_t imageBytes,
                        const NcmDmaSegment *segments, size_t segmentCount,
                        NcmFirmwareVectorEntry *vector, size_t vectorCapacityEntries)
{
    const size_t count = NcmFirmwareSegmentCount(imageBytes);
    size_t i;

    if (!image || !segments || !vector || !count ||
        count > segmentCount || count > vectorCapacityEntries) {
        return 0;
    }

    for (i = 0; i < count; ++i) {
        const size_t remaining = imageBytes - i * NcmSegmentBytes;
        const size_t bytes = remaining < NcmSegmentBytes ? remaining : NcmSegmentBytes;
        if (!segments[i].cpuAddress || segments[i].capacity < bytes ||
            segments[i].deviceAddress % NcmDmaAlignment != 0 ||
            segments[i].deviceAddress > UINT64_MAX - (bytes - 1)) {
            return 0;
        }
    }

    for (i = 0; i < count; ++i) {
        const size_t offset = i * NcmSegmentBytes;
        const size_t remaining = imageBytes - offset;
        const size_t bytes = remaining < NcmSegmentBytes ? remaining : NcmSegmentBytes;
        memcpy(segments[i].cpuAddress, (const unsigned char *)image + offset, bytes);
        vector[i].deviceAddress = segments[i].deviceAddress;
        vector[i].length = bytes;
    }
    return count * sizeof(*vector);
}
