#include "wmibeacon.h"

static uint32_t NcmBeaconLe32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int NcmWmiParseBeaconEx(const uint8_t *frame, uint32_t bytes, NcmBeacon *out,
                        uint32_t *packetOffset, uint32_t *packetBytes)
{
    const uint8_t *rx = 0, *packet = 0;
    uint32_t payload, trailer, pos, end, rxLen = 0, packetLen = 0, i;
    uint32_t actual, fc, any = 0, foundSsid = 0;
    NcmBeacon result = {0};
    if (!frame || !out || !packetOffset || !packetBytes || bytes < 12 ||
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
    if (actual < 36 || actual > packetLen)
        return -1;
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
    result.channel = NcmBeaconLe32(rx);
    result.frequency = NcmBeaconLe32(rx + 64);
    result.rssi = (int32_t)NcmBeaconLe32(rx + 44);
    result.beaconInterval = (uint16_t)(packet[32] | (packet[33] << 8));
    result.capabilities = (uint16_t)(packet[34] | (packet[35] << 8));
    pos = 36;
    while (pos < actual) {
        uint32_t id, n;
        if (actual - pos < 2) return -1;
        id = packet[pos++];
        n = packet[pos++];
        if (n > actual - pos) return -1;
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
    *out = result;
    *packetOffset = (uint32_t)(packet - frame);
    *packetBytes = actual;
    return 0;
}

int NcmWmiParseBeacon(const uint8_t *frame, uint32_t bytes, NcmBeacon *out)
{
    uint32_t offset, length;
    return NcmWmiParseBeaconEx(frame, bytes, out, &offset, &length);
}
