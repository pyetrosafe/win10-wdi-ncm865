#include "rddmassert.h"

static int Match(const uint8_t *data, uint32_t bytes, uint32_t *pos,
                 const char *text)
{
    uint32_t p = *pos;
    while (*text) {
        if (p >= bytes || data[p++] != (uint8_t)*text++) return -1;
    }
    *pos = p;
    return 0;
}
static int Number(const uint8_t *data, uint32_t bytes, uint32_t *pos,
                  uint32_t base, uint32_t *value)
{
    uint32_t n = 0, digits = 0, p = *pos;
    while (p < bytes) {
        uint8_t c = data[p];
        uint32_t d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (base == 16 && c >= 'a' && c <= 'f') d = c - 'a' + 10;
        else if (base == 16 && c >= 'A' && c <= 'F') d = c - 'A' + 10;
        else break;
        if (d >= base || n > (UINT32_MAX - d) / base) return -1;
        n = n * base + d;
        ++p; ++digits;
    }
    if (!digits) return -1;
    *pos = p; *value = n;
    return 0;
}
int NcmRddmFindAssert(const uint8_t *data, uint32_t bytes, NcmRddmAssert *out)
{
    uint32_t i;
    if (!data || !out) return -1;
    for (i = 0; i < bytes; ++i) {
        uint32_t pos = i;
        NcmRddmAssert result;
        if (Match(data, bytes, &pos, "Asserted in:0x") ||
            Number(data, bytes, &pos, 16, &result.function) ||
            Match(data, bytes, &pos, ":0x") ||
            Number(data, bytes, &pos, 16, &result.caller) ||
            Match(data, bytes, &pos, ", line#") ||
            Number(data, bytes, &pos, 10, &result.line))
            continue;
        *out = result;
        return 0;
    }
    return -1;
}
