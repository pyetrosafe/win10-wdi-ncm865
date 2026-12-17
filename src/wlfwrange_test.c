#include "wlfwrange.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    NcmWlfwRange r[2] = {
        {0x10000000, 0x1000000, 0x10810000, 0x6f0000},
        {0x10000000, 0x1000000, 0x10000000, 0x810000}
    };
    assert(!NcmWlfwValidateRanges(r, 2));
    r[0].address = 0x10800000;
    assert(NcmWlfwValidateRanges(r, 2));
    r[0].address = 0x10810001;
    assert(NcmWlfwValidateRanges(r, 2));
    r[0].address = 0x11000000;
    assert(NcmWlfwValidateRanges(r, 2));
    r[0].address = 0x10810000;
    r[0].allocation = UINT64_MAX - 2;
    assert(NcmWlfwValidateRanges(r, 2));
    r[0].allocation = 0x10000000;
    r[0].size = 0;
    assert(NcmWlfwValidateRanges(r, 2));
    r[0].allocation = 0xffff0000;
    r[0].allocationBytes = 0x20000;
    r[0].address = 0xffff0000;
    r[0].size = 0x10000;
    assert(!NcmWlfwValidateRanges(r, 1));
    r[0].size = 0x10001;
    assert(NcmWlfwValidateRanges(r, 1));
    assert(NcmWlfwValidateRanges(r, 0));
    assert(NcmWlfwValidateRanges(r, 9));
    puts("WLFW DMA range validation tests passed");
    return 0;
}
