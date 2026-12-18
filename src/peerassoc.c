#include "peerassoc.h"

int NcmWmiBuildPeerAssoc(uint32_t *out, uint32_t capacityWords,
                               uint32_t *writtenWords,
                               const NcmPeerAssoc *arg)
{
    static const uint8_t densityUs[] = {0, 1, 1, 1, 2, 4, 8, 16};
    uint32_t i, rateWords, htWords, htCount = 0, total, pos, any = 0;
    uint8_t *rateBytes;
    if (!writtenWords)
        return -1;
    *writtenWords = 0;
    if (!out || !arg || (arg->mac[0] & 1) || arg->vdevId > 0xffff ||
        !arg->associationId || arg->associationId > 2007 ||
        !arg->listenInterval || arg->listenInterval > 65535 ||
        !arg->rateCount || arg->rateCount > NcmPeerAssocMaxRates)
        return -1;
    if (arg->vht80 && (!(arg->htMcs & 0xff) ||
        (arg->vhtRxMcsMap & 3) == 3 || (arg->vhtTxMcsMap & 3) == 3))
        return -1;
    for (i = 0; i < 6; ++i) any |= arg->mac[i];
    if (!any) return -1;
    rateWords = (arg->rateCount + 3) / 4;
    for (i = 0; i < 16; ++i)
        htCount += (arg->htMcs >> i) & 1u;
    htWords = (htCount + 3) / 4;
    total = NcmPeerAssocFixedWords + 12 + rateWords + htWords;
    if (capacityWords < total)
        return -1;
    for (i = 0; i < total; ++i) out[i] = 0;
    out[0] = 0x006500f4;
    out[1] = (uint32_t)arg->mac[0] | ((uint32_t)arg->mac[1] << 8) |
             ((uint32_t)arg->mac[2] << 16) | ((uint32_t)arg->mac[3] << 24);
    out[2] = (uint32_t)arg->mac[4] | ((uint32_t)arg->mac[5] << 8);
    out[3] = arg->vdevId;
    out[4] = 1; /* new association */
    out[5] = arg->associationId;
    out[6] = arg->peerFlags;
    out[7] = arg->capabilities;
    out[8] = arg->listenInterval;
    out[10] = arg->maxMpdu;
    out[13] = 1; /* one spatial stream, legacy 11g */
    out[15] = 1; /* MODE_11G */
    out[18] = arg->rateCount;
    if (htCount) {
        out[6] |= 0x1002; /* HT and QoS */
        out[9] = 0x0c | (arg->ht20Sgi ? 0x20u : 0u);
        out[10] = (1u << (13 + (arg->htAmpdu & 3))) - 1;
        out[11] = densityUs[(arg->htAmpdu >> 2) & 7];
        out[12] = 8u | (arg->htMcs & 0xff00 ? 1u : 0u);
        if (arg->ht20Sgi)
            out[12] |= 4u; /* WMI_HOST_RC_SGI_FLAG */
        out[13] = arg->htMcs & 0xff00 ? 2u : 1u;
        out[15] = 5; /* MODE_11NG_HT20 */
        out[19] = htCount;
    }
    if (arg->vht80) {
        uint32_t ampdu = (1u << (13 + ((arg->vhtCapabilities >> 23) & 7))) - 1;
        out[6] |= 0x06000000; /* VHT and 80 MHz */
        if (arg->htLdpc && (arg->vhtCapabilities & 0x10u)) {
            out[6] |= 0x00010000u; /* WMI_PEER_LDPC */
            out[9] |= 1u; /* HT LDPC receive capability of the AP */
        }
        if (ampdu > out[10])
            out[10] = ampdu;
        out[13] = (arg->vhtRxMcsMap & 12) == 12 ? 1u : 2u;
        out[14] = arg->vhtCapabilities;
        out[15] = 10; /* MODE_11AC_VHT80 */
    }
    out[45] = 0xffffffff; /* no punctured subchannels */
    pos = NcmPeerAssocFixedWords;
    out[pos++] = 0x00110000 | (rateWords * 4);
    rateBytes = (uint8_t *)(out + pos);
    for (i = 0; i < arg->rateCount; ++i) rateBytes[i] = arg->rates[i];
    pos += rateWords;
    out[pos++] = 0x00110000 | (htWords * 4);
    rateBytes = (uint8_t *)(out + pos);
    for (i = 0; i < 16; ++i)
        if (arg->htMcs & (1u << i))
            *rateBytes++ = (uint8_t)i;
    pos += htWords;
    out[pos++] = 0x00660014; /* VHT rate set */
    if (arg->vht80) {
        // Preserve the peer's direction and MCS limit for the first two streams.
        out[pos + 1] = arg->vhtRxMcsMap | 0xfff0u;
        out[pos + 3] = arg->vhtTxMcsMap | 0xfff0u;
    }
    pos += 5;
    for (i = 0; i < 4; ++i)
        out[pos++] = 0x00120000; /* empty HE, MLO, EHT and partner arrays */
    *writtenWords = pos;
    return 0;
}
