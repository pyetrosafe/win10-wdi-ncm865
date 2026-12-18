#include "wmivdev.h"
#include "wmiscan.h"

static int NcmWmiBuildVdevChannel(uint32_t *out, uint32_t words,
                                  uint32_t frequency, uint32_t center,
                                  uint32_t mode, uint32_t powerHalfDbm,
                                  uint32_t beaconInterval, uint32_t dtim,
                                  uint32_t chains)
{
    uint32_t i;
    if (!out || words < NcmWmiVdevStartWords ||
        powerHalfDbm > 255 || !beaconInterval || beaconInterval > 65535 ||
        !dtim || dtim > 255 || !chains || chains > 2)
        return -1;
    for (i = 0; i < NcmWmiVdevStartWords; ++i) out[i] = 0;
    out[0] = 0x00580070; /* 29 words including TLV header */
    out[3] = beaconInterval;
    out[4] = dtim;
    out[5] = 8; /* LDPC receive */
    out[19] = out[20] = chains;
    out[28] = 0xffffffff; /* Linux passes the inverse of the puncture map */
    out[29] = 0x00500018;
    out[30] = frequency;
    out[31] = center;
    out[33] = mode;
    out[34] = (powerHalfDbm << 8) | (powerHalfDbm << 16);
    out[35] = powerHalfDbm << 8;
    out[36] = 0x00120000; /* empty NOA array */
    return 0;
}

int NcmWmiBuildPassiveVdevStart(uint32_t *out, uint32_t words,
                                uint32_t frequency, uint32_t powerHalfDbm,
                                uint32_t beaconInterval, uint32_t dtim,
                                uint32_t chains)
{
    if (frequency < 2412 || frequency > 2462 || (frequency - 2412) % 5)
        return -1;
    return NcmWmiBuildVdevChannel(out, words, frequency, frequency, 0x81,
                                  powerHalfDbm, beaconInterval, dtim, chains);
}

int NcmWmiBuildStaVdevStart(uint32_t *out, uint32_t words,
                             const uint8_t *rules, uint32_t rulesBytes,
                             uint32_t frequency, uint32_t center,
                             uint32_t beaconInterval, uint32_t dtim,
                             uint32_t chains)
{
    uint32_t power, mode = 1; /* MODE_11G */
    if (center) {
        if (NcmWmiVht80Policy(rules, rulesBytes, frequency, center, &power, 0) != NcmVht80Candidate)
            return -1;
        mode = 10u | (1u << 11) | (1u << 12); /* VHT80, HT and VHT */
    } else if (NcmWmiRegAllowsStaTx(rules, rulesBytes, frequency, &power)) {
        return -1;
    }
    return NcmWmiBuildVdevChannel(out, words, frequency, center ? center : frequency,
                                  mode, power * 2, beaconInterval, dtim, chains);
}

static uint32_t NcmVdevLe32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int NcmWmiParseVdevStartResponse(const uint8_t *frame, uint32_t bytes,
                                  uint8_t endpoint, uint32_t vdev,
                                  uint32_t *request, uint32_t *status)
{
    uint32_t payload, trailer, tlv;
    if (!frame || !request || !status || bytes < 32 || frame[0] != endpoint)
        return -1;
    payload = NcmVdevLe32(frame) >> 16;
    trailer = (frame[1] & 2) ? frame[4] : 0;
    if (payload < 24 || payload > bytes - 8 || trailer > payload - 24 ||
        (NcmVdevLe32(frame + 8) & 0xffffffu) != 0x5001)
        return -1;
    tlv = NcmVdevLe32(frame + 12);
    if ((tlv >> 16) != 0x28 || (tlv & 0xffffu) < 16 ||
        (tlv & 0xffffu) > payload - trailer - 8 ||
        NcmVdevLe32(frame + 16) != vdev || NcmVdevLe32(frame + 24))
        return -1;
    *request = NcmVdevLe32(frame + 20);
    *status = NcmVdevLe32(frame + 28);
    return 0;
}

