#include "rxplan.h"

enum { RxSptEntries = 512 };

int NcmRxPrepare(NcmDpLinkAddress *ring, uint32_t ringEntries,
                 NcmRxRecord *records, uint64_t *spt, uint32_t count,
                 uint64_t buffersDevice, uint32_t bufferBytes,
                 uint32_t pptIndex, uint32_t returnManager)
{
    uint64_t total;
    uint32_t i, cookie;
    NcmDpLinkAddress entry;

    if (!ring || !records || !spt || !count || count > RxSptEntries ||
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

int NcmRxFindRecord(const NcmRxRecord *records, uint32_t count,
                     const NcmDpLinkAddress *address, uint64_t convertedAddress)
{
    uint32_t cookie, index;
    uint64_t deviceAddress;
    const NcmRxRecord *record;
    if (!records || !address || !count || count > RxSptEntries)
        return -1;
    cookie = address->addressInfo >> 12;
    index = cookie & (RxSptEntries - 1);
    if (index >= count)
        return -1;
    record = &records[index];
    deviceAddress = address->addressLow | ((uint64_t)(address->addressInfo & 0xff) << 32);
    if (!deviceAddress || !record->bytes ||
        record->cookie != cookie || record->deviceAddress != deviceAddress ||
        (convertedAddress && convertedAddress != (uint64_t)(uintptr_t)record))
        return -1;
    return (int)index;
}

int NcmRxDescribeReo(const uint32_t descriptor[NcmReoDestinationWords],
                      const NcmRxRecord *records, uint32_t count, uint32_t *bytes)
{
    NcmDpLinkAddress address;
    uint64_t converted;
    uint32_t length;
    int slot;
    if (!descriptor || !bytes || (descriptor[7] & 0x1fff) != 2 ||
        (descriptor[4] & 0x20007) != 3)
        return -1;
    address.addressLow = descriptor[0];
    address.addressInfo = descriptor[1];
    converted = descriptor[5] | ((uint64_t)descriptor[6] << 32);
    slot = NcmRxFindRecord(records, count, &address, converted);
    length = (descriptor[4] >> 3) & 0x3fff;
    if (slot < 0 || !length || length > records[slot].bytes)
        return -1;
    *bytes = length;
    return slot;
}
