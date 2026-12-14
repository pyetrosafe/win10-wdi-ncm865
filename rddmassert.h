#ifndef NCM_RDDM_ASSERT_H
#define NCM_RDDM_ASSERT_H
#include <stdint.h>
typedef struct {
    uint32_t function;
    uint32_t caller;
    uint32_t line;
} NcmRddmAssert;
/* Extract numeric fields only; never copy target-origin text to output. */
int NcmRddmFindAssert(const uint8_t *data, uint32_t bytes, NcmRddmAssert *out);
#endif
