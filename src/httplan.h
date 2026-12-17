#ifndef NCM_HTT_PLAN_H
#define NCM_HTT_PLAN_H

#include <stdint.h>

enum { NcmHttSetupWords = 13 };
enum {
    NcmHttRxFilterWords = 17,
    NcmHttRxMpduStartOffset = 144,
    NcmHttRxHeaderOffset = 272,
    NcmHttRxPayloadOffset = 400
};
/* WCN7850 host-to-firmware RX buffer ring; serialization only. */
int NcmHttBuildRxSetup(uint32_t *out, uint32_t words, uint64_t ring,
                       uint64_t head, uint64_t tail, uint32_t entries);
int NcmHttBuildMacRx(uint32_t *out, uint32_t words, uint64_t ring,
                     uint64_t head, uint64_t tail, uint32_t pdev);
int NcmHttBuildRxError(uint32_t *out, uint32_t words, uint64_t ring,
                       uint64_t head, uint64_t tail, uint32_t pdev);
int NcmHttBuildMacRxFilter(uint32_t *out, uint32_t words, uint32_t pdev,
                           uint32_t bufferBytes);

enum { NcmHttTxStatsWords = 8 };
enum { NcmHttStatsM4, NcmHttStatsInvalidAst, NcmHttStatsEapolLookup,
       NcmHttStatsDuplicateM4, NcmHttStatsCount };
typedef struct {
    uint32_t counters[NcmHttStatsCount];
    uint32_t present;
    uint32_t done;
} NcmHttTxStats;
int NcmHttBuildTxStats(uint32_t out[NcmHttTxStatsWords], uint32_t pdev, uint64_t cookie);
/* Returns 0 for a matching valid fragment, 1 for unrelated traffic, -1 on error. */
int NcmHttReadTxStats(NcmHttTxStats *stats, const uint8_t *frame, uint32_t bytes,
                       uint8_t endpoint, uint64_t cookie);

#endif
