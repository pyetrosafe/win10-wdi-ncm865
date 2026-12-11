#include "htccredit.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    uint8_t frame[] = {2,2,12,0,8,0,0,0, 0,0,0,0, 1,4,0,0, 2,3,0,0};
    uint32_t credits = 1, reports = 0;
    assert(NcmHtcApplyCredits(frame, sizeof(frame), 2, &credits, &reports) == 0);
    assert(credits == 4 && reports == 1);
    assert(NcmHtcApplyCredits(frame, sizeof(frame), 1, &credits, &reports) == 0);
    assert(credits == 4 && reports == 1);
    frame[13] = 8;
    assert(NcmHtcApplyCredits(frame, sizeof(frame), 2, &credits, &reports) != 0);
    assert(credits == 4 && reports == 1);
    frame[13] = 4;
    frame[4] = 13;
    assert(NcmHtcApplyCredits(frame, sizeof(frame), 2, &credits, &reports) != 0);
    puts("HTC credit trailer tests passed");
    return 0;
}
