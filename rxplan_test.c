#include "rxplan.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    NcmDpLinkAddress ring[8];
    NcmRxRecord records[4];
    uint64_t spt[512] = {0};
    assert(NcmRxPrepare(ring, 8, records, spt, 4, 0x400000, 2048, 256, 6) == 0);
    assert(ring[0].addressLow == 0x400000 && ring[0].addressInfo == 0x20000600);
    assert(ring[3].addressLow == 0x401800 && records[3].cookie == 0x20003);
    assert(spt[3] == (uint64_t)(uintptr_t)&records[3]);
    assert(ring[4].addressLow == 0 && ring[4].addressInfo == 0);
    assert(NcmRxFindRecord(records, 4, &ring[3], spt[3]) == 3);
    assert(NcmRxFindRecord(records, 4, &ring[3], 0) == 3);
    assert(NcmRxFindRecord(records, 4, &ring[3], spt[2]) < 0);
    assert(NcmRxFindRecord(records, 3, &ring[3], 0) < 0);
    assert(NcmRxFindRecord(records, 4, &ring[4], 0) < 0);
    ring[3].addressInfo ^= 1u << 21; /* cookie from a different SPT */
    assert(NcmRxFindRecord(records, 4, &ring[3], 0) < 0);
    ring[3].addressInfo ^= 1u << 21;
    ring[3].addressLow ^= 128;
    assert(NcmRxFindRecord(records, 4, &ring[3], 0) < 0);
    assert(NcmRxPrepare(ring, 4, records, spt, 4, 0x400000, 2048, 256, 6) != 0);
    assert(NcmRxPrepare(ring, 8, records, spt, 4, 0x400001, 2048, 256, 6) != 0);
    assert(NcmRxPrepare(ring, 8, records, spt, 4, (UINT64_C(1)<<40)-2048,
                        2048, 256, 6) != 0);
    puts("RX descriptor preparation tests passed");
    return 0;
}
