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
    assert(NcmWmiFindSinglePdev((const uint8_t *)event, sizeof(event), &pdev) == 0);
    assert(pdev == 1);
    assert(NcmWmiFindSinglePdev((const uint8_t *)event, sizeof(event) - 1, &pdev) != 0);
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
    assert(NcmWmiBuildStaVdevStart(out, NcmWmiVdevStartWords, 2447, 40, 100, 1, 2) == 0);
    assert(out[33] == 1 && out[34] == 0x00282800);
    assert(NcmWmiBuildPassiveVdevStart(out, NcmWmiVdevStartWords,
                                       2448, 40, 100, 1, 2) != 0);
    assert(NcmWmiBuildPassiveVdevStart(out, NcmWmiVdevStartWords - 1,
                                       2447, 40, 100, 1, 2) != 0);
    puts("WMI station creation serialization tests passed");
    return 0;
}
