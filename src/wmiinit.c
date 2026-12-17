#include "wmiinit.h"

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
