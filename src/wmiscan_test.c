#include "wmiscan.h"
#include <assert.h>
#include <stdio.h>

static void Test11dDiscovery(void)
{
    uint32_t start[NcmWmi11dStartWords], stop[NcmWmi11dStopWords];
    uint32_t current[NcmWmiCurrentCountryWords];
    uint32_t country[] = {0x000c0002, 0, 0x3a002, 0x02640004, 0x5242, 0};
    const uint8_t *bytes = (const uint8_t *)country;
    NcmWmiBuild11dStart(start, 7);
    NcmWmiBuild11dStop(stop, 7);
    assert(start[0] == 0x0262000c && start[1] == 7 && start[2] == 600000 && !start[3]);
    assert(stop[0] == 0x02630004 && stop[1] == 7);
    assert(NcmWmiBuildCurrentCountry(current, 1, 0x5242) == 0);
    assert(current[0] == 0x025f0008 && current[1] == 1 && current[2] == 0x5242);
    assert(NcmWmiBuildCurrentCountry(current, 1, 0x3030) != 0);
    assert(NcmWmiBuildCurrentCountry(current, 1, 0x524232) != 0);
    assert(NcmWmi11dCountry(bytes, 20, 2) == 0x5242);
    assert(!NcmWmi11dCountry(bytes, 19, 2));
    assert(!NcmWmi11dCountry(bytes, 20, 1));
    country[2] = 0x3a001;
    assert(!NcmWmi11dCountry(bytes, 20, 2));
    country[2] = 0x3a002;
    country[4] = 0x3030;
    assert(!NcmWmi11dCountry(bytes, 20, 2));
    country[4] = 0x5242;
    country[0] = 0x00100202; /* Four-byte HTC trailer. */
    country[1] = 4;
    assert(NcmWmi11dCountry(bytes, sizeof(country), 2) == 0x5242);
    country[1]++;
    assert(!NcmWmi11dCountry(bytes, sizeof(country), 2));
}

static void TestScanEvent(void)
{
    uint32_t frame[] = {0x00200002, 0, 0x3001, 0x00240018,
                        NcmScanStarted, 0, 2447, 1, 0xa001, 0, 0};
    const uint8_t *bytes = (const uint8_t *)frame;
    NcmWmiScanEvent event;
    assert(NcmWmiParseScanEvent(bytes, 40, 2, 1, 0xa001, 0, &event) == 0);
    assert(event.type == NcmScanStarted && !event.reason && event.frequency == 2447);
    assert(NcmWmiParseScanEvent(bytes, 39, 2, 1, 0xa001, 0, &event) != 0);
    assert(NcmWmiParseScanEvent(bytes, 40, 1, 1, 0xa001, 0, &event) != 0);
    assert(NcmWmiParseScanEvent(bytes, 40, 2, 2, 0xa001, 0, &event) != 0);
    assert(NcmWmiParseScanEvent(bytes, 40, 2, 1, 0xa000, 0, &event) != 0);
    assert(NcmWmiParseScanEvent(bytes, 40, 2, 1, 0xa001, 1, &event) != 0);
    frame[3] = 0x0024001c;
    assert(NcmWmiParseScanEvent(bytes, 40, 2, 1, 0xa001, 0, &event) != 0);
    frame[3] = 0x00240018;
    frame[0] = 0x00240202;
    frame[1] = 4;
    frame[4] = NcmScanCompleted;
    frame[5] = 1;
    assert(NcmWmiParseScanEvent(bytes, sizeof(frame), 2, 1, 0xa001, 0, &event) == 0);
    assert(event.type == NcmScanCompleted && event.reason == 1);
    frame[1] = 8;
    assert(NcmWmiParseScanEvent(bytes, sizeof(frame), 2, 1, 0xa001, 0, &event) != 0);
}

