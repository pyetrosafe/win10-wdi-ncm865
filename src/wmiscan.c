#include "wmiscan.h"
#include "wifichannel.h"

enum {
    NcmRegDisabled = 1 << 0, NcmRegNoIr = 1 << 1, NcmRegRadar = 1 << 3,
    NcmRegNoOfdm = 1 << 6, NcmRegNo80Mhz = 1 << 7,
    NcmRegIndoorOnly = 1 << 9, NcmRegNo20Mhz = 1 << 11,
    NcmWmiChannelDfs = 1 << 10
};

static uint32_t NcmScanLe32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void NcmWmiBuild11dStart(uint32_t out[NcmWmi11dStartWords], uint32_t vdev)
{
    out[0] = 0x0262000c;
    out[1] = vdev;
    out[2] = 600000; /* Firmware repetition interval; this probe stops after one attempt. */
    out[3] = 0; /* Start immediately. */
}

void NcmWmiBuild11dStop(uint32_t out[NcmWmi11dStopWords], uint32_t vdev)
{
    out[0] = 0x02630004;
    out[1] = vdev;
}

static int NcmWmiIsAlpha2(uint32_t code)
{
    uint32_t first = code & 0xff, second = code >> 8;
    return first >= 'A' && first <= 'Z' && second >= 'A' && second <= 'Z';
}

int NcmWmiBuildCurrentCountry(uint32_t out[NcmWmiCurrentCountryWords],
                               uint32_t pdev, uint32_t country)
{
    if (!out || pdev > 0xffff || !NcmWmiIsAlpha2(country))
        return -1;
    out[0] = 0x025f0008;
    out[1] = pdev;
    out[2] = country;
    return 0;
}

uint32_t NcmWmi11dCountry(const uint8_t *frame, uint32_t bytes, uint8_t endpoint)
{
    uint32_t payload, trailer, code;
    if (!frame || bytes < 20 || !endpoint || frame[0] != endpoint ||
        (NcmScanLe32(frame + 8) & 0xffffff) != 0x3a002 ||
        NcmScanLe32(frame + 12) != 0x02640004)
        return 0;
    payload = NcmScanLe32(frame) >> 16;
    trailer = (frame[1] & 2) ? frame[4] : 0;
    if (payload > bytes - 8 || payload < trailer || payload - trailer != 12)
        return 0;
    code = NcmScanLe32(frame + 16) & 0xffff;
    return NcmWmiIsAlpha2(code) ? code : 0;
}

int NcmWmiParseScanEvent(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                         uint32_t requester, uint32_t scanId, uint32_t vdev,
                         NcmWmiScanEvent *event)
{
    uint32_t payload, trailer, tlv, length;
    if (!frame || !event || bytes < 40 || frame[0] != endpoint)
        return -1;
    payload = NcmScanLe32(frame) >> 16;
    trailer = (frame[1] & 2) ? frame[4] : 0;
    if (payload > bytes - 8 || trailer > payload || payload - trailer < 32)
        return -1;
    tlv = NcmScanLe32(frame + 12);
    length = tlv & 0xffff;
    if ((NcmScanLe32(frame + 8) & 0xffffff) != 0x3001 ||
        (tlv >> 16) != 0x24 || length < 24 || length > payload - trailer - 8 ||
        NcmScanLe32(frame + 28) != requester ||
        NcmScanLe32(frame + 32) != scanId || NcmScanLe32(frame + 36) != vdev)
        return -1;
    event->type = NcmScanLe32(frame + 16);
    event->reason = NcmScanLe32(frame + 20);
    event->frequency = NcmScanLe32(frame + 24);
    return 0;
}

static uint32_t NcmWmiRegEventEnd(const uint8_t *frame, uint32_t bytes)
{
    uint32_t payload, trailer;
    if (!frame || bytes < 72 ||
        (NcmScanLe32(frame + 8) & 0xffffff) != 0x3a001 ||
        NcmScanLe32(frame + 12) != 0x02610038 ||
        NcmScanLe32(frame + 16) != 0 || NcmScanLe32(frame + 20) != 0)
        return 0;
    payload = NcmScanLe32(frame) >> 16;
    if (payload < 4 || payload > bytes - 8)
        return 0;
    trailer = (frame[1] & 2) ? frame[4] : 0;
    if (trailer > payload - 4 || payload - trailer < 64)
        return 0;
    return 8 + payload - trailer;
}

uint32_t NcmWmiRegDomain(const uint8_t *frame, uint32_t bytes)
{
    uint32_t code;
    if (!NcmWmiRegEventEnd(frame, bytes))
        return 0;
    code = NcmScanLe32(frame + 24) & 0xffff;
    return code == 0x3030 || NcmWmiIsAlpha2(code) ? code : 0;
}

