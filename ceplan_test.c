#include "ceplan.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    NcmCeRingPlan p;
    uint32_t desc[2];
    assert(NcmCePlanRing(&p, NcmCeSource, 0, 16, 0x12345000, 0x12346000) == 0);
    assert(p.r0 == 0x01b80000 && p.r2 == 0x01b80400);
    assert(p.ringId == 64 && p.entryDwords == 4 && p.ringDwords == 64);
    assert(p.baseHighSize == 0x4000 && p.idRegister == 4 && p.miscRegister == 0x42);
    assert(NcmCePlanRing(&p, NcmCeReceiveBuffer, 1, 512, 0x12347000, 0x12348000) == 0);
    assert(p.r0 == 0x01b83000 && p.r2 == 0x01b83400);
    assert(p.ringId == 82 && p.ringDwords == 1024 && p.baseHighSize == 0x40000);
    assert(NcmCePlanRing(&p, NcmCeReceiveStatus, 1, 512, 0x12349000, 0x1234a000) == 0);
    assert(p.r0 == 0x01b83058 && p.r2 == 0x01b83408);
    assert(p.ringId == 101 && p.ringDwords == 2048 && p.idRegister == 0x6504);
    assert(NcmCeEncodeReceive(desc, UINT64_C(0x1234567800)) == 0);
    assert(desc[0] == 0x34567800 && desc[1] == 0x12);
    assert(NcmCeEncodeReceive(desc, 0x123) != 0);
    assert(NcmCePlanRing(&p, NcmCeSource, 12, 16, 0x1000, 0x2000) != 0);
    assert(NcmCePlanRing(&p, NcmCeSource, 0, 17, 0x1000, 0x2000) != 0);
    assert(NcmCePlanRing(&p, NcmCeSource, 0, 16, UINT64_C(1) << 40, 0x2000) != 0);
    puts("CE plan tests passed");
    return 0;
}
