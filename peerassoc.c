#include "peerassoc.h"

int NcmWmiBuildPeerAssocLegacy(uint32_t *out, uint32_t capacityWords,
                               uint32_t *writtenWords,
                               const NcmPeerAssocLegacy *arg)
{
    uint32_t i, rateWords, total, pos, any = 0;
    uint8_t *rateBytes;
    if (!writtenWords)
        return -1;
    *writtenWords = 0;
    if (!out || !arg || (arg->mac[0] & 1) || arg->vdevId > 0xffff ||
        !arg->associationId || arg->associationId > 2007 ||
        !arg->listenInterval || arg->listenInterval > 65535 ||
        !arg->maxMpdu || !arg->rateCount || arg->rateCount > NcmPeerAssocMaxRates)
        return -1;
    for (i = 0; i < 6; ++i) any |= arg->mac[i];
    if (!any) return -1;
    rateWords = (arg->rateCount + 3) / 4;
    total = NcmPeerAssocFixedWords + 12 + rateWords;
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
    out[45] = 0xffffffff; /* no punctured subchannels */
    pos = NcmPeerAssocFixedWords;
    out[pos++] = 0x00110000 | (rateWords * 4);
    rateBytes = (uint8_t *)(out + pos);
    for (i = 0; i < arg->rateCount; ++i) rateBytes[i] = arg->rates[i];
    pos += rateWords;
    out[pos++] = 0x00110000; /* no HT rates */
    out[pos++] = 0x00660014; /* empty VHT rate set */
    pos += 5;
    for (i = 0; i < 4; ++i)
        out[pos++] = 0x00120000; /* empty HE, MLO, EHT and partner arrays */
    *writtenWords = pos;
    return 0;
}
