#include "rsn.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    uint8_t rsn[] = {1,0,0,0x0f,0xac,4,1,0,0,0x0f,0xac,4,
                     1,0,0,0x0f,0xac,2,0,0};
    NcmRsnInfo info;
    uint32_t i;
    assert(NcmParseRsn(rsn, sizeof(rsn), &info) == 0);
    assert(info.groupCcmp && info.pairwiseCcmp && info.akmPsk);
    assert(!info.mfpRequired && !info.mfpCapable);
    for (i = 0; i < sizeof(rsn) - 2; ++i)
        assert(NcmParseRsn(rsn, i, &info) != 0);
    rsn[18] = 0x40;
    assert(NcmParseRsn(rsn, sizeof(rsn), &info) != 0);
    rsn[18] = 0xc0;
    assert(NcmParseRsn(rsn, sizeof(rsn), &info) == 0);
    assert(info.mfpRequired && info.mfpCapable);
    rsn[18] = 0; rsn[17] = 8;
    assert(NcmParseRsn(rsn, sizeof(rsn), &info) == 0 && !info.akmPsk);
    rsn[6] = 0xff; rsn[7] = 0xff;
    assert(NcmParseRsn(rsn, sizeof(rsn), &info) != 0);
    puts("RSN capability parsing tests passed");
    return 0;
}
