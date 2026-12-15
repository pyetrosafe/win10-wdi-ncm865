#include "wmiscan.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    uint32_t list[NcmScanListWords], scan[NcmScanStartWords], power;
    uint32_t p[NcmScanChannels], i;
    uint32_t event[] = {0x00540002,0,0x3a001,0x02610038,
                        0,0,0x3030,2,0,108,0,0,0,40,2,160,2,4,
                        0x00120010,0x0260000c,
                        (2472u << 16) | 2402, (20u << 16) | 40, 0};
    assert(NcmWmiRegAllows((const uint8_t *)event, sizeof(event), 2412, &power) == 0);
    assert(power == 20);
    assert(NcmWmiRegAllowsStaTx((const uint8_t *)event, sizeof(event), 2412, &power) == 0);
    event[22] = 1u << 1;
    assert(NcmWmiRegAllows((const uint8_t *)event, sizeof(event), 2412, &power) == 0);
    assert(NcmWmiRegAllowsStaTx((const uint8_t *)event, sizeof(event), 2412, &power) != 0);
    event[22] = 1u << 11;
    assert(NcmWmiRegAllowsStaTx((const uint8_t *)event, sizeof(event), 2412, &power) != 0);
    event[22] = 0;
    for (i = 0; i < NcmScanChannels; ++i) {
        assert(NcmWmiRegAllows((const uint8_t *)event, sizeof(event), 2412 + i * 5, &p[i]) == 0);
        assert(p[i] == 20);
    }
    assert(NcmWmiRegAllows((const uint8_t *)event, sizeof(event), 2484, &power) != 0);
    event[22] = 1;
    assert(NcmWmiRegAllows((const uint8_t *)event, sizeof(event), 2412, &power) != 0);
    assert(NcmWmiBuildScanList(list, NcmScanListWords, 1, p) == 0);
    assert(list[0] == 0x004f000c && list[4] == 0x00120130 && list[6] == 2412);
    assert(list[9] == 0x81 && list[75] == 0x00500018 && list[76] == 2462);
    assert(NcmWmiBuildPassiveScan(scan, NcmScanStartWords) == 0);
    assert(scan[0] == 0x004d009c && scan[1] == 0xa000 &&
           scan[15] == 1 && scan[17] == NcmScanChannels);
    assert(scan[40] == 0x0010002c && scan[51] == 2462 && scan[56] == 0x00110000);
    puts("WMI passive scan planning tests passed");
    return 0;
}
