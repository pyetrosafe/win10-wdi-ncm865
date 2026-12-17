#include "wmiinit.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    uint32_t services[37] = {0x008c0002, 0, 1, 0x00200000, 0x00100080};
    uint32_t phy[36] = {0x00880002, 0, 1, 0x00200080};
    const uint8_t *ready = (const uint8_t *)services;
    uint32_t words[NcmWmiInitWords];
    uint32_t status[NcmWmiProbeStatusCount] = {0};
    uint32_t ack[NcmWmiProbeAckCount] = {1, 1, 1, 1};
    uint32_t i;
    phy[15] = (5u << 23) | (1u << 5);
    assert(NcmWmiBaseVhtCapabilities((const uint8_t *)phy, sizeof(phy)) == phy[15]);
    assert(!NcmWmiBaseVhtCapabilities((const uint8_t *)phy, sizeof(phy) - 1));
    phy[0] |= 0x200;
    phy[1] = 4;
    assert(!NcmWmiBaseVhtCapabilities((const uint8_t *)phy, sizeof(phy)));
    assert(!NcmWmiSupports11d(ready, sizeof(services)));
    services[34] = 1u << 2; /* Service 118, word 29, bit 2. */
    assert(NcmWmiSupports11d(ready, sizeof(services)));
    assert(!NcmWmiSupports11d(ready, sizeof(services) - 1));
    services[2] = 2;
    assert(!NcmWmiSupports11d(ready, sizeof(services)));
    services[2] = 1;
    services[4] = 0x0010007c;
    assert(!NcmWmiSupports11d(ready, sizeof(services)));
    assert(NcmWmiProbeComplete(status, ack));
    assert(!NcmWmiProbeComplete(NULL, ack));
    assert(!NcmWmiProbeComplete(status, NULL));
    for (i = 0; i < NcmWmiProbeStatusCount; ++i) {
        status[i] = 0x103; /* STATUS_PENDING is not completion. */
        assert(!NcmWmiProbeComplete(status, ack));
        status[i] = 0;
    }
    for (i = 0; i < NcmWmiProbeAckCount; ++i) {
        ack[i] = 0;
        assert(!NcmWmiProbeComplete(status, ack));
        ack[i] = 2;
        assert(!NcmWmiProbeComplete(status, ack));
        ack[i] = 1;
    }
    assert(NcmWmiBuildInit(words, NcmWmiInitWords, 2, 0, 1) == 0);
    assert(words[0] == 0x004a001c && words[7] == 0);
    assert(words[8] == 0x004b0120 && words[9] == 4);
    assert(words[16] == 3 && words[17] == 3);
    assert(words[52] == 0x20 && words[76] == 0x200);
    assert(words[77] == 0x10 && words[81] == 0x00120000);
    assert(NcmWmiBuildInit(words, NcmWmiInitWords - 1, 2, 0, 0) != 0);
    assert(NcmWmiBuildInit(words, NcmWmiInitWords, 2, 1, 0) != 0);
    assert(NcmWmiBuildInit(words, NcmWmiInitWords, 0, 0, 0) != 0);
    assert(NcmWmiBuildInit(words, NcmWmiInitWords, 9, 0, 0) != 0);
    puts("WMI init serialization tests passed");
    return 0;
}
