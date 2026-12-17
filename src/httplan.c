#include "httplan.h"

static uint32_t NcmHttLe32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int NcmHttBuildTxStats(uint32_t out[NcmHttTxStatsWords], uint32_t pdev, uint64_t cookie)
{
    uint32_t i;
    if (!out || pdev > 2 || !cookie)
        return -1;
    for (i = 0; i < NcmHttTxStatsWords; ++i)
        out[i] = 0;
    out[0] = 0x00080010u | (1u << (8 + pdev)); /* TX_DE_INFO */
    out[6] = (uint32_t)cookie;
    out[7] = (uint32_t)(cookie >> 32);
    return 0;
}

int NcmHttReadTxStats(NcmHttTxStats *stats, const uint8_t *frame, uint32_t bytes,
                       uint8_t endpoint, uint64_t cookie)
{
    NcmHttTxStats next;
    uint32_t payload, trailer, info, offset, end;
    if (!stats || !frame || !cookie)
        return -1;
    if (bytes < 24 || frame[0] != endpoint || frame[8] != 0x1c ||
        NcmHttLe32(frame + 12) != (uint32_t)cookie ||
        NcmHttLe32(frame + 16) != (uint32_t)(cookie >> 32))
        return 1;
    payload = NcmHttLe32(frame) >> 16;
    trailer = (frame[1] & 2) ? frame[4] : 0;
    info = NcmHttLe32(frame + 20);
    if (payload < 16 || payload > bytes - 8 || trailer > payload - 16 ||
        (info & 0xff) != 8 || ((info >> 8) & 7) > 1 ||
        (info >> 16) > payload - trailer - 16)
        return -1;
    next = *stats;
    end = 24 + (info >> 16);
    for (offset = 24; offset < end;) {
        uint32_t tlv, length, tag;
        if (end - offset < 4)
            return -1;
        tlv = NcmHttLe32(frame + offset);
        offset += 4;
        length = (tlv >> 12) & 0xfff;
        tag = tlv & 0xfff;
        if (length > end - offset)
            return -1;
        if (tag == 17 && length >= 16) {
            next.counters[NcmHttStatsM4] = NcmHttLe32(frame + offset + 12);
            next.present |= 1u << NcmHttStatsM4;
        } else if (tag == 18 && length >= 36) {
            next.counters[NcmHttStatsInvalidAst] = NcmHttLe32(frame + offset + 20);
            next.counters[NcmHttStatsEapolLookup] = NcmHttLe32(frame + offset + 32);
            next.present |= (1u << NcmHttStatsInvalidAst) | (1u << NcmHttStatsEapolLookup);
            if (length >= 76) {
                next.counters[NcmHttStatsDuplicateM4] = NcmHttLe32(frame + offset + 72);
                next.present |= 1u << NcmHttStatsDuplicateM4;
            }
        }
        offset += length;
    }
    next.done = (info >> 11) & 1;
    *stats = next;
    return 0;
}

int NcmHttBuildRxSetup(uint32_t *out, uint32_t words, uint64_t ring,
                       uint64_t head, uint64_t tail, uint32_t entries)
{
    uint32_t i;
    if (!out || words < NcmHttSetupWords || !ring || (ring & 7) ||
        !head || (head & 3) || !tail || (tail & 3) || head == tail ||
        (ring >> 40) || (head >> 40) || (tail >> 40) ||
        entries < 2 || (entries & (entries - 1)) || entries > 32767)
        return -1;
    for (i = 0; i < NcmHttSetupWords; ++i)
        out[i] = 0;
    out[0] = 0x0205000b; /* SW-to-SW, HOST1_TO_FW_RXBUF, pdev 0 */
    out[1] = (uint32_t)ring;
    out[2] = (uint32_t)(ring >> 32);
    out[3] = (2u << 16) | (entries * 2);
    out[4] = (uint32_t)head;
    out[5] = (uint32_t)(head >> 32);
    out[6] = (uint32_t)tail;
    out[7] = (uint32_t)(tail >> 32);
    return 0;
}

int NcmHttBuildMacRx(uint32_t *out, uint32_t words, uint64_t ring,
                     uint64_t head, uint64_t tail, uint32_t pdev)
{
    if (pdev < 1 || pdev > 2 ||
        NcmHttBuildRxSetup(out, words, ring, head, tail, 2048))
        return -1;
    out[0] = 0x0100000b | (pdev << 8); /* SW->HW RXDMA_HOST_BUF */
    out[3] |= 1u << 25; /* source loop-count disabled */
    out[11] = 62u << 16; /* 500 microseconds, rounded down to 8-us units */
    out[12] = 512; /* (2048 / 8) entries * 2 dwords */
    return 0;
}

int NcmHttBuildRxError(uint32_t *out, uint32_t words, uint64_t ring,
                       uint64_t head, uint64_t tail, uint32_t pdev)
{
    if (pdev < 1 || pdev > 2 ||
        NcmHttBuildRxSetup(out, words, ring, head, tail, 1024))
        return -1;
    out[0] = 0x0007000b | (pdev << 8); /* HW->SW RXDMA error */
    out[3] = (8u << 16) | (1024u * 8);
    out[11] = (32u << 16) | 8u;
    return 0;
}

int NcmHttBuildMacRxFilter(uint32_t *out, uint32_t words, uint32_t pdev,
                           uint32_t bufferBytes)
{
    uint32_t i;
    if (!out || words < NcmHttRxFilterWords || pdev < 1 || pdev > 2 ||
        bufferBytes <= NcmHttRxPayloadOffset || bufferBytes > 0xffff)
        return -1;
    for (i = 0; i < NcmHttRxFilterWords; ++i)
        out[i] = 0;
    out[0] = (1u << 26) | (pdev << 8) | 0x0c; /* MAC buffer ring, offsets valid */
    out[1] = bufferBytes;
    out[4] = 1u << 24; /* block acknowledgement requests */
    out[5] = (1u << 18) | (1u << 21) | (1u << 24); /* multicast, unicast, null */
    out[6] = (1u << 0) | (1u << 2) | (1u << 3); /* MPDU start, packet, MSDU end */
    out[7] = (NcmHttRxHeaderOffset << 16) | NcmHttRxPayloadOffset;
    out[8] = NcmHttRxMpduStartOffset << 16;
    return 0;
}
