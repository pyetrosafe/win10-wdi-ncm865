#include "htccredit.h"

int NcmHtcApplyCredits(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                       uint32_t *credits, uint32_t *reports)
{
    uint32_t payload, trailer, pos, end, added = 0, count = 0;
    if (!frame || !credits || !reports || bytes < 8)
        return -1;
    payload = (uint32_t)frame[2] | ((uint32_t)frame[3] << 8);
    if (payload > bytes - 8)
        return -1;
    if (!(frame[1] & 2))
        return 0;
    trailer = frame[4];
    if (trailer > payload)
        return -1;
    pos = 8 + payload - trailer;
    end = 8 + payload;
    while (pos < end) {
        uint32_t len, i;
        uint8_t type;
        if (end - pos < 4)
            return -1;
        type = frame[pos];
        len = frame[pos + 1];
        pos += 4;
        if (len > end - pos)
            return -1;
        if (type == 1) {
            if (!len || (len & 3))
                return -1;
            for (i = 0; i < len; i += 4) {
                if (frame[pos + i] == endpoint) {
                    added += frame[pos + i + 1];
                    ++count;
                }
            }
        }
        pos += len;
    }
    if (*credits > UINT32_MAX - added || *reports > UINT32_MAX - count)
        return -1;
    *credits += added;
    *reports += count;
    return 0;
}
