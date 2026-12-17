#ifndef NCM_WLFW_RANGE_H
#define NCM_WLFW_RANGE_H
#include <stdint.h>

typedef struct {
    uint64_t allocation;
    uint64_t allocationBytes;
    uint64_t address;
    uint32_t size;
} NcmWlfwRange;

/* Validate physical DMA ranges before publishing them. This does not prove
 * device address translation, firmware acceptance or DMA quiescence. */
int NcmWlfwValidateRanges(const NcmWlfwRange *ranges, uint32_t count);
#endif
