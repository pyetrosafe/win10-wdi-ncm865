#include "wdiconnect.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void Put16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void Put32(uint8_t *p, uint32_t v) { Put16(p, (uint16_t)v); Put16(p + 2, (uint16_t)(v >> 16)); }
int main(void)
{
    uint8_t f[58] = {0};
    NcmWdiConnectBss out;
    Put16(f, 0x34); Put16(f + 2, sizeof(f) - 4);
    Put16(f + 4, 2); Put16(f + 6, 6); f[8] = 2; f[13] = 1;
    Put16(f + 14, 0xb); Put16(f + 16, 8); Put32(f + 18, (uint32_t)-55);
    Put32(f + 22, 80);
    Put16(f + 26, 0x3a); Put16(f + 28, 8); Put32(f + 30, 8); Put32(f + 34, 1);
    Put16(f + 38, 0x0a); Put16(f + 40, 12);
    /* Add an unknown, empty TLV to exercise forward compatibility. */
    Put16(f + 54, 0xff);
    assert(!NcmWdiParseConnectBss(f, sizeof(f), &out));
    assert(out.channel == 8 && out.band == 1 && out.rssi == -55 && out.linkQuality == 80);
    assert(out.beacon == f + 42 && out.beaconBytes == 12);
    assert(NcmWdiParseConnectBss(f, sizeof(f)-1, &out) != 0);
    Put16(f + 40, 11);
    assert(NcmWdiParseConnectBss(f, sizeof(f), &out) != 0);
    Put16(f + 40, 12);
    Put32(f + 22, 101);
    assert(NcmWdiParseConnectBss(f, sizeof(f), &out) != 0);
    Put32(f + 22, 80); Put32(f + 34, 2);
    assert(NcmWdiParseConnectBss(f, sizeof(f), &out) != 0);
    {
        uint8_t beacon[39] = {0}, params[53] = {0};
        const uint8_t rsn[] = {1,0,0,0x0f,0xac,4,1,0,0,0x0f,0xac,4,
                               1,0,0,0x0f,0xac,2,0,0};
        beacon[12] = 0; beacon[13] = 3;
        beacon[14] = 'a'; beacon[15] = 'b'; beacon[16] = 'c';
        beacon[17] = 48; beacon[18] = sizeof(rsn);
        memcpy(beacon + 19, rsn, sizeof(rsn));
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
            uint8_t task[sizeof(params) + 42 + sizeof(beacon) + 8];
            NcmWdiStationTarget target;
            uint8_t *candidate = task + sizeof(params);
            uint8_t *selection = candidate + 42 + sizeof(beacon);
            params[26] = 'a';
            Put16(beacon + 8, 100);
            memcpy(task, params, sizeof(params));
            memcpy(candidate, f, 42);
            memcpy(candidate + 42, beacon, sizeof(beacon));
            Put32(candidate + 34, 1);
            Put16(candidate + 40, sizeof(beacon));
            Put16(candidate + 2, 38 + sizeof(beacon) + 8);
            Put16(selection, 0x10f);
            Put16(selection + 2, 4);
            Put32(selection + 4, 3);
            assert(!NcmWdiSelectPskCcmp(task, sizeof(task), 0, 0, &target));
            assert(target.frequency == 2447 && target.beaconInterval == 100);
            assert(target.ssidBytes == 3 && !memcmp(target.ssid, "abc", 3));
            assert(target.beaconBytes == sizeof(beacon) && !memcmp(target.beacon, beacon, sizeof(beacon)));
            assert(!memcmp(target.bssid, out.bssid, sizeof(target.bssid)));
            Put32(selection + 4, 4);
            assert(NcmWdiSelectPskCcmp(task, sizeof(task), 0, 0, &target) != 0);
            Put32(selection + 4, 1);
            Put16(candidate + 38, 9);
            assert(!NcmWdiSelectPskCcmp(task, sizeof(task), 0, 0, &target));
            candidate[55] = 33;
            assert(NcmWdiSelectPskCcmp(task, sizeof(task), 0, 0, &target) != 0);
            candidate[55] = 3;
            assert(NcmWdiSelectPskCcmp(task, sizeof(task) - 1, 0, 0, &target) != 0);
            task[26] = 'A';
            assert(NcmWdiSelectPskCcmp(task, sizeof(task), 0, 0, &target) != 0);
        }
        {
            const uint8_t vht[] = {191,12,0,0,0,0,0xfa,0xff,0,0,0xf9,0xff,0,0,
                                   192,5,1,42,0,0xfc,0xff};
            uint32_t rules[] = {0x00540002,0,0x3a001,0x02610038,
                                0,0,0x3030,1,0,0,0,1,20,40,20,80,0,1,
                                0x00120010,0x0260000c,
                                (5250u << 16) | 5170,(20u << 16) | 80,0};
            const uint8_t *reg = (const uint8_t *)rules;
            uint8_t task[sizeof(params) + 42 + sizeof(beacon) + sizeof(vht) + 42 + sizeof(beacon)];
            uint8_t *candidate = task + sizeof(params);
            uint8_t *fallback = candidate + 42 + sizeof(beacon) + sizeof(vht);
            NcmWdiStationTarget target;
            memcpy(task, params, sizeof(params));
            task[26] = 'a';
            memcpy(candidate, f, 42);
            memcpy(candidate + 42, beacon, sizeof(beacon));
            memcpy(candidate + 42 + sizeof(beacon), vht, sizeof(vht));
            Put32(candidate + 30, 36);
            Put32(candidate + 34, 2);
            Put16(candidate + 40, sizeof(beacon) + sizeof(vht));
            Put16(candidate + 2, 38 + sizeof(beacon) + sizeof(vht));
            memcpy(fallback, f, 42);
            memcpy(fallback + 42, beacon, sizeof(beacon));
            Put32(fallback + 34, 1);
            Put16(fallback + 40, sizeof(beacon));
            Put16(fallback + 2, 38 + sizeof(beacon));
            assert(!NcmWdiSelectPskCcmp(task, sizeof(task), reg, sizeof(rules), &target));
            assert(target.frequency == 5180 && target.allowedPhy == NcmWdiAllowVht);
            assert(target.vht80.centerMhz == 5210 && target.vht80.rxMcsMap == 0xfffa &&
                   target.vht80.txMcsMap == 0xfff9);
            assert(!NcmWdiSelectPskCcmp(task, sizeof(task), 0, 0, &target));
            assert(target.frequency == 2447 && !target.vht80.centerMhz);
            rules[22] = 1u << 3;
            assert(!NcmWdiSelectPskCcmp(task, sizeof(task), reg, sizeof(rules), &target));
            assert(target.frequency == 2447 && !target.vht80.centerMhz);
            rules[22] = 0;
            candidate[42 + sizeof(beacon) + 17] = 58; /* Center belongs to another block. */
            assert(!NcmWdiSelectPskCcmp(task, sizeof(task), reg, sizeof(rules), &target));
            assert(target.frequency == 2447 && !target.vht80.centerMhz);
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
        uint8_t result[NcmWdiAssocResultBytes];
        uint8_t disconnect[] = {0x36, 0, 8, 0, 2, 0, 0, 0, 0, 1, 3, 0};
        uint8_t peer[6];
        static const uint8_t request[4] = {1, 0, 10, 0};
        static const uint8_t response[6] = {1, 0, 0, 0, 1, 0xc0};
        static const uint8_t beacon[12] = {0};
        NcmWdiAssocFrames frames = {request, sizeof(request), response, sizeof(response), beacon, sizeof(beacon), 6};
        uint8_t complete[NcmWdiAssocResultBytes + 12 + sizeof(request) + sizeof(response) + sizeof(beacon)];
        uint32_t written;
        assert(NcmWdiBuildAssocResult(result, sizeof(result), bssid, 0, 1) != 0);
        assert(NcmWdiBuildAssocResult(result, sizeof(result), bssid, UINT32_MAX, 1) != 0);
        assert(NcmWdiBuildAssocResult(result, sizeof(result) - 1, bssid, 17, 1) != 0);
        assert(!NcmWdiBuildAssocResult(result, sizeof(result), bssid, 17, 1));
        assert(result[0] == 0x35 && result[2] == sizeof(result) - 4);
        assert(result[4] == 2 && result[6] == 6 && !memcmp(result + 8, bssid, 6));
        assert(result[14] == 0x2d && result[16] == 44 && result[18] == 44 && result[22] == 17);
        assert(result[62] == 0x19 && result[64] == 4 && result[66] == 6);
        assert(!NcmWdiBuildAssocResult(result, sizeof(result), bssid, 0x0123, 0));
        assert(result[18] == 54 && result[22] == 0x23 && result[23] == 1);
        assert(!NcmWdiBuildAssocResult(result, sizeof(result), bssid, 0, 0));
        assert(!result[18] && !result[22] && !result[44]); /* port authorization remains unset */
        assert(!NcmWdiBuildAssocSuccess(complete, sizeof(complete), bssid, &frames, &written));
        assert(written == sizeof(complete) && complete[2] == sizeof(complete) - 4);
        assert(complete[70] == 0x2e && !memcmp(complete + 74, request, sizeof(request)));
        assert(complete[78] == 0x2f && !memcmp(complete + 82, response, sizeof(response)));
        assert(complete[88] == 0x30 && !memcmp(complete + 92, beacon, sizeof(beacon)));
        frames.phyType = 8;
        assert(!NcmWdiBuildAssocSuccess(complete, sizeof(complete), bssid, &frames, &written));
        assert(written == sizeof(complete) && complete[54] == 2 && complete[66] == 8);
        assert(NcmWdiBuildAssocSuccess(complete, sizeof(complete) - 1, bssid, &frames, &written));
        assert(!NcmWdiParseDisconnect(disconnect, sizeof(disconnect), peer));
        assert(!memcmp(peer, bssid, sizeof(peer)));
        assert(NcmWdiParseDisconnect(disconnect, sizeof(disconnect) - 1, peer));
        disconnect[4] |= 1;
        assert(NcmWdiParseDisconnect(disconnect, sizeof(disconnect), peer));
        assert(!NcmWdiBuildDisassociation(result, sizeof(result), bssid, 61));
        assert(result[0] == 0xbc && result[2] == 10 && !memcmp(result + 4, bssid, sizeof(peer)));
        assert(result[10] == 61 && !(result[11] | result[12] | result[13]));
    }
    {
        uint8_t privacy[] = {0x48, 0, 10, 0, 0x88, 0x8e, 2, 0, 0, 0, 3, 0, 0, 0};
        uint8_t filter[] = {0x47, 0, 4, 0, 0x0b, 0, 0, 0};
        uint32_t value = 0;
        assert(!NcmWdiParseStationPrivacy(privacy, sizeof(privacy), &value) && value == 1);
        privacy[10] = 2;
        assert(!NcmWdiParseStationPrivacy(privacy, sizeof(privacy), &value) && value == 0);
        privacy[4] = 8;
        assert(NcmWdiParseStationPrivacy(privacy, sizeof(privacy), &value));
        assert(NcmWdiParseStationPrivacy(privacy, sizeof(privacy) - 1, &value));
        assert(!NcmWdiParseStationPrivacy(NULL, 0, &value) && value == 0);
        assert(!NcmWdiParseStationFilter(filter, sizeof(filter), &value) && (value & NcmWdiRxDirected));
        Put32(filter + 4, NcmWdiRxNativeData);
        assert(!NcmWdiParseStationFilter(filter, sizeof(filter), &value) && value == NcmWdiRxNativeData);
        Put32(filter + 4, NcmWdiRxBroadcastManagement | 0x0b);
        assert(!NcmWdiParseStationFilter(filter, sizeof(filter), &value) && value == 0x0004000b);
        Put32(filter + 4, 0x20);
        assert(NcmWdiParseStationFilter(filter, sizeof(filter), &value) == 1 && value == 0x20);
        assert(NcmWdiParseStationFilter(filter, sizeof(filter) - 1, &value));
        filter[4] = 0;
        assert(!NcmWdiParseStationFilter(filter, sizeof(filter), &value) && value == 0);
    }
    {
        uint8_t tlv[4 + (NcmWdiMulticastLimit + 1) * 6] = {0x6a, 0, 12, 0,
            0x33, 0x33, 0, 0, 0, 1, 0x01, 0, 0x5e, 0, 0, 1};
        const uint8_t absent[6] = {0x33, 0x33, 0, 0, 0, 2};
        NcmWdiMulticastList list;
        assert(!NcmWdiParseMulticastList(tlv, 16, &list) && list.count == 2);
        assert(NcmWdiFindMulticast(&list, tlv + 4));
        assert(NcmWdiFindMulticast(&list, tlv + 10));
        assert(!NcmWdiFindMulticast(&list, absent));
        assert(NcmWdiParseMulticastList(tlv, 15, &list) && list.count == 2);
        tlv[2] = 0;
        assert(NcmWdiParseMulticastList(tlv, 4, &list) && list.count == 2);
        tlv[2] = NcmWdiMulticastLimit * 6;
        assert(!NcmWdiParseMulticastList(tlv, sizeof(tlv) - 6, &list) && list.count == NcmWdiMulticastLimit);
        tlv[2] += 6;
        assert(NcmWdiParseMulticastList(tlv, sizeof(tlv), &list) && list.count == NcmWdiMulticastLimit);
        assert(!NcmWdiParseMulticastList(NULL, 0, &list) && !list.count);
        assert(!NcmWdiFindMulticast(&list, tlv + 4));
    }
    {
        uint8_t reset[] = {0xa2, 0, 1, 0, 0, 0x99, 0, 6, 0, 2, 0, 0, 0, 0, 1};
        NcmWdiResetParameters params;
        uint32_t unknown;
        assert(!NcmWdiParseReset(reset, 5, &params, &unknown) && !params.defaultMib && !params.hasMac);
        reset[4] = 1;
        assert(!NcmWdiParseReset(reset, sizeof(reset), &params, &unknown));
        assert(params.defaultMib && params.hasMac && !memcmp(params.mac, reset + 9, 6));
        assert(NcmWdiParseReset(reset, sizeof(reset) - 1, &params, &unknown) == NcmWdiResetTruncated);
        assert(NcmWdiParseReset(reset + 5, sizeof(reset) - 5, &params, &unknown) == NcmWdiResetInvalid);
        reset[9] |= 1;
        assert(NcmWdiParseReset(reset, sizeof(reset), &params, &unknown) == NcmWdiResetInvalid);
        reset[5] = 0x98;
        assert(NcmWdiParseReset(reset, sizeof(reset), &params, &unknown) == NcmWdiResetUnknownTlv);
        assert(unknown == 0x98);
        reset[4] = 2;
        assert(NcmWdiParseReset(reset, 5, &params, &unknown) == NcmWdiResetInvalid);
    }
    {
        NcmWdiMacStatistics statistics = {UINT64_C(0x0102030405060708), 9, 2, 6};
        const uint8_t bssid[6] = {2, 0, 0, 0, 0, 7};
        uint8_t tlv[NcmWdiMacStatisticsBytes + 1] = {0};
        tlv[NcmWdiMacStatisticsBytes] = 0xfe;
        assert(NcmWdiBuildMacStatistics(tlv, NcmWdiMacStatisticsBytes - 1, bssid, &statistics) < 0);
        assert(NcmWdiBuildMacStatistics(tlv, sizeof(tlv), bssid, &statistics) == NcmWdiMacStatisticsBytes);
        assert(tlv[0] == 0xa6 && !tlv[1] && tlv[2] == 110 && !tlv[3]);
        assert(!memcmp(tlv + 4, bssid, 6) && tlv[10] == 8 && tlv[17] == 1);
        assert(tlv[18] == 9 && tlv[66] == 2 && tlv[98] == 6);
        assert(!tlv[74] && !tlv[106] && tlv[NcmWdiMacStatisticsBytes] == 0xfe);
    }
    {
        uint8_t keyTlv[] = {0x52,0,57,0, 0x4c,0,6,0, 2,0,0,0,0,1,
            0x4e,0,13,0, 4,0,0,0, 3,0,0,0, 0, 1,0,0,0,
            0x4f,0,6,0, 6,5,4,3,2,1,
            0x50,0,16,0, 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
        NcmWdiCcmpKeys keys;
        assert(!NcmWdiParseCcmpKeys(keyTlv, sizeof(keyTlv), &keys) && !keys.remove);
        assert(keys.count == 1 && !keys.keys[0].group && keys.keys[0].hasPeer && !keys.keys[0].index);
        assert(keys.keys[0].receiveSequence == UINT64_C(0x010203040506) && keys.keys[0].material[15] == 16);
        assert(NcmWdiParseCcmpKeys(keyTlv, sizeof(keyTlv) - 1, &keys));
        keyTlv[27] = 2;
        assert(NcmWdiParseCcmpKeys(keyTlv, sizeof(keyTlv), &keys)); /* GTK needs an index. */
        keyTlv[27] = 1;
        keyTlv[26] = 1;
        assert(NcmWdiParseCcmpKeys(keyTlv, sizeof(keyTlv), &keys)); /* Static keys are a different lifetime. */
    }
    {
        uint8_t removals[] = {
            0x53,0,27,0, 0x4c,0,6,0, 2,0,0,0,0,7,
            0x4e,0,13,0, 4,0,0,0, 3,0,0,0, 0, 1,0,0,0,
            0x53,0,25,0, 0x4d,0,4,0, 1,0,0,0,
            0x4e,0,13,0, 4,0,0,0, 1,0,0,0, 0, 2,0,0,0,
            0x53,0,25,0, 0x4d,0,4,0, 2,0,0,0,
            0x4e,0,13,0, 4,0,0,0, 1,0,0,0, 0, 2,0,0,0};
        NcmWdiCcmpKeys keys;
        assert(!NcmWdiParseCcmpKeyDeletion(removals, sizeof(removals), &keys));
        assert(keys.remove && keys.count == 3 && keys.keys[0].hasPeer && !keys.keys[0].group);
        assert(keys.keys[1].group && keys.keys[1].index == 1 && !keys.keys[1].hasPeer);
        assert(keys.keys[2].group && keys.keys[2].index == 2);
        assert(NcmWdiParseCcmpKeys(removals, sizeof(removals), &keys));
        assert(NcmWdiParseCcmpKeyDeletion(removals, sizeof(removals) - 1, &keys));
        removals[31 + 29 + 8] = 1;
        assert(NcmWdiParseCcmpKeyDeletion(removals, sizeof(removals), &keys));
    }
    puts("WDI connection candidate parser tests passed");
    return 0;
}
