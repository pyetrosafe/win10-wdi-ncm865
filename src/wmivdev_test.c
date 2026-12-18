#include "wmivdev.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    uint32_t out[NcmWmiVdevStartWords];
    uint8_t mac[] = {2, 0x12, 0x34, 0x56, 0x78, 0x9a};
    uint32_t pdev = 0;
    uint32_t event[] = {0x00200002, 0, 0x4009, 0x00120018,
                        0x02100014, 0, 1, 0, 0, 3};
    uint32_t sgi = 1;
    uint32_t bands[21] = {0x004c0002, 0, 0x4009, 0x00120044,
                          0x02100040, 0, 1, 0, 0, 3};
    uint32_t htEvent[] = {0x002c0002, 0, 0x4009, 0x00120024,
                          0x02100020, 0, 1, 0, 0, 1, 0, 0, 3};
    assert(NcmWmiFindSinglePdev((const uint8_t *)event, sizeof(event), &pdev, &sgi) == 0);
    assert(sgi == 0);
    assert(pdev == 1);
    assert(NcmWmiFindSinglePdev((const uint8_t *)event, sizeof(event) - 1, &pdev, &sgi) != 0);
    assert(NcmWmiFindSinglePdev((const uint8_t *)htEvent, sizeof(htEvent), &pdev, &sgi) == 0 && sgi == 1);
    htEvent[12] = 1;
    bands[20] = 3;
    assert(!NcmWmiFindBandPdev((const uint8_t *)bands, sizeof(bands), &pdev, &sgi, 1) && sgi);
    assert(!NcmWmiFindSinglePdev((const uint8_t *)bands, sizeof(bands), &pdev, &sgi) && !sgi);
    bands[9] = 1;
    assert(!NcmWmiFindBandPdev((const uint8_t *)bands, sizeof(bands), &pdev, &sgi, 1) && !sgi);
    assert(!NcmWmiFindBandPdev((const uint8_t *)event, sizeof(event), &pdev, &sgi, 1) && !sgi);
    assert(NcmWmiFindSinglePdev((const uint8_t *)htEvent, sizeof(htEvent), &pdev, &sgi) == 0 && sgi == 0);
    assert(NcmWmiBuildStation(out, NcmWmiVdevCreateWords, mac, 1, 2) == 0);
    assert(out[0] == 0x0056002c && out[2] == 2);
    assert(out[4] == 0x56341202 && out[5] == 0x9a78);
    assert(out[6] == 2 && out[7] == 1 && out[11] == 0xff);
    assert(out[12] == 0x00120020 && out[13] == 0x019b000c);
    assert(out[15] == 2 && out[18] == 1 && out[20] == 2);
    mac[0] = 3;
    assert(NcmWmiBuildStation(out, NcmWmiVdevCreateWords, mac, 1, 2) != 0);
    assert(NcmWmiBuildStation(out, NcmWmiVdevCreateWords - 1, mac, 1, 2) != 0);
    assert(NcmWmiBuildPassiveVdevStart(out, NcmWmiVdevStartWords,
                                       2447, 40, 100, 1, 2) == 0);
    assert(out[0] == 0x00580070 && out[3] == 100 && out[4] == 1 &&
           out[5] == 8 && out[19] == 2 && out[20] == 2);
    assert(out[28] == 0xffffffff && out[29] == 0x00500018 &&
           out[30] == 2447 && out[31] == 2447 && out[33] == 0x81);
    assert(out[34] == 0x00282800 && out[35] == 0x2800 && out[36] == 0x00120000);
    {
        uint32_t rules[] = {0x00640002, 0, 0x3a001, 0x02610038,
                            0, 0, 0x3030, 1, 0, 0, 0, 1, 20, 40, 20, 80, 1, 1,
                            0x00120020, 0x0260000c, (2472u << 16) | 2402, (20u << 16) | 40, 0,
                            0x0260000c, (5250u << 16) | 5170, (17u << 16) | 80, 0};
        const uint8_t *reg = (const uint8_t *)rules;
        assert(NcmWmiBuildStaVdevStart(out, NcmWmiVdevStartWords, reg, sizeof(rules),
                                        5180, 5210, 100, 1, 2) == 0);
        assert(out[30] == 5180 && out[31] == 5210 && out[32] == 0 && out[33] == 0x180a);
        assert(out[34] == 0x00222200 && out[35] == 0x2200);
        assert(NcmWmiBuildStaVdevStart(out, NcmWmiVdevStartWords, reg, sizeof(rules),
                                        5180, 5290, 100, 1, 2) != 0);
        rules[26] = 1u << 3;
        assert(NcmWmiBuildStaVdevStart(out, NcmWmiVdevStartWords, reg, sizeof(rules),
                                        5180, 5210, 100, 1, 2) != 0);
        rules[26] = 1u << 1;
        assert(NcmWmiBuildStaVdevStart(out, NcmWmiVdevStartWords, reg, sizeof(rules),
                                        5180, 5210, 100, 1, 2) != 0);
        assert(NcmWmiBuildStaVdevStart(out, NcmWmiVdevStartWords, reg, sizeof(rules),
                                        2447, 0, 100, 1, 2) == 0);
    }
    assert(out[2] == 0 && out[33] == 1 && out[34] == 0x00282800);
    assert(NcmWmiBuildPassiveVdevStart(out, NcmWmiVdevStartWords,
                                       2448, 40, 100, 1, 2) != 0);
    assert(NcmWmiBuildPassiveVdevStart(out, NcmWmiVdevStartWords - 1,
                                       2447, 40, 100, 1, 2) != 0);
    {
        uint32_t reply[] = {0x00180002, 0, 0x5001, 0x00280010, 0, 0, 0, 0};
        uint32_t request, status;
        const uint8_t *frame = (const uint8_t *)reply;
        assert(!NcmWmiParseVdevStartResponse(frame, sizeof(reply), 2, 0, &request, &status));
        assert(request == 0 && status == 0);
        reply[5] = 1;
        reply[7] = 4;
        assert(!NcmWmiParseVdevStartResponse(frame, sizeof(reply), 2, 0, &request, &status));
        assert(request == 1 && status == 4);
        assert(NcmWmiParseVdevStartResponse(frame, sizeof(reply), 2, 1, &request, &status));
        assert(NcmWmiParseVdevStartResponse(frame, sizeof(reply) - 1, 2, 0, &request, &status));
        reply[3] = 0x00280014;
        assert(NcmWmiParseVdevStartResponse(frame, sizeof(reply), 2, 0, &request, &status));
    }
    puts("WMI station creation serialization tests passed");
    return 0;
}
