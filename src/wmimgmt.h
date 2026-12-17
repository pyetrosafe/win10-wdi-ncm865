#ifndef NCM_WMI_MGMT_H
#define NCM_WMI_MGMT_H
#include <stdint.h>
/* Builds a WMI MGMT_TX_SEND payload only. The caller owns a live DMA mapping
 * covering the entire frame until the matching TX completion or safe reset,
 * ensures regulatory permission, and keeps input and output disjoint. */
int NcmWmiBuildMgmtTx(uint32_t *out, uint32_t capacityWords, uint32_t *writtenWords,
                      uint32_t vdevId, uint32_t descriptorId, uint32_t frequency,
                      uint64_t dmaAddress, const uint8_t *frame, uint32_t frameBytes);
/* Match a complete HTC/WMI TX completion and extract firmware TX status. */
int NcmWmiMatchMgmtTxCompletion(const uint8_t *frame, uint32_t bytes,
                               uint8_t endpoint, uint32_t descriptorId,
                               uint32_t *firmwareStatus, uint32_t *pdevId);
#endif
