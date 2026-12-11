#include "rxplan.h"

int NcmRxPrepare(NcmDpLinkAddress *ring, uint32_t ringEntries,
                 NcmRxRecord *records, uint64_t *spt, uint32_t count,
                 uint64_t buffersDevice, uint32_t bufferBytes,
                 uint32_t pptIndex, uint32_t returnManager)
{
    uint64_t total;
    uint32_t i, cookie;
    NcmDpLinkAddress entry;

    if (!ring || !records || !spt || !count || count > 512 ||
        ringEntries < 2 || (ringEntries & (ringEntries - 1)) ||
        count >= ringEntries || !buffersDevice || (buffersDevice & 127) ||
        !bufferBytes || (bufferBytes & 127) || pptIndex >= 2048 ||
        returnManager > 15)
        return -1;
    total = (uint64_t)count * bufferBytes;
    if (buffersDevice >= (UINT64_C(1) << 40) ||
        total > (UINT64_C(1) << 40) - buffersDevice)
        return -1;
    for (i = 0; i < ringEntries; ++i) {
        ring[i].addressLow = 0;
        ring[i].addressInfo = 0;
    }
    for (i = 0; i < count; ++i) {
        cookie = (pptIndex << 9) | i;
        if (NcmDpEncodeLinkAddress(&entry, buffersDevice + (uint64_t)i * bufferBytes,
                                   cookie, returnManager))
            return -1;
        records[i].deviceAddress = buffersDevice + (uint64_t)i * bufferBytes;
        records[i].cookie = cookie;
        records[i].bytes = bufferBytes;
        spt[i] = (uint64_t)(uintptr_t)&records[i];
        ring[i] = entry;
    }
    return 0;
}
