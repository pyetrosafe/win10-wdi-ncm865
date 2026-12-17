#include "wmibeacon.h"
#include "wifichannel.h"

static uint32_t NcmBeaconLe32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int NcmWmiParseMgmtRx(const uint8_t *frame, uint32_t bytes, NcmMgmtRx *out)
{
    const uint8_t *rx = 0, *packet = 0;
    uint32_t payload, trailer, pos, end, rxLen = 0, packetLen = 0, actual;
    NcmMgmtRx result;
    if (!frame || !out || bytes < 12 ||
        (NcmBeaconLe32(frame + 8) & 0xffffff) != 0x7001)
        return -1;
    payload = NcmBeaconLe32(frame) >> 16;
    if (payload < 4 || payload > bytes - 8)
        return -1;
    trailer = (frame[1] & 2) ? frame[4] : 0;
    if (trailer > payload - 4)
        return -1;
    pos = 12;
    end = 8 + payload - trailer;
    while (pos < end) {
        uint32_t h, n;
        if (end - pos < 4) return -1;
        h = NcmBeaconLe32(frame + pos);
        n = h & 0xffff;
        pos += 4;
        if (n > end - pos) return -1;
        if ((h >> 16) == 0x2c) {
            if (rx) return -1;
            rx = frame + pos;
            rxLen = n;
        } else if ((h >> 16) == 0x11) {
            if (packet) return -1;
            packet = frame + pos;
            packetLen = n;
        }
        pos += n;
    }
    if (!rx || rxLen < 68 || !packet || NcmBeaconLe32(rx + 20) != 0)
        return -1;
    actual = NcmBeaconLe32(rx + 16);
    if (actual < 24 || actual > packetLen || (packet[0] & 0x0fu))
        return -1;
    result.offset = (uint32_t)(packet - frame);
    result.bytes = actual;
    result.channel = NcmBeaconLe32(rx);
    result.frequency = NcmBeaconLe32(rx + 64);
    result.rssi = (int32_t)NcmBeaconLe32(rx + 44);
    *out = result;
    return 0;
}

int NcmParseVht80Ies(const uint8_t *ies, uint32_t bytes, uint32_t primary,
                     NcmVht80Info *out)
{
    const uint8_t *cap = 0, *op = 0;
    uint32_t center, pos = 0;
    uint16_t rxMap, txMap;
    if (!ies || !out)
        return -1;
    while (pos < bytes) {
        uint32_t id, n;
        if (bytes - pos < 2)
            return -1;
        id = ies[pos++];
        n = ies[pos++];
        if (n > bytes - pos)
            return -1;
        if (id == 191) {
            if (cap || n != 12) return -1;
            cap = ies + pos;
        } else if (id == 192) {
            if (op || n != 5) return -1;
            op = ies + pos;
        }
        pos += n;
    }
    if (!cap || !op)
        return -1;
    center = 5000 + 5u * op[1];
    if (op[0] == 2) {
        /* Original contiguous 160 MHz encoding gives the full-width center.
           Select only the 80 MHz half containing the primary channel. */
        if (op[2] || (op[1] != 50 && op[1] != 114))
            return -1;
        center = primary < center ? center - 40 : center + 40;
    } else if (op[0] == 1) {
        /* Revised contiguous 160 MHz encoding gives the primary 80 MHz center. */
        if (op[2] &&
            !((op[2] == 50 && (op[1] == 42 || op[1] == 58)) ||
              (op[2] == 114 && (op[1] == 106 || op[1] == 122))))
            return -1;
    } else {
        return -1;
    }
    if (!NcmWifiVht80Primary(primary, center))
        return -1;
    rxMap = (uint16_t)(cap[4] | (cap[5] << 8));
    txMap = (uint16_t)(cap[8] | (cap[9] << 8));
    if ((rxMap & 3) == 3 || (txMap & 3) == 3)
        return -1;
    out->centerMhz = (uint16_t)center;
    out->rxMcsMap = rxMap;
    out->txMcsMap = txMap;
    return 0;
}

int NcmWmiParseBeaconEx(const uint8_t *frame, uint32_t bytes, NcmBeacon *out,
                        uint32_t *packetOffset, uint32_t *packetBytes)
{
    const uint8_t *packet;
    uint32_t pos, fc, i, any = 0, foundSsid = 0;
    NcmMgmtRx rx;
    NcmBeacon result = {0};
    if (!out || !packetOffset || !packetBytes ||
        NcmWmiParseMgmtRx(frame, bytes, &rx) || rx.bytes < 36)
        return -1;
    packet = frame + rx.offset;
    fc = (uint32_t)packet[0] | ((uint32_t)packet[1] << 8);
    if ((fc & 0x00fc) != 0x80 && (fc & 0x00fc) != 0x50)
        return -1;
    if (packet[16] & 1)
        return -1;
    for (i = 0; i < 6; ++i) {
        result.bssid[i] = packet[16 + i];
        any |= result.bssid[i];
    }
    if (!any)
        return -1;
    result.channel = rx.channel;
    result.frequency = rx.frequency;
    result.rssi = rx.rssi;
    result.beaconInterval = (uint16_t)(packet[32] | (packet[33] << 8));
    result.capabilities = (uint16_t)(packet[34] | (packet[35] << 8));
    pos = 36;
    while (pos < rx.bytes) {
        uint32_t id, n;
        if (rx.bytes - pos < 2) return -1;
        id = packet[pos++];
        n = packet[pos++];
        if (n > rx.bytes - pos) return -1;
        if (id == 0) {
            if (foundSsid || n > sizeof(result.ssid)) return -1;
            foundSsid = 1;
            result.ssidBytes = (uint8_t)n;
            for (i = 0; i < n; ++i) result.ssid[i] = packet[pos + i];
        } else if (id == 48) {
            if (result.hasRsn) return -1;
            result.hasRsn = 1;
            result.rsnValid = (uint8_t)(NcmParseRsn(packet + pos, n, &result.rsn) == 0);
        }
        pos += n;
    }
    if (!foundSsid)
        return -1;
    if (rx.frequency == NcmWifiFrequency(NcmWifiBand5, rx.channel))
        (void)NcmParseVht80Ies(packet + 36, rx.bytes - 36, rx.frequency, &result.vht80);
    *out = result;
    *packetOffset = rx.offset;
    *packetBytes = rx.bytes;
    return 0;
}

int NcmWmiParseBeacon(const uint8_t *frame, uint32_t bytes, NcmBeacon *out)
{
    uint32_t offset, length;
    return NcmWmiParseBeaconEx(frame, bytes, out, &offset, &length);
}
