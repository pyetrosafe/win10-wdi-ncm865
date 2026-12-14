#include "resetguard.h"
#include <assert.h>
#include <stdio.h>
static int32_t result;
static int stops, releases;
static int32_t Stop(void *owner)
{
    assert(owner);
    ++stops;
    return result;
}
static void Release(void *owner)
{
    assert(owner);
    ++releases;
}
int main(void)
{
    NcmDmaOwnership dma = {0};
    NcmStartupState startup = {0};
    void *owner = &dma;
    assert(NcmResetRegistersQuiescent(0, 0xff04, 0));
    assert(!NcmResetRegistersQuiescent(1, 0xff04, 0));
    assert(!NcmResetRegistersQuiescent(UINT32_MAX, 0xff04, 0));
    assert(!NcmResetRegistersQuiescent(0, UINT32_MAX, 0));
    assert(!NcmResetRegistersQuiescent(0, 0xff04, UINT32_MAX));
    assert(!NcmResetRegistersQuiescent(0, 0x201, 0));
    assert(!NcmDmaMustRetain(&dma));
    assert(NcmDmaMustRetain(0));
    NcmDmaMarkPublished(&dma);
    assert(NcmDmaMustRetain(&dma));
    assert(NcmDmaConfirmReset(&dma, 0) != 0 && NcmDmaMustRetain(&dma));
    assert(NcmDmaConfirmReset(&dma, -1) != 0 && NcmDmaMustRetain(&dma));
    assert(NcmDmaConfirmReset(&dma, 2) != 0 && NcmDmaMustRetain(&dma));
    assert(!NcmDmaConfirmReset(&dma, 1) && !NcmDmaMustRetain(&dma));
    assert(NcmDmaConfirmReset(0, 1) != 0);
    assert(NcmStartupBeginQmi(&startup) < 0);
    assert(!NcmStartupBeginMhi(&startup));
    assert(NcmStartupBeginMhi(&startup) < 0);
    assert(NcmStartupFinishMhi(&startup, -1) < 0);
    assert(!NcmStartupFinishMhi(&startup, 1));
    assert(!NcmStartupBeginQmi(&startup));
    assert(!NcmStartupFinishQmi(&startup, 0));
    assert(startup.phase == NcmStartFailed);
    assert(NcmStartupMarkStopped(&startup, 0) < 0);
    assert(startup.phase == NcmStartFailed);
    assert(!NcmStartupMarkStopped(&startup, 1));
    assert(NcmStartupBeginMhi(&startup) < 0);
    startup.phase = NcmStartNew;
    assert(!NcmStartupBeginMhi(&startup));
    assert(!NcmStartupFinishMhi(&startup, 1));
    assert(!NcmStartupBeginQmi(&startup));
    assert(!NcmStartupFinishQmi(&startup, 1));
    assert(startup.phase == NcmStartQmiReady);
    result = -42;
    assert(NcmShutdownRun(&owner, 0, Stop, Release) < 0);
    assert(NcmShutdownRun(&owner, -1, Stop, Release) < 0);
    assert(owner == &dma && stops == 0 && releases == 0);
    assert(NcmShutdownRun(&owner, 1, Stop, Release) == -42);
    assert(owner == &dma && stops == 1 && releases == 0);
    result = 0x103; /* STATUS_PENDING is not confirmed completion. */
    assert(NcmShutdownRun(&owner, 1, Stop, Release) < 0);
    assert(owner == &dma && stops == 2 && releases == 0);
    result = 0;
    assert(!NcmShutdownRun(&owner, 1, Stop, Release));
    assert(!owner && stops == 3 && releases == 1);
    assert(NcmShutdownRun(&owner, 1, Stop, Release) < 0 && releases == 1);
    assert(NcmShutdownRun(0, 1, Stop, Release) < 0);
    puts("Reset register release-gate tests passed");
    return 0;
}
