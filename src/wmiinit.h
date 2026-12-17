#ifndef NCM_WMI_INIT_H
#define NCM_WMI_INIT_H

#include <stdint.h>

/* WCN7850 single-pdev, no host-memory chunks; excludes the WMI/HTC headers. */
enum { NcmWmiInitWords = 82 };
int NcmWmiBuildInit(uint32_t *out, uint32_t capacityWords,
                    uint32_t rfChains, uint32_t memoryRequests,
                    uint32_t regCcExtSupported);

/* Checks the 802.11d offload bit in a complete WMI SERVICE_READY event. */
int NcmWmiSupports11d(const uint8_t *frame, uint32_t bytes);
uint32_t NcmWmiBaseVhtCapabilities(const uint8_t *frame, uint32_t bytes);

/* Explicit status and acknowledgement checks for the diagnostic cycle. */
enum { NcmWmiProbeStatusCount = 8, NcmWmiProbeAckCount = 4 };
int NcmWmiProbeComplete(const uint32_t *status, const uint32_t *ack);

#endif
