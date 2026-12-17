#include "wdibss.h"
#include "wifichannel.h"

static void Put16(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void Put32(uint8_t *p, uint32_t v)
{
    Put16(p, v);
    Put16(p + 2, v >> 16);
}

static void Header(uint8_t *p, uint32_t type, uint32_t bytes)
{
    Put16(p, type);
    Put16(p + 2, bytes);
}

int NcmWdiBuildBss(uint8_t *out, uint32_t capacity, uint32_t *written,
                   const NcmBeacon *beacon, const uint8_t *packet,
                   uint32_t packetBytes, uint32_t linkQuality)
{
    enum { MacHeaderBytes = 24, BeaconFixedBytes = 12, BssTlvOverhead = 42 };
    uint32_t i, total, fc, frameType, expectedFreq, band, bodyBytes;
    uint8_t *p;
    if (!written)
        return -1;
    *written = 0;
    if (!out || !beacon || !packet || packetBytes < MacHeaderBytes + BeaconFixedBytes ||
        packetBytes - MacHeaderBytes > 0xffffu - (BssTlvOverhead - 4) || linkQuality > 100)
        return -1;
    band = beacon->frequency >= 5000 ? NcmWifiBand5 : NcmWifiBand24;
    expectedFreq = band == NcmWifiBand24 && beacon->channel == 14
        ? 2484 : NcmWifiFrequency(band, beacon->channel);
    if (!expectedFreq || beacon->frequency != expectedFreq || (packet[16] & 1))
        return -1;
    for (i = 0; i < 6; ++i)
        if (packet[16 + i] != beacon->bssid[i])
            return -1;
    fc = (uint32_t)packet[0] | ((uint32_t)packet[1] << 8);
    if ((fc & 0x00fc) == 0x80)
        frameType = 0x0a;
    else if ((fc & 0x00fc) == 0x50)
        frameType = 0x09;
    else
        return -1;
    /* WDI expects the timestamp, interval, capabilities, and IEs. */
    bodyBytes = packetBytes - MacHeaderBytes;
    total = BssTlvOverhead + bodyBytes;
    if (capacity < total)
        return -1;
    Header(out, 0x08, total - 4);
    p = out + 4;
    Header(p, 0x02, 6); p += 4;
    for (i = 0; i < 6; ++i) *p++ = beacon->bssid[i];
    Header(p, frameType, bodyBytes); p += 4;
    for (i = MacHeaderBytes; i < packetBytes; ++i) *p++ = packet[i];
    Header(p, 0x0b, 8); p += 4;
    Put32(p, (uint32_t)beacon->rssi); Put32(p + 4, linkQuality); p += 8;
    Header(p, 0x3a, 8); p += 4;
    Put32(p, beacon->channel); Put32(p + 4, band);
    *written = total;
    return 0;
}

int NcmWdiBuildBssFromWmi(uint8_t *out, uint32_t capacity, uint32_t *written,
                          const uint8_t *frame, uint32_t frameBytes,
                          uint32_t linkQuality)
{
    NcmBeacon beacon;
    uint32_t offset, bytes;
    if (!written)
        return -1;
    *written = 0;
    if (NcmWmiParseBeaconEx(frame, frameBytes, &beacon, &offset, &bytes))
        return -1;
    return NcmWdiBuildBss(out, capacity, written, &beacon, frame + offset,
                          bytes, linkQuality);
}

int NcmWdiBuildBssIndication(uint8_t *out, uint32_t capacity, uint32_t *written,
                             uint16_t port, const uint8_t *frame,
                             uint32_t frameBytes, uint32_t linkQuality)
{
    uint32_t payloadBytes;
    if (!written)
        return -1;
    *written = 0;
    /* BSS_ENTRY_LIST is a port indication, not an adapter indication. */
    if (!out || capacity < 16 || port == 0xffff)
        return -1;
    if (NcmWdiBuildBssFromWmi(out + 16, capacity - 16, &payloadBytes,
                              frame, frameBytes, linkQuality))
        return -1;
    Put16(out, port);
    Put16(out + 2, 0);
    Put32(out + 4, 0);  /* NDIS_STATUS_SUCCESS */
    Put32(out + 8, 0);  /* WDI_TRANSACTION_ID_UNSOLICIT */
    Put32(out + 12, 0);
    *written = payloadBytes + 16;
    return 0;
}
