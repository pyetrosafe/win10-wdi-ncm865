#include "rsn.h"

static uint32_t Le16(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
}

static int Suite(const uint8_t *p, uint8_t type)
{
    return p[0] == 0x00 && p[1] == 0x0f && p[2] == 0xac && p[3] == type;
}

int NcmParseRsn(const uint8_t *payload, uint32_t bytes, NcmRsnInfo *out)
{
    NcmRsnInfo result = {0};
    uint32_t pos, count, i, caps;
    if (!payload || !out || bytes < 8 || Le16(payload) != 1)
        return -1;
    result.groupCcmp = (uint8_t)Suite(payload + 2, 4);
    pos = 6;
    count = Le16(payload + pos); pos += 2;
    if (!count || count > (bytes - pos) / 4)
        return -1;
    for (i = 0; i < count; ++i, pos += 4)
        if (Suite(payload + pos, 4)) result.pairwiseCcmp = 1;
    if (bytes - pos < 2)
        return -1;
    count = Le16(payload + pos); pos += 2;
    if (!count || count > (bytes - pos) / 4)
        return -1;
    for (i = 0; i < count; ++i, pos += 4)
        if (Suite(payload + pos, 2)) result.akmPsk = 1;
    if (bytes - pos == 1)
        return -1;
    if (bytes - pos >= 2) {
        caps = Le16(payload + pos); pos += 2;
        result.mfpRequired = (uint8_t)((caps >> 6) & 1);
        result.mfpCapable = (uint8_t)((caps >> 7) & 1);
    }
    /* A PMKID count, if present, must be complete, followed by at most
     * the optional four-byte group-management cipher suite. */
    if (bytes - pos) {
        if (bytes - pos < 2) return -1;
        count = Le16(payload + pos); pos += 2;
        if (count > (bytes - pos) / 16) return -1;
        pos += count * 16;
        if (bytes - pos != 0 && bytes - pos != 4) return -1;
    }
    if (result.mfpRequired && !result.mfpCapable)
        return -1;
    *out = result;
    return 0;
}