static int NcmWmiFindRegRule(const uint8_t *frame, uint32_t bytes, uint32_t freq,
                             uint32_t width, uint32_t rejectedFlags, uint32_t *power,
                             uint32_t *radar, uint32_t *overlapFlags)
{
    uint32_t pos, end = NcmWmiRegEventEnd(frame, bytes);
    uint32_t half = width / 2, found = 0, limit = 255, overlap = 0;
    if (!end || !power || freq < half || freq > 65535u - half)
        return -1;
    pos = 12;
    while (pos < end) {
        uint32_t h, len, arrayEnd;
        if (end - pos < 4) return -1;
        h = NcmScanLe32(frame + pos);
        len = h & 0xffff;
        pos += 4;
        if (len > end - pos) return -1;
        arrayEnd = pos + len;
        if ((h >> 16) == 0x12) {
            while (pos < arrayEnd) {
                uint32_t nested, n, range, bw, flags;
                if (arrayEnd - pos < 4) return -1;
                nested = NcmScanLe32(frame + pos);
                n = nested & 0xffff;
                pos += 4;
                if (n > arrayEnd - pos) return -1;
                if ((nested >> 16) == 0x260 && n == 12) {
                    range = NcmScanLe32(frame + pos);
                    bw = NcmScanLe32(frame + pos + 4);
                    flags = NcmScanLe32(frame + pos + 8);
                    if (overlapFlags && freq - half < (range >> 16) &&
                        freq + half > (range & 0xffff)) {
                        uint32_t rulePower = (bw >> 16) & 0xff;
                        overlap |= flags;
                        if ((bw & 0xffff) < width)
                            overlap |= width == 20 ? NcmRegNo20Mhz : NcmRegNo80Mhz;
                        if (rulePower < limit)
                            limit = rulePower;
                    }
                    if (!(flags & rejectedFlags) && (bw & 0xffff) >= width &&
                        freq - half >= (range & 0xffff) && freq + half <= (range >> 16)) {
                        uint32_t rulePower = (bw >> 16) & 0xff;
                        if (!overlapFlags) {
                            *power = rulePower;
                            if (radar)
                                *radar = (flags & NcmRegRadar) != 0;
                            return 0;
                        }
                        found = 1;
                    }
                }
                pos += n;
            }
        }
        pos = arrayEnd;
    }
    if (!found)
        return -1;
    *power = limit;
    *overlapFlags = overlap;
    return 0;
}

int NcmWmiRegAllows(const uint8_t *frame, uint32_t bytes, uint32_t freq,
                    uint32_t *power)
{
    return NcmWmiFindRegRule(frame, bytes, freq, 20, NcmRegDisabled, power, 0, 0);
}

int NcmWmiMatchesRegionalRules(const uint8_t *frame, uint32_t bytes, uint32_t country)
{
    uint32_t power, flags;
    /* A matching header alone is insufficient: require a complete TLV walk
       and a rule covering the first 2.4 GHz channel of a station domain. */
    return NcmWmiIsAlpha2(country) && NcmWmiRegDomain(frame, bytes) == country &&
        NcmWmiFindRegRule(frame, bytes, 2412, 20, 0, &power, 0, &flags) == 0;
}

int NcmWmiRegAllowsStaTx(const uint8_t *frame, uint32_t bytes, uint32_t freq,
                         uint32_t *power)
{
    uint32_t flags, limit;
    if (!power || freq < 2412 || freq > 2462 || (freq - 2412) % 5 ||
        NcmWmiFindRegRule(frame, bytes, freq, 20, 0, &limit, 0, &flags) ||
        (flags & (NcmRegDisabled | NcmRegNoIr | NcmRegRadar | NcmRegNoOfdm |
                  NcmRegIndoorOnly | NcmRegNo20Mhz)))
        return -1;
    *power = limit;
    return 0;
}

NcmVht80Policy NcmWmiVht80Policy(const uint8_t *frame, uint32_t bytes,
                                 uint32_t primary, uint32_t center, uint32_t *power,
                                 uint32_t *restrictionFlags)
{
    uint32_t limit, flags;
    if (restrictionFlags)
        *restrictionFlags = 0;
    if (!NcmWifiVht80Primary(primary, center) || !frame || bytes < 76 ||
        NcmScanLe32(frame + 56) > 80 || NcmScanLe32(frame + 60) < 80 ||
        NcmWmiFindRegRule(frame, bytes, center, 80, 0, &limit, 0, &flags))
        return NcmVht80Unavailable;
    flags &= NcmRegDisabled | NcmRegNoOfdm | NcmRegNo20Mhz | NcmRegNo80Mhz |
             NcmRegNoIr | NcmRegRadar | NcmRegIndoorOnly;
    if (restrictionFlags)
        *restrictionFlags = flags;
    if (flags & (NcmRegDisabled | NcmRegNoOfdm | NcmRegNo20Mhz | NcmRegNo80Mhz))
        return NcmVht80Unavailable;
    if (flags)
        return NcmVht80Restricted;
    if (power)
        *power = limit;
    return NcmVht80Candidate;
}

