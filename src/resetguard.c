#include "resetguard.h"
int NcmResetRegistersQuiescent(uint32_t execEnv, uint32_t mhiStatus,
                               uint32_t mhiControl)
{
    return execEnv == 0 && mhiStatus != UINT32_MAX &&
           mhiControl != UINT32_MAX && ((mhiStatus >> 8) & 0xffu) != 2;
}

void NcmDmaMarkPublished(NcmDmaOwnership *ownership)
{
    if (ownership)
        ownership->published = 1;
}

int NcmDmaConfirmReset(NcmDmaOwnership *ownership, int resetConfirmed)
{
    if (!ownership || resetConfirmed != 1)
        return -1;
    ownership->published = 0;
    return 0;
}

int NcmDmaMustRetain(const NcmDmaOwnership *ownership)
{
    return !ownership || ownership->published != 0;
}

int NcmStartupBeginMhi(NcmStartupState *state)
{
    if (!state || state->phase != NcmStartNew) return -1;
    state->phase = NcmStartMhiPending;
    return 0;
}

int NcmStartupFinishMhi(NcmStartupState *state, int completed)
{
    if (!state || state->phase != NcmStartMhiPending ||
        (completed != 0 && completed != 1)) return -1;
    state->phase = completed ? NcmStartMhiReady : NcmStartFailed;
    return 0;
}

int NcmStartupBeginQmi(NcmStartupState *state)
{
    if (!state || state->phase != NcmStartMhiReady) return -1;
    state->phase = NcmStartQmiPending;
    return 0;
}

int NcmStartupFinishQmi(NcmStartupState *state, int completed)
{
    if (!state || state->phase != NcmStartQmiPending ||
        (completed != 0 && completed != 1)) return -1;
    state->phase = completed ? NcmStartQmiReady : NcmStartFailed;
    return 0;
}

int NcmStartupMarkStopped(NcmStartupState *state, int resetConfirmed)
{
    if (!state || resetConfirmed != 1) return -1;
    state->phase = NcmStartStopped;
    return 0;
}

int32_t NcmShutdownRun(void **owner, int workerStopped, NcmShutdownStopFn stop,
                       NcmShutdownReleaseFn release)
{
    int32_t status;
    if (!owner || !*owner || workerStopped != 1 || !stop || !release)
        return -1;
    status = stop(*owner);
    if (status < 0)
        return status;
    if (status != 0)
        return -1;
    release(*owner);
    *owner = 0;
    return status;
}
