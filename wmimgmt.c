#include "wmimgmt.h"
static uint32_t Le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
int NcmWmiBuildMgmtTx(uint32_t *out, uint32_t capacityWords, uint32_t *writtenWords,
                      uint32_t vdevId, uint32_t descriptorId, uint32_t frequency,
                      uint64_t dmaAddress, const uint8_t *frame, uint32_t frameBytes)
{
    uint32_t download, total, i;
    uint8_t *destination;
    if (!writtenWords) return -1;
    *writtenWords = 0;
    if (!out || !frame || vdevId > 0xffff || !descriptorId || !dmaAddress ||
        frameBytes < 24 || frameBytes > 2304 ||
        dmaAddress > UINT64_MAX - frameBytes + 1)
        return -1;
    download = frameBytes < 64 ? frameBytes : 64;
    total = 10 + (download + 3) / 4;
    if (capacityWords < total) return -1;
    for (i = 0; i < total; ++i) out[i] = 0;
    out[0] = 0x01a60020;
    out[1] = vdevId; out[2] = descriptorId; out[3] = frequency;
    out[4] = (uint32_t)dmaAddress; out[5] = (uint32_t)(dmaAddress >> 32);
    out[6] = frameBytes; out[7] = download;
    out[9] = 0x00110000 | download;
    destination = (uint8_t *)(out + 10);
    for (i = 0; i < download; ++i) destination[i] = frame[i];
    *writtenWords = total;
    return 0;
}
int NcmWmiMatchMgmtTxCompletion(const uint8_t *frame, uint32_t bytes,
                               uint8_t endpoint, uint32_t descriptorId,
                               uint32_t *firmwareStatus, uint32_t *pdevId)
{
    uint32_t payload, trailer, tlv;
    if (!frame || !endpoint || !descriptorId || !firmwareStatus || !pdevId || bytes < 28 ||
        frame[0] != endpoint || (Le32(frame + 8) & 0xffffff) != 0x7006)
        return -1;
    payload = Le32(frame) >> 16;
    if (payload > bytes - 8 || payload < 20) return -1;
    trailer = (frame[1] & 2) ? frame[4] : 0;
    if (trailer > payload - 20) return -1;
    tlv = Le32(frame + 12);
    if ((tlv >> 16) != 0x1a7 || (tlv & 0xffff) < 12 ||
        (tlv & 0xffff) > payload - trailer - 8 ||
        Le32(frame + 16) != descriptorId)
        return -1;
    *firmwareStatus = Le32(frame + 20);
    *pdevId = Le32(frame + 24);
    return 0;
}
