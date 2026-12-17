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
    {
        uint8_t wide[156] = {0};
        const uint8_t vht[] = {
            191, 12, 0, 0, 0, 0, 0xfa, 0xff, 0, 0, 0xf9, 0xff, 0, 0,
            192, 5, 1, 122, 0, 0xfc, 0xff
        };
        memcpy(wide, f, sizeof(f));
        memcpy(wide + 128, vht, sizeof(vht));
        put32(wide, (148u << 16) | 2);
        put32(wide + 16, 128);
        put32(wide + 32, 61);
        put32(wide + 80, 5640);
        put32(wide + 84, 0x00110044);
        assert(NcmWmiParseBeacon(wide, sizeof(wide), &b) == 0);
        assert(b.vht80.centerMhz == 5610 && b.vht80.rxMcsMap == 0xfffa &&
               b.vht80.txMcsMap == 0xfff9);
        wide[146] = 114; /* Revised contiguous 160 MHz; keep its primary 80 MHz. */
        assert(NcmWmiParseBeacon(wide, sizeof(wide), &b) == 0 && b.vht80.centerMhz == 5610);
        wide[146] = 130; /* Invalid contiguous center for this primary block. */
        assert(NcmWmiParseBeacon(wide, sizeof(wide), &b) == 0 && !b.vht80.centerMhz);
        wide[144] = 2; /* Original contiguous 160 MHz encoding. */
        wide[145] = 114;
        wide[146] = 0;
        assert(NcmWmiParseBeacon(wide, sizeof(wide), &b) == 0 && b.vht80.centerMhz == 5610);
        put32(wide + 16, 100);
        put32(wide + 80, 5500);
        assert(NcmWmiParseBeacon(wide, sizeof(wide), &b) == 0 && b.vht80.centerMhz == 5530);
        put32(wide + 16, 140);
        put32(wide + 80, 5700);
        assert(NcmWmiParseBeacon(wide, sizeof(wide), &b) == 0 && !b.vht80.centerMhz);
        put32(wide + 16, 128);
        put32(wide + 80, 5640);
        wide[146] = 122; /* There is no second segment in this encoding. */
        assert(NcmWmiParseBeacon(wide, sizeof(wide), &b) == 0 && !b.vht80.centerMhz);
        wide[144] = 1;
        wide[146] = 0;
        wide[145] = 138; /* Primary does not belong to this block. */
        assert(NcmWmiParseBeacon(wide, sizeof(wide), &b) == 0 && !b.vht80.centerMhz);
        wide[145] = 122;
        wide[134] = 0xff; /* No first spatial stream. */
        assert(NcmWmiParseBeacon(wide, sizeof(wide), &b) == 0 && !b.vht80.centerMhz);
        wide[134] = 0xfa;
        put32(wide + 80, 5620);
        assert(NcmWmiParseBeacon(wide, sizeof(wide), &b) == 0 && !b.vht80.centerMhz);
        put32(wide + 80, 5640);
        memcpy(wide + 149, vht + 14, 7);
        put32(wide + 32, 68);
        assert(NcmWmiParseBeacon(wide, sizeof(wide), &b) == 0 && !b.vht80.centerMhz);
    }
    puts("WMI beacon parser tests passed");
    return 0;
}
