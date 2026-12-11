#include "httplan.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    uint32_t cmd[NcmHttSetupWords];
    assert(NcmHttBuildRxSetup(cmd, NcmHttSetupWords, 0x100000,
                              0x102000, 0x102004, 512) == 0);
    assert(cmd[0] == 0x0205000b && cmd[1] == 0x100000);
    assert(cmd[3] == 0x00020400 && cmd[4] == 0x102000 && cmd[6] == 0x102004);
    assert(cmd[12] == 0);
    assert(NcmHttBuildRxSetup(cmd, NcmHttSetupWords, 0x100001,
                             0x102000, 0x102004, 512) != 0);
    assert(NcmHttBuildRxSetup(cmd, NcmHttSetupWords, 0x100000,
                             0x102000, 0x102000, 512) != 0);
    assert(NcmHttBuildRxSetup(cmd, NcmHttSetupWords, 0x100000,
                             0x102000, 0x102004, 513) != 0);
    assert(NcmHttBuildMacRx(cmd, NcmHttSetupWords, 0x200000,
                            0x202000, 0x202004, 1) == 0);
    assert(cmd[0] == 0x0100010b && cmd[3] == 0x02021000 &&
           cmd[11] == 0x003e0000 && cmd[12] == 512);
    assert(NcmHttBuildRxError(cmd, NcmHttSetupWords, 0x200000,
                             0x202000, 0x202004, 1) == 0);
    assert(cmd[0] == 0x0007010b && cmd[3] == 0x00082000 &&
           cmd[11] == 0x00200008);
    assert(NcmHttBuildMacRx(cmd, NcmHttSetupWords, 0x200000,
                            0x202000, 0x202004, 3) != 0);
    puts("HTT RX setup serialization tests passed");
    return 0;
}