int NcmWmiFindSinglePdev(const uint8_t *frame, uint32_t bytes, uint32_t *pdevId,
                        uint32_t *ht20Sgi)
{
    return NcmWmiFindBandPdev(frame, bytes, pdevId, ht20Sgi, 0);
}

int NcmWmiFindBandPdev(const uint8_t *frame, uint32_t bytes, uint32_t *pdevId,
                      uint32_t *ht20Sgi, int fiveGhz)
{
    const uint32_t htOffset = fiveGhz ? 60u : 28u;
    const uint32_t band = fiveGhz ? 2u : 1u;
    uint32_t payload, trailer, pos, end;
    if (ht20Sgi)
        *ht20Sgi = 0;
    if (!frame || !pdevId || bytes < 12 ||
        (NcmVdevLe32(frame + 8) & 0xffffff) != 0x4009)
        return -1;
    payload = NcmVdevLe32(frame) >> 16;
    if (payload < 4 || payload > bytes - 8)
        return -1;
    trailer = (frame[1] & 2) ? frame[4] : 0;
    if (trailer > payload - 4)
        return -1;
    pos = 12;
    end = 8 + payload - trailer;
    while (pos < end) {
        uint32_t hdr, length, arrayEnd;
        if (end - pos < 4)
            return -1;
        hdr = NcmVdevLe32(frame + pos);
        length = hdr & 0xffff;
        pos += 4;
        if (length > end - pos)
            return -1;
        arrayEnd = pos + length;
        if ((hdr >> 16) == 0x12) {
            while (pos < arrayEnd) {
                uint32_t nested, n, id;
                if (arrayEnd - pos < 4)
                    return -1;
                nested = NcmVdevLe32(frame + pos);
                n = nested & 0xffff;
                pos += 4;
                if (n > arrayEnd - pos)
                    return -1;
                if ((nested >> 16) == 0x210 && n >= 20 &&
                    NcmVdevLe32(frame + pos) == 0 &&
                    NcmVdevLe32(frame + pos + 8) == 0) {
                    id = NcmVdevLe32(frame + pos + 4) & 0xffff;
                    if (!id)
                        return -1;
                    *pdevId = id;
                    if (ht20Sgi && n >= htOffset + 4 && (NcmVdevLe32(frame + pos + 16) & band)) {
                        *ht20Sgi = (NcmVdevLe32(frame + pos + htOffset) & 3) == 3;
                    }
                    return 0;
                }
                pos += n;
            }
        }
        pos = arrayEnd;
    }
    return -1;
}

/* Linux v6.12 ath12k_wmi_vdev_create; no HTC or command header. */
int NcmWmiBuildStation(uint32_t *out, uint32_t words, const uint8_t mac[6],
                       uint32_t pdevId, uint32_t chains)
{
    uint32_t i, any = 0;
    if (!out || words < NcmWmiVdevCreateWords || !mac || (mac[0] & 1) ||
        !pdevId || pdevId > 0xffff || !chains || chains > 8)
        return -1;
    for (i = 0; i < 6; ++i)
        any |= mac[i];
    if (!any)
        return -1;
    for (i = 0; i < NcmWmiVdevCreateWords; ++i)
        out[i] = 0;
    out[0] = 0x0056002c; /* VDEV_CREATE, 44-byte body */
    out[2] = 2; /* station, vdev id and subtype are zero */
    out[4] = (uint32_t)mac[0] | ((uint32_t)mac[1] << 8) |
             ((uint32_t)mac[2] << 16) | ((uint32_t)mac[3] << 24);
    out[5] = (uint32_t)mac[4] | ((uint32_t)mac[5] << 8);
    out[6] = 2;
    out[7] = pdevId;
    out[11] = 0xff; /* invalid stats ID; stats_id_valid remains zero */
    out[12] = 0x00120020; /* two stream structures */
    out[13] = out[17] = 0x019b000c;
    out[14] = 0; out[15] = chains; out[16] = chains;
    out[18] = 1; out[19] = chains; out[20] = chains;
    return 0;
}
