#include "wmimgmt.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    uint32_t cmd[32], n, status, pdev, i;
    uint8_t packet[80], event[] = {2,0,20,0,0,0,0,0, 6,0x70,0,0,
                                    12,0,0xa7,1, 7,0,0,0, 1,0,0,0, 2,0,0,0};
    for (i = 0; i < sizeof(packet); ++i) packet[i] = (uint8_t)i;
    assert(NcmWmiBuildMgmtTx(cmd, 32, &n, 3, 7, 0, 0x123456788000ULL,
                             packet, sizeof(packet)) == 0);
    assert(n == 26 && cmd[0] == 0x01a60020 && cmd[1] == 3 && cmd[2] == 7);
    assert(cmd[4] == 0x56788000 && cmd[5] == 0x1234 && cmd[6] == 80);
    assert(cmd[7] == 64 && cmd[9] == 0x00110040 && !memcmp(cmd + 10, packet, 64));
    assert(NcmWmiBuildMgmtTx(cmd, 32, &n, 3, 0, 0, 1, packet, 25) != 0 && n == 0);
    assert(NcmWmiBuildMgmtTx(cmd, 15, &n, 3, 7, 0, 1, packet, 25) != 0 && n == 0);
    assert(NcmWmiBuildMgmtTx(cmd, 32, &n, 3, 7, 0, 1, packet, 25) == 0);
    assert(n == 17 && cmd[9] == 0x00110019 && ((uint8_t *)(cmd + 10))[25] == 0);
    assert(NcmWmiMatchMgmtTxCompletion(event, sizeof(event), 2, 7, &status, &pdev) == 0);
    assert(status == 1 && pdev == 2);
    assert(NcmWmiMatchMgmtTxCompletion(event, sizeof(event), 2, 0, &status, &pdev) != 0);
    assert(NcmWmiMatchMgmtTxCompletion(event, sizeof(event)-1, 2, 7, &status, &pdev) != 0);
    event[16] = 8;
    assert(NcmWmiMatchMgmtTxCompletion(event, sizeof(event), 2, 7, &status, &pdev) != 0);
    puts("WMI management TX serialization tests passed");
    return 0;
}
