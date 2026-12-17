#ifndef NCM_HTC_CREDIT_H
#define NCM_HTC_CREDIT_H
#include <stdint.h>

/* Parse complete HTC frame trailer and add credits for a single endpoint. */
int NcmHtcApplyCredits(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                       uint32_t *credits, uint32_t *reports);
#endif