int NcmWmiBuildScanList(uint32_t *out, uint32_t words, uint32_t pdev,
                        const uint32_t power[NcmScanChannels])
{
    uint32_t i, *chan;
    if (!out || words < NcmScanListWords || !power || !pdev || pdev > 0xffff)
        return -1;
    for (i = 0; i < NcmScanChannels; ++i)
        if (power[i] > 255) return -1;
    for (i = 0; i < NcmScanListWords; ++i) out[i] = 0;
    out[0] = 0x004f000c;
    out[1] = NcmScanChannels;
    out[3] = pdev;
    // Linux v6.12 uses ath12k_wmi_tlv_cmd_hdr for this array.
    out[4] = 0x00120000 | (NcmScanChannels * 28 - 4);
    for (i = 0; i < NcmScanChannels; ++i) {
        chan = out + 5 + i * 7;
        chan[0] = 0x00500018;
        chan[1] = chan[2] = 2412 + i * 5;
        chan[4] = 0x81; /* passive, 11g */
        chan[5] = (power[i] << 8) | (power[i] << 16);
    }
    return 0;
}

static uint32_t NcmWmiInitPassiveScan(uint32_t *out, uint32_t words, uint32_t count)
{
    uint32_t i;
    uint32_t total = 46 + count;
    if (!out || !count || count > NcmScanMaxChannels || words < total)
        return 0;
    for (i = 0; i < total; ++i) out[i] = 0;
    out[0] = 0x004d009c;
    out[1] = 0xa000; out[2] = 1; out[4] = 1; out[5] = 0x5b;
    out[6] = 50; out[7] = 150; out[8] = 50; out[9] = 500;
    out[13] = 20000; out[14] = 5;
    out[15] = 1; /* passive: no probe requests */
    out[17] = count; out[18] = 1;
    out[37] = 40; out[38] = 30;
    out[40] = 0x00100000 | (count * 4);
    out[41 + count] = 0x00130000; /* no SSIDs */
    out[42 + count] = 0x00130008;
    out[43 + count] = 0xffffffff;
    out[44 + count] = 0x0000ffff;
    out[45 + count] = 0x00110000; /* no extra IEs */
    return total;
}

int NcmWmiBuildPassiveScan(uint32_t *out, uint32_t words)
{
    uint32_t i;
    if (!NcmWmiInitPassiveScan(out, words, NcmScanChannels))
        return -1;
    for (i = 0; i < NcmScanChannels; ++i)
        out[41 + i] = 2412 + i * 5;
    return 0;
}

uint32_t NcmWmiSelectScanChannels(const uint8_t *rules, uint32_t bytes,
                                  NcmScanChannel channels[NcmScanMaxChannels])
{
    uint32_t band, channel, count = 0;
    if (!channels)
        return 0;
    for (band = NcmWifiBand24; band <= NcmWifiBand5; ++band) {
        for (channel = 1; channel <= 165 && count < NcmScanMaxChannels; ++channel) {
            uint32_t freq = NcmWifiFrequency(band, channel), power, radar;
            if (freq && NcmWmiFindRegRule(rules, bytes, freq, 20, NcmRegDisabled,
                                          &power, &radar, 0) == 0) {
                channels[count].frequency = freq;
                channels[count].radar = radar;
                channels[count++].power = power;
            }
        }
    }
    return count;
}

uint32_t NcmWmiBuildScanListBatch(uint32_t *out, uint32_t words, uint32_t pdev,
                                 const NcmScanChannel *channels, uint32_t count, int append)
{
    uint32_t i, total = 5 + count * 7;
    if (!out || !channels || !count || count > NcmScanListBatchChannels ||
        words < total || !pdev || pdev > 0xffff)
        return 0;
    for (i = 0; i < total; ++i) out[i] = 0;
    out[0] = 0x004f000c;
    out[1] = count;
    out[2] = append ? 1 : 0;
    out[3] = pdev;
    out[4] = 0x00120000 | (count * 28 - 4);
    for (i = 0; i < count; ++i) {
        uint32_t *channel = out + 5 + i * 7;
        if (!channels[i].frequency || channels[i].power > 255)
            return 0;
        channel[0] = 0x00500018;
        channel[1] = channel[2] = channels[i].frequency;
        channel[4] = channels[i].frequency < 5000 ? 0x81 : 0x80;
        if (channels[i].radar)
            channel[4] |= NcmWmiChannelDfs;
        channel[5] = (channels[i].power << 8) | (channels[i].power << 16);
    }
    return total;
}

uint32_t NcmWmiBuildRuntimeScan(uint32_t *out, uint32_t words,
                                const NcmScanChannel *channels, uint32_t count,
                                uint32_t timeMs)
{
    uint32_t total, i;
    if (!channels || !timeMs)
        return 0;
    total = NcmWmiInitPassiveScan(out, words, count);
    if (!total)
        return 0;
    out[7] = 110;
    out[8] = 30;
    out[13] = timeMs;
    for (i = 0; i < count; ++i)
        out[41 + i] = channels[i].frequency;
    return total;
}
