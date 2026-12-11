#ifndef NCM_RSN_H
#define NCM_RSN_H
#include <stdint.h>

typedef struct {
    uint8_t groupCcmp;
    uint8_t pairwiseCcmp;
    uint8_t akmPsk;
    uint8_t mfpRequired;
    uint8_t mfpCapable;
} NcmRsnInfo;

/* Parses the payload of an IEEE 802.11 RSN information element.
 * Unknown cipher/AKM suites are ignored, not treated as supported. */
int NcmParseRsn(const uint8_t *payload, uint32_t bytes, NcmRsnInfo *out);
#endif
