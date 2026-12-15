#include "httplan.h"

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