static void TestVht80Policy(void)
{
    uint32_t event[] = {0x00640002, 0, 0x3a001, 0x02610038,
                        0, 0, 0x3030, 1, 0, 0, 0, 1, 20, 40, 20, 80, 0, 2,
                        0x00120020, 0x0260000c, (5250u << 16) | 5170, (20u << 16) | 80, 0,
                        0x0260000c, (5650u << 16) | 5570, (20u << 16) | 80, 1u << 3};
    const uint8_t *bytes = (const uint8_t *)event;
    uint32_t power = 0, restrictions = 0;
    assert(NcmWmiRegDomain(bytes, sizeof(event)) == 0x3030);
    assert(!NcmWmiRegDomain(bytes, 71));
    event[6] = 0x5232;
    assert(!NcmWmiRegDomain(bytes, sizeof(event)));
    event[6] = 0x5242;
    assert(NcmWmiRegDomain(bytes, sizeof(event)) == 0x5242);
    assert(!NcmWmiMatchesRegionalRules(bytes, sizeof(event), 0x5242));
    event[20] = (2482u << 16) | 2402;
    assert(NcmWmiMatchesRegionalRules(bytes, sizeof(event), 0x5242));
    assert(!NcmWmiMatchesRegionalRules(bytes, sizeof(event) - 1, 0x5242));
    assert(!NcmWmiMatchesRegionalRules(bytes, sizeof(event), 0x5355));
    event[24] = (2452u << 16) | 2437;
    assert(NcmWmiRegAllowsStaTx(bytes, sizeof(event), 2447, &power) != 0);
    event[26] = 0;
    event[25] = (12u << 16) | 20;
    assert(NcmWmiRegAllowsStaTx(bytes, sizeof(event), 2447, &power) == 0 && power == 12);
    event[25] = (12u << 16) | 10;
    assert(NcmWmiRegAllowsStaTx(bytes, sizeof(event), 2447, &power) != 0);
    event[20] = (5250u << 16) | 5170;
    event[24] = (5650u << 16) | 5570;
    event[25] = (20u << 16) | 80;
    event[26] = 1u << 3;
    event[6] = 0x3030;
    assert(NcmWmiVht80Policy(bytes, sizeof(event), 5180, 5210, &power, &restrictions) == NcmVht80Candidate);
    assert(power == 20);
    assert(NcmWmiVht80Policy(bytes, sizeof(event), 5640, 5610, 0, &restrictions) == NcmVht80Restricted);
    assert(restrictions == (1u << 3));
    event[26] |= (1u << 1) | (1u << 9);
    assert(NcmWmiVht80Policy(bytes, sizeof(event), 5640, 5610, 0, &restrictions) == NcmVht80Restricted);
    assert(restrictions == ((1u << 1) | (1u << 3) | (1u << 9)));
    event[26] = 1u << 3;
    assert(NcmWmiVht80Policy(bytes, sizeof(event), 5220, 5230, 0, &restrictions) == NcmVht80Unavailable);
    assert(restrictions == 0);
    assert(NcmWmiVht80Policy(bytes, sizeof(event) - 1, 5180, 5210, 0, &restrictions) == NcmVht80Unavailable);
    event[15] = 40;
    assert(NcmWmiVht80Policy(bytes, sizeof(event), 5180, 5210, 0, &restrictions) == NcmVht80Unavailable);
    event[15] = 80;
    event[20] = (5249u << 16) | 5170;
    assert(NcmWmiVht80Policy(bytes, sizeof(event), 5180, 5210, 0, &restrictions) == NcmVht80Unavailable);
    event[20] = (5250u << 16) | 5170;
    event[24] = (5250u << 16) | 5230;
    assert(NcmWmiVht80Policy(bytes, sizeof(event), 5180, 5210, 0, &restrictions) == NcmVht80Restricted);
    event[26] = 1u << 7;
    assert(NcmWmiVht80Policy(bytes, sizeof(event), 5180, 5210, 0, &restrictions) == NcmVht80Unavailable);
    assert(restrictions == (1u << 7));
    event[26] = 1u << 1;
    assert(NcmWmiVht80Policy(bytes, sizeof(event), 5180, 5210, 0, &restrictions) == NcmVht80Restricted);
    event[26] = 0;
    event[25] = (12u << 16) | 80;
    assert(NcmWmiVht80Policy(bytes, sizeof(event), 5180, 5210, &power, &restrictions) == NcmVht80Candidate);
    assert(power == 12);
}

int main(void)
{
    Test11dDiscovery();
    uint32_t list[NcmScanListWords], scan[NcmScanStartWords], power;
    uint32_t p[NcmScanChannels], i;
    uint32_t event[] = {0x00540002,0,0x3a001,0x02610038,
                        0,0,0x3030,2,0,108,0,0,0,40,2,160,2,4,
                        0x00120010,0x0260000c,
                        (2472u << 16) | 2402, (20u << 16) | 40, 0};
    TestVht80Policy();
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
    {
        NcmScanChannel channels[NcmScanMaxChannels];
        uint32_t newScan[NcmScanFullStartWords], batch[NcmScanListBatchWords], count;
        event[20] = (5855u << 16) | 5170;
        event[22] = 2; /* passive scanning permitted on a no-initiate-radiation rule */
        count = NcmWmiSelectScanChannels((const uint8_t *)event, sizeof(event), channels);
        assert(count == 25 && channels[0].frequency == 5180 && channels[24].frequency == 5825);
        assert(!NcmWmiBuildScanListBatch(batch, NcmScanListBatchWords, 1, channels, count, 1));
        assert(NcmWmiBuildScanListBatch(batch, NcmScanListBatchWords, 1, channels, 17, 1)
               == 5 + 17 * 7);
        assert(batch[2] == 1 && batch[6] == 5180 && batch[9] == 0x80);
        assert(NcmWmiBuildRuntimeScan(newScan, NcmScanFullStartWords, channels, count, 4000)
               == 46 + count);
        assert(newScan[15] == 1 && newScan[13] == 4000 && newScan[41 + count - 1] == 5825);
        event[20] = (5330u << 16) | 5250;
        event[22] = (1u << 1) | (1u << 3);
        count = NcmWmiSelectScanChannels((const uint8_t *)event, sizeof(event), channels);
        assert(count == 4 && channels[0].frequency == 5260 && channels[0].radar);
        assert(NcmWmiBuildScanListBatch(batch, NcmScanListBatchWords, 1, channels, count, 0)
               == 5 + count * 7);
        assert(batch[9] == 0x480);
        event[22] = 1;
        assert(!NcmWmiSelectScanChannels((const uint8_t *)event, sizeof(event), channels));
    }
    TestScanEvent();
    puts("WMI passive scan planning tests passed");
    return 0;
}
