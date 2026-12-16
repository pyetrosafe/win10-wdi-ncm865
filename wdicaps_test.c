#include "wdicaps.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint16_t rd16(const uint8_t *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int main(void)
{
    uint8_t buffer[NcmWdiCapsBytes];
    uint8_t mac[6] = {0x02, 0x11, 0x22, 0x33, 0x44, 0x55};
    uint32_t written = 0, offset = 0;
    int ifaceSeen = 0, stationSeen = 0, bandSeen = 0, phySeen = 0;
    int datapathSeen = 0, communicationSeen = 0;
    uint32_t ifaceCapsPayload = 0, stationCapsPayload = 0;
    uint32_t unicastPayload = 0, multicastPayload = 0;

    assert(NcmWdiBuildAdapterCapabilities(buffer, sizeof(buffer), &written, mac) == 0);

    /* Walk top-level TLVs and verify the documented structure. */
    while (offset < written) {
        uint16_t tag = rd16(buffer + offset);
        uint16_t length = rd16(buffer + offset + 2);
        assert(offset + 4 + (uint32_t)length <= written);
        if (tag == 0x20) {
            const uint8_t *caps = buffer + offset + 4;
            assert(!communicationSeen && length == 8);
            assert(rd16(caps) == 0x0e && rd16(caps + 2) == 4);
            assert(rd32(caps + 4) == NcmWdiMaxCommandBytes);
            communicationSeen = 1;
        } else if (tag == 0x21) {
            ifaceSeen = 1;
            assert(length == 55 + 4 + sizeof("unknown"));
            assert(rd16(buffer + offset + 4) == 0xF);
            ifaceCapsPayload = rd16(buffer + offset + 6);
            assert(ifaceCapsPayload == 51);
            /* MAC field at payload offset 10..15 */
            assert(!memcmp(buffer + offset + 4 + 4 + 10, mac, 6));
            assert(rd32(buffer + offset + 4 + 4 + 16) == 585000);
            assert(rd32(buffer + offset + 4 + 4 + 20) == 585000);
            assert(buffer[offset + 4 + 4 + 29] == 2 && buffer[offset + 4 + 4 + 30] == 2);
            assert(rd16(buffer + offset + 4 + 55) == 0xf4);
            assert(rd16(buffer + offset + 4 + 57) == sizeof("unknown"));
            assert(!memcmp(buffer + offset + 4 + 59, "unknown", sizeof("unknown")));
        } else if (tag == 0x22) {
            uint32_t inner = offset + 4;
            uint32_t innerEnd = inner + length;
            stationSeen = 1;
            while (inner < innerEnd) {
                uint16_t itag = rd16(buffer + inner);
                uint16_t ilen = rd16(buffer + inner + 2);
                assert(inner + 4 + (uint32_t)ilen <= innerEnd);
                if (itag == 0x11) {
                    stationCapsPayload = ilen;
                    assert(ilen == 44);
                } else if (itag == 0x13 || itag == 0x14) {
                    const uint8_t *pairs = buffer + inner + 4;
                    assert(ilen == 24);
                    assert(rd32(pairs) == 1 && rd32(pairs + 4) == 0);
                    assert(rd32(pairs + 8) == 6 && rd32(pairs + 12) == 4);
                    assert(rd32(pairs + 16) == 7 && rd32(pairs + 20) == 4);
                    if (itag == 0x13)
                        unicastPayload = ilen;
                    else
                        multicastPayload = ilen;
                } else {
                    assert(!"unexpected station TLV");
                }
                inner += 4 + ilen;
            }
        } else if (tag == 0xb8) {
            const uint8_t *caps = buffer + offset + 4;
            assert(!datapathSeen);
            datapathSeen = 1;
            assert(length == 22 && rd16(caps) == 0xb9 && rd16(caps + 2) == 18);
            assert(rd32(caps + 4) == 0 && caps[8] == 8);
            assert(rd16(caps + 15) == 1 && rd32(caps + 18) == 1170);
        } else if (tag == 0x27) {
            static const uint32_t channels5[] = {
                36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116,
                120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165
            };
            const uint8_t *channels, *widths;
            uint32_t band = rd32(buffer + offset + 8), i, count;
            channels = buffer + offset + 4 + 9 + 12;
            assert(band == 1 || band == 2);
            assert((bandSeen & band) == 0);
            bandSeen |= band;
            count = band == 1 ? 13 : sizeof(channels5) / sizeof(channels5[0]);
            assert(length == 9 + 12 + 4 + count * 8 + (band == 1 ? 8 : 12));
            assert(rd16(channels - 12) == 0x19 && rd16(channels - 10) == 8);
            assert(rd32(channels - 8) == (band == 1 ? 6u : 4u));
            assert(rd32(channels - 4) == (band == 1 ? 7u : 8u));
            assert(rd16(channels) == 4 && rd16(channels + 2) == count * 8);
            for (i = 0; i < count; ++i) {
                uint32_t channel = band == 1 ? i + 1 : channels5[i];
                assert(rd32(channels + 4 + i * 8) == channel);
                assert(rd32(channels + 8 + i * 8) == (band == 1 ? 2407 : 5000) + 5 * channel);
            }
            widths = channels + 4 + count * 8;
            assert(rd16(widths) == 0xf5 && rd32(widths + 4) == 20);
            assert(rd16(widths + 2) == (band == 1 ? 4 : 8));
            if (band == 2)
                assert(rd32(widths + 8) == 80);
        } else if (tag == 0x26) {
            const uint8_t *phy = buffer + offset + 4;
            const uint8_t *rates = phy + 33;
            uint32_t i, type = rd32(phy + 4), count;
            assert(type == 4 || type == 6 || type == 7 || type == 8);
            assert((phySeen & (1 << type)) == 0);
            phySeen |= 1 << type;
            count = type == 4 || type == 8 ? 8 : 12;
            assert(length == 21 + 8 + 4 + 3 * count);
            assert(rd16(phy) == 0x1b);
            assert(rd16(phy + 29) == 0x1f && rd16(phy + 31) == 3 * count);
            for (i = 0; i < count; ++i)
                assert(rates[3 * i] == 0x06);
            assert(rd16(rates + 3 * (count - 1) + 1) == 108);
        } else {
            assert(!"unexpected top-level TLV");
        }
        offset += 4 + length;
    }
    assert(communicationSeen && ifaceSeen && stationSeen && bandSeen == 3 &&
           phySeen == ((1 << 4) | (1 << 6) | (1 << 7) | (1 << 8)) &&
           datapathSeen);
    assert(offset == written);
    assert(unicastPayload == 24 && multicastPayload == 24);
    assert(stationCapsPayload == 44);

    /* Insufficient capacity fails closed. */
    for (offset = 0; offset < written; ++offset) {
        uint32_t i;
        uint32_t ignored;
        memset(buffer, 0xa5, sizeof(buffer));
        assert(NcmWdiBuildAdapterCapabilities(buffer, offset, &ignored, mac) != 0);
        for (i = offset; i < sizeof(buffer); ++i)
            assert(buffer[i] == 0xa5);
    }
    /* Bad arguments fail. */
    assert(NcmWdiBuildAdapterCapabilities(NULL, sizeof(buffer), &written, mac) != 0);
    assert(NcmWdiBuildAdapterCapabilities(buffer, sizeof(buffer), NULL, mac) != 0);
    assert(NcmWdiBuildAdapterCapabilities(buffer, sizeof(buffer), &written, NULL) != 0);

    puts("WDI adapter capabilities serializer tests passed");
    return 0;
}
