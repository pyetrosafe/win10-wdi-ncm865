#include "wdibss.h"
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
    NcmBeacon b = {0};
    uint8_t packet[36] = {0}, out[128];
    uint32_t n;
    b.bssid[0] = 2; b.bssid[5] = 1;
    b.channel = 1; b.frequency = 2412; b.rssi = -63;
    packet[0] = 0x80;
    memcpy(packet + 16, b.bssid, 6);
    assert(NcmWdiBuildBss(out, sizeof(out), &n, &b, packet, sizeof(packet), 70) == 0);
    assert(n == 78 && out[0] == 8 && out[2] == 74);
    assert(out[4] == 2 && out[6] == 6 && !memcmp(out + 8, b.bssid, 6));
    assert(out[14] == 10 && out[16] == 36 && !memcmp(out + 18, packet, 36));
    assert(out[54] == 11 && out[56] == 8 && out[58] == 0xc1 && out[62] == 70);
    assert(out[66] == 0x3a && out[68] == 8 && out[70] == 1 && out[74] == 1);
    b.channel = 149; b.frequency = 5745;
    assert(NcmWdiBuildBss(out, sizeof(out), &n, &b, packet, sizeof(packet), 70) == 0);
    assert(out[70] == 149 && out[74] == 2);
    b.channel = 1; b.frequency = 2412;
    memset(out, 0xa5, sizeof(out));
    assert(NcmWdiBuildBss(out, 77, &n, &b, packet, sizeof(packet), 70) != 0);
    assert(n == 0 && out[0] == 0xa5);
    assert(NcmWdiBuildBss(out, sizeof(out), &n, &b, packet, sizeof(packet), 101) != 0);
    b.frequency = 2437;
    assert(NcmWdiBuildBss(out, sizeof(out), &n, &b, packet, sizeof(packet), 70) != 0);
    b.frequency = 2412; packet[21] = 2;
    assert(NcmWdiBuildBss(out, sizeof(out), &n, &b, packet, sizeof(packet), 70) != 0);
    {
        uint8_t frame[128] = {0};
        uint8_t *rx = frame + 16, *mpdu = frame + 88;
        put32(frame, (120u << 16) | 2);
        put32(frame + 8, 0x7001); put32(frame + 12, 0x002c0044);
        put32(rx, 1); put32(rx + 16, 40); put32(rx + 44, (uint32_t)-63);
        put32(rx + 64, 2412); put32(frame + 84, 0x00110028);
        mpdu[0] = 0x80; mpdu[16] = 2; mpdu[21] = 1;
        mpdu[32] = 100; mpdu[36] = 0; mpdu[37] = 2;
        mpdu[38] = 'a'; mpdu[39] = 'b';
        assert(NcmWdiBuildBssFromWmi(out, sizeof(out), &n, frame, sizeof(frame), 70) == 0);
        assert(n == 82 && out[14] == 10 && out[16] == 40);
        assert(!memcmp(out + 18, mpdu, 40));
        assert(NcmWdiBuildBssIndication(out, sizeof(out), &n, 7,
                                        frame, sizeof(frame), 70) == 0);
        assert(n == 98 && out[0] == 7 && out[1] == 0 &&
               out[2] == 0 && out[4] == 0 && out[8] == 0 && out[12] == 0);
        assert(out[16] == 8 && out[18] == 78 && out[30] == 10);
        assert(NcmWdiBuildBssIndication(out, sizeof(out), &n, 0xffff,
                                        frame, sizeof(frame), 70) != 0 && n == 0);
        assert(NcmWdiBuildBssIndication(out, 97, &n, 7,
                                        frame, sizeof(frame), 70) != 0 && n == 0);
        mpdu[37] = 3;
        assert(NcmWdiBuildBssFromWmi(out, sizeof(out), &n, frame, sizeof(frame), 70) != 0);
        assert(n == 0);
    }
    puts("WDI BSS TLV serialization tests passed");
    return 0;
}
