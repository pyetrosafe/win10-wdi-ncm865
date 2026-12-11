#ifndef NCM_WMI_INIT_H
#define NCM_WMI_INIT_H

#include <stdint.h>

/* WCN7850 single-pdev, no host-memory chunks; excludes the WMI/HTC headers. */
enum { NcmWmiInitWords = 82 };
int NcmWmiBuildInit(uint32_t *out, uint32_t capacityWords,
                    uint32_t rfChains, uint32_t memoryRequests,
                    uint32_t regCcExtSupported);

#endif
