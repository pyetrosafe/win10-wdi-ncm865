#include "wlfwrange.h"

int NcmWlfwValidateRanges(const NcmWlfwRange *ranges, uint32_t count)
{
    uint32_t i, j;
    if (!ranges || !count || count > 8)
        return -1;
    for (i = 0; i < count; ++i) {
        const NcmWlfwRange *r = &ranges[i];
        uint64_t end, allocationEnd;
        if (!r->size || !r->address || (r->address & 0xffff) ||
            !r->allocationBytes || r->allocation > UINT64_MAX - r->allocationBytes ||
            r->address > UINT64_MAX - r->size)
            return -1;
        end = r->address + r->size;
        allocationEnd = r->allocation + r->allocationBytes;
        if (r->address < r->allocation || end > allocationEnd ||
            end > 0x100000000ULL)
            return -1;
        for (j = 0; j < i; ++j) {
            uint64_t otherEnd = ranges[j].address + ranges[j].size;
            if (r->address < otherEnd && ranges[j].address < end)
                return -1;
        }
    }
    return 0;
}
