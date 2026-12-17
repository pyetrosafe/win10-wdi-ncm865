#include "wmiinit.h"

static uint32_t NcmInitLe32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

uint8_t NcmWmiBaseVhtAmpduExponent(const uint8_t *frame, uint32_t bytes)
{
    enum { ReadyTlv = 0x00200080, ReadyTlvEnd = 144, VhtCapsOffset = 60 };
    uint32_t payload, trailer;

    if (!frame || bytes < ReadyTlvEnd || !frame[0] ||
        (NcmInitLe32(frame + 8) & 0xffffff) != 1 ||
        NcmInitLe32(frame + 12) != ReadyTlv)
        return 0;
    payload = NcmInitLe32(frame) >> 16;
    trailer = (frame[1] & 2) ? frame[4] : 0;
    if (payload > bytes - 8 || payload < ReadyTlvEnd - 8 + trailer)
        return 0;
    return (uint8_t)((NcmInitLe32(frame + VhtCapsOffset) >> 23) & 7);
}

int NcmWmiSupports11d(const uint8_t *frame, uint32_t bytes)
{
    enum { Service11d = 118, Services = 128, BitsPerWord = 4 };
    uint32_t payload, trailer, pos = 12, end;
    int found = 0, supported = 0;
    if (!frame || bytes < 12 || !frame[0] || (NcmInitLe32(frame + 8) & 0xffffff) != 1)
        return 0;
    payload = NcmInitLe32(frame) >> 16;
    trailer = (frame[1] & 2) ? frame[4] : 0;
    if (payload < 4 || payload > bytes - 8 || trailer > payload - 4)
        return 0;
    end = 8 + payload - trailer;
    while (pos < end) {
        uint32_t header, length;
        if (end - pos < 4)
            return 0;
        header = NcmInitLe32(frame + pos);
        length = header & 0xffff;
        pos += 4;
        if (length > end - pos)
            return 0;
        if ((header >> 16) == 0x10 && !found) {
            /* The base bitmap uses only the low four bits of each word. */
            if (length < (Services / BitsPerWord) * 4)
                return 0;
            supported = (frame[pos + (Service11d / BitsPerWord) * 4] &
                         (1u << (Service11d % BitsPerWord))) != 0;
            found = 1;
        }
        pos += length;
    }
    return supported;
}

int NcmWmiProbeComplete(const uint32_t *status, const uint32_t *ack)
{
    uint32_t i;
    if (!status || !ack)
        return 0;
    for (i = 0; i < NcmWmiProbeStatusCount; ++i)
        if (status[i] != 0)
            return 0;
    for (i = 0; i < NcmWmiProbeAckCount; ++i)
        if (ack[i] != 1)
            return 0;
    return 1;
}

/* Linux v6.12 ath12k_wmi_init_wcn7850 and ath12k_init_cmd_send.
 * This is serialization only, not a claim that the datapath is ready.
 * uint32_t words are little-endian on the supported Windows x64 target.
 */
int NcmWmiBuildInit(uint32_t *out, uint32_t capacityWords,
                    uint32_t rfChains, uint32_t memoryRequests,
                    uint32_t regCcExtSupported)
{
    uint32_t *cfg, i, chainMask;
    if (!out || capacityWords < NcmWmiInitWords ||
        !rfChains || rfChains > 8 || memoryRequests || regCcExtSupported > 1)
        return -1;
    for (i = 0; i < NcmWmiInitWords; ++i)
        out[i] = 0;
    out[0] = (0x4au << 16) | 28u;
    /* Six ABI words and num_host_mem_chunks remain zero as in ath12k. */
    cfg = out + 8;
    cfg[0] = (0x4bu << 16) | 288u;
    cfg[1] = 4; cfg[2] = 16; cfg[3] = 3; cfg[4] = 3;
    cfg[5] = 2; cfg[6] = 32; cfg[7] = 16;
    chainMask = (1u << rfChains) - 1;
    cfg[8] = chainMask; cfg[9] = chainMask;
    cfg[10] = 100; cfg[11] = 100; cfg[12] = 100; cfg[13] = 40;
    cfg[14] = 1; cfg[15] = 4; cfg[16] = 3; cfg[17] = 3; cfg[18] = 8;
    cfg[22] = 1024; cfg[28] = 2; cfg[29] = 1024; cfg[30] = 10;
    cfg[31] = 1; cfg[32] = 8; cfg[33] = 2; cfg[34] = 32; cfg[35] = 22;
    cfg[44] = 1u << 5;
    cfg[54] = 1;
    cfg[57] = 1;
    cfg[68] = 1u << 9;
    cfg[69] = regCcExtSupported << 4;
    out[81] = 0x00120000u; /* empty array of host-memory chunks */
    return 0;
}
