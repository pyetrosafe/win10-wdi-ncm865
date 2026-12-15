#include "wdiconnect.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void Put16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void Put32(uint8_t *p, uint32_t v) { Put16(p, (uint16_t)v); Put16(p + 2, (uint16_t)(v >> 16)); }
int main(void)
{
    uint8_t f[82] = {0};
    NcmWdiConnectBss out;
    Put16(f, 0x34); Put16(f + 2, 78);
    Put16(f + 4, 2); Put16(f + 6, 6); f[8] = 2; f[13] = 1;
    Put16(f + 14, 0xb); Put16(f + 16, 8); Put32(f + 18, (uint32_t)-55);
    Put32(f + 22, 80);
    Put16(f + 26, 0x3a); Put16(f + 28, 8); Put32(f + 30, 8); Put32(f + 34, 1);
    Put16(f + 38, 0x0a); Put16(f + 40, 36); f[42] = 0x80;
    memcpy(f + 58, f + 8, 6);
    /* Add an unknown, empty TLV to exercise forward compatibility. */
    Put16(f + 78, 0xff);
    assert(!NcmWdiParseConnectBss(f, sizeof(f), &out));
    assert(out.channel == 8 && out.band == 1 && out.rssi == -55 && out.linkQuality == 80);
    assert(out.beacon == f + 42 && out.beaconBytes == 36);
    assert(NcmWdiParseConnectBss(f, sizeof(f)-1, &out) != 0);
    f[58] ^= 2;
    assert(NcmWdiParseConnectBss(f, sizeof(f), &out) != 0);
    f[58] ^= 2;
    Put32(f + 22, 101);
    assert(NcmWdiParseConnectBss(f, sizeof(f), &out) != 0);
    Put32(f + 22, 80); Put32(f + 34, 2);
    assert(NcmWdiParseConnectBss(f, sizeof(f), &out) != 0);
    {
        uint8_t beacon[63] = {0}, params[53] = {0};
        const uint8_t rsn[] = {1,0,0,0x0f,0xac,4,1,0,0,0x0f,0xac,4,
                               1,0,0,0x0f,0xac,2,0,0};
        beacon[0] = 0x80;
        memcpy(beacon + 16, out.bssid, 6);
        beacon[36] = 0; beacon[37] = 3;
        beacon[38] = 'a'; beacon[39] = 'b'; beacon[40] = 'c';
        beacon[41] = 48; beacon[42] = sizeof(rsn);
        memcpy(beacon + 43, rsn, sizeof(rsn));
        out.beacon = beacon; out.beaconBytes = sizeof(beacon);
        out.unsupported = 0;
        Put16(params, 0x33); Put16(params + 2, 49);
        Put16(params + 4, 0x3f); Put16(params + 6, 14);
        Put16(params + 22, 0x3b); Put16(params + 24, 3);
        memcpy(params + 26, "abc", 3);
        Put16(params + 29, 0x3c); Put16(params + 31, 4); Put32(params + 33, 7);
        Put16(params + 37, 0x3d); Put16(params + 39, 4); Put32(params + 41, 4);
        Put16(params + 45, 0x3e); Put16(params + 47, 4); Put32(params + 49, 4);
        assert(!NcmWdiCheckPskCcmpCore(params, sizeof(params), &out));
        params[26] = 'A';
        assert(NcmWdiCheckPskCcmpCore(params, sizeof(params), &out) != 0);
        {
            uint8_t task[sizeof(params) + 42 + sizeof(beacon)];
            NcmWdiStationTarget target;
            uint8_t *candidate = task + sizeof(params);
            params[26] = 'a';
            Put16(beacon + 32, 100);
            memcpy(task, params, sizeof(params));
            memcpy(candidate, f, 42);
            memcpy(candidate + 42, beacon, sizeof(beacon));
            Put32(candidate + 34, 1);
            Put16(candidate + 40, sizeof(beacon));
            Put16(candidate + 2, 38 + sizeof(beacon));
            assert(!NcmWdiSelectPskCcmp(task, sizeof(task), &target));
            assert(target.frequency == 2447 && target.beaconInterval == 100);
            assert(target.ssidBytes == 3 && !memcmp(target.ssid, "abc", 3));
            assert(!memcmp(target.bssid, out.bssid, sizeof(target.bssid)));
            assert(NcmWdiSelectPskCcmp(task, sizeof(task) - 1, &target) != 0);
            task[26] = 'A';
            assert(NcmWdiSelectPskCcmp(task, sizeof(task), &target) != 0);
        }
        params[26] = 'a'; params[11] = 1; /* MFP not implemented. */
        assert(NcmWdiCheckPskCcmpCore(params, sizeof(params), &out) != 0);
        params[11] = 0; Put32(params + 49, 2); /* Wrong cipher. */
        assert(NcmWdiCheckPskCcmpCore(params, sizeof(params), &out) != 0);
        Put32(params + 49, 4); Put16(params + 45, 0xc2); /* Unhandled policy. */
        assert(NcmWdiCheckPskCcmpCore(params, sizeof(params), &out) != 0);
    }
    puts("WDI connection candidate parser tests passed");
    return 0;
}
