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
    memcpy(f + 52, f + 8, 6);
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
        memcpy(beacon + 10, out.bssid, 6);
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
        {
            uint8_t policy[sizeof(params) + 28] = {0};
            uint8_t *rules = policy + sizeof(params);
            memcpy(policy, params, sizeof(params));
            Put16(policy + 2, sizeof(policy) - 4);
            Put16(rules, 0xc2); Put16(rules + 2, 6);
            memset(rules + 4, 255, 6);
            Put16(rules + 10, 0xc3); Put16(rules + 12, 6); rules[14] = 2;
            Put16(rules + 20, 0x19); Put16(rules + 22, 4); Put32(rules + 24, 6);
            assert(!NcmWdiCheckPskCcmpCore(policy, sizeof(policy), &out));
            Put32(rules + 24, 7);
            assert(NcmWdiCheckPskCcmpCore(policy, sizeof(policy), &out) != 0);
            Put32(rules + 24, 6);
            memcpy(rules + 14, out.bssid, 6);
            assert(NcmWdiCheckPskCcmpCore(policy, sizeof(policy), &out) != 0);
            rules[19] ^= 4;
            memcpy(rules + 4, rules + 14, 6);
            assert(NcmWdiCheckPskCcmpCore(policy, sizeof(policy), &out) != 0);
        }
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
            Put16(candidate + 38, 9);
            candidate[42] = 0x50;
            assert(!NcmWdiSelectPskCcmp(task, sizeof(task), &target));
            candidate[52] ^= 4;
            assert(NcmWdiSelectPskCcmp(task, sizeof(task), &target) != 0);
            candidate[52] ^= 4;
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
    {
        static const uint8_t bssid[6] = {2, 0, 0, 0, 0, 1};
        uint8_t result[NcmWdiAssocRejectionBytes];
        assert(NcmWdiBuildAssocRejection(result, sizeof(result), bssid, 0, 1) != 0);
        assert(NcmWdiBuildAssocRejection(result, sizeof(result), bssid, UINT32_MAX, 1) != 0);
        assert(NcmWdiBuildAssocRejection(result, sizeof(result) - 1, bssid, 17, 1) != 0);
        assert(!NcmWdiBuildAssocRejection(result, sizeof(result), bssid, 17, 1));
        assert(result[0] == 0x35 && result[2] == sizeof(result) - 4);
        assert(result[4] == 2 && result[6] == 6 && !memcmp(result + 8, bssid, 6));
        assert(result[14] == 0x2d && result[16] == 44 && result[18] == 44 && result[22] == 17);
        assert(result[62] == 0x19 && result[64] == 4 && result[66] == 6);
        assert(!NcmWdiBuildAssocRejection(result, sizeof(result), bssid, 0x0123, 0));
        assert(result[18] == 54 && result[22] == 0x23 && result[23] == 1);
    }
    puts("WDI connection candidate parser tests passed");
    return 0;
}
