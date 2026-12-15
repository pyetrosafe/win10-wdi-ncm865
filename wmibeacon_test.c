#include "wmibeacon.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

int main(void)
{
    uint8_t f[128] = {0};
    NcmBeacon b;
    uint32_t offset = 0, length = 0;
    uint8_t *rx = f + 16, *packet = f + 88;
    put32(f, (120u << 16) | 2);
    put32(f + 8, 0x7001); put32(f + 12, 0x002c0044);
    put32(rx, 1); put32(rx + 16, 40); put32(rx + 44, (uint32_t)-60);
    put32(rx + 64, 2412); put32(f + 84, 0x00110028);
    packet[0] = 0x80; packet[16] = 2; packet[21] = 1;
    packet[32] = 100; packet[34] = 0x11;
    packet[36] = 0; packet[37] = 2; packet[38] = 'a'; packet[39] = 'b';
    assert(NcmWmiParseBeacon(f, sizeof(f), &b) == 0);
    assert(NcmWmiParseBeaconEx(f, sizeof(f), &b, &offset, &length) == 0);
    assert(offset == 88 && length == 40);
    assert(b.ssidBytes == 2 && !memcmp(b.ssid, "ab", 2));
    assert(b.frequency == 2412 && b.channel == 1 && b.rssi == -60);
    assert(b.beaconInterval == 100 && b.capabilities == 0x11);
    {
        NcmMgmtRx frame;
        packet[0] = 0xb0;
        put32(rx + 16, 30);
        assert(NcmWmiParseMgmtRx(f, sizeof(f), &frame) == 0);
        assert(frame.offset == 88 && frame.bytes == 30 && frame.frequency == 2412);
        assert(NcmWmiParseBeacon(f, sizeof(f), &b) != 0);
        packet[0] = 0x08;
        assert(NcmWmiParseMgmtRx(f, sizeof(f), &frame) != 0);
        packet[0] = 0x80;
        put32(rx + 16, 40);
    }
    packet[37] = 3;
    assert(NcmWmiParseBeacon(f, sizeof(f), &b) != 0);
    packet[37] = 2; packet[16] = 1;
    assert(NcmWmiParseBeacon(f, sizeof(f), &b) != 0);
    packet[16] = 2;
    put32(rx + 20, 1);
    assert(NcmWmiParseBeacon(f, sizeof(f), &b) != 0);
    put32(rx + 20, 0);
    put32(rx + 16, 41);
    assert(NcmWmiParseBeacon(f, sizeof(f), &b) != 0);
    put32(rx + 16, 40);
    assert(NcmWmiParseBeacon(f, sizeof(f) - 1, &b) != 0);
    {
        uint8_t secured[152] = {0};
        const uint8_t rsn[] = {1,0,0,0x0f,0xac,4,1,0,0,0x0f,0xac,4,
                               1,0,0,0x0f,0xac,2,0,0};
        memcpy(secured, f, sizeof(f));
        put32(secured, (144u << 16) | 2);
        put32(secured + 16 + 16, 62);
        put32(secured + 84, 0x00110040);
        secured[128] = 48; secured[129] = sizeof(rsn);
        memcpy(secured + 130, rsn, sizeof(rsn));
        assert(NcmWmiParseBeacon(secured, sizeof(secured), &b) == 0);
        assert(b.hasRsn && b.rsnValid && b.rsn.groupCcmp &&
               b.rsn.pairwiseCcmp && b.rsn.akmPsk);
        secured[130] = 2; /* Unknown RSN version remains discoverable. */
        assert(NcmWmiParseBeacon(secured, sizeof(secured), &b) == 0);
        assert(b.hasRsn && !b.rsnValid);
    }
    puts("WMI beacon parser tests passed");
    return 0;
}
