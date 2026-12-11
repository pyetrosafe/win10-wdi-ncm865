#ifndef NCM_HTT_PLAN_H
#define NCM_HTT_PLAN_H

#include <stdint.h>

enum { NcmHttSetupWords = 13 };
/* WCN7850 host-to-firmware RX buffer ring; serialization only. */
int NcmHttBuildRxSetup(uint32_t *out, uint32_t words, uint64_t ring,
                       uint64_t head, uint64_t tail, uint32_t entries);
int NcmHttBuildMacRx(uint32_t *out, uint32_t words, uint64_t ring,
                     uint64_t head, uint64_t tail, uint32_t pdev);
int NcmHttBuildRxError(uint32_t *out, uint32_t words, uint64_t ring,
                       uint64_t head, uint64_t tail, uint32_t pdev);

#endif
