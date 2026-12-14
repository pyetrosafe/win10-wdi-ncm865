#ifndef NCM_RESET_GUARD_H
#define NCM_RESET_GUARD_H
#include <stdint.h>
/* A successful reset operation alone is insufficient: reject inaccessible
 * registers, nonzero execution environment and MHI M0. This predicate does
 * not itself perform a reset, wait for it, or release any allocation. */
int NcmResetRegistersQuiescent(uint32_t execEnv, uint32_t mhiStatus,
                               uint32_t mhiControl);

/* Conservatively mark the complete resource set as device-owned before
 * any operation may publish it. Serial access by the owning worker only. */
typedef struct {
    uint32_t published;
} NcmDmaOwnership;
void NcmDmaMarkPublished(NcmDmaOwnership *ownership);
/* Accept exactly 1 only after reset operation, wait, and register checks
 * have all succeeded. Failed or unknown reset leaves ownership unchanged. */
int NcmDmaConfirmReset(NcmDmaOwnership *ownership, int resetConfirmed);
int NcmDmaMustRetain(const NcmDmaOwnership *ownership);

/* Startup phases describe control-plane progress only; QMI-ready is not
 * WDI-ready and does not imply association or a running datapath. Caller
 * serializes access. A stopped owner is terminal and must not be restarted. */
typedef enum {
    NcmStartNew = 0, NcmStartMhiPending, NcmStartMhiReady,
    NcmStartQmiPending, NcmStartQmiReady, NcmStartFailed, NcmStartStopped
} NcmStartupPhase;
typedef struct { NcmStartupPhase phase; } NcmStartupState;
int NcmStartupBeginMhi(NcmStartupState *state);
int NcmStartupFinishMhi(NcmStartupState *state, int completed);
int NcmStartupBeginQmi(NcmStartupState *state);
int NcmStartupFinishQmi(NcmStartupState *state, int completed);
int NcmStartupMarkStopped(NcmStartupState *state, int resetConfirmed);

/* The caller serializes access and passes exactly 1 only after joining the
 * service worker. This flag is not a synchronization primitive. Only zero
 * stop status confirms completion; other statuses retain the owner. */
typedef int32_t (*NcmShutdownStopFn)(void *owner);
typedef void (*NcmShutdownReleaseFn)(void *owner);
int32_t NcmShutdownRun(void **owner, int workerStopped, NcmShutdownStopFn stop,
                       NcmShutdownReleaseFn release);
#endif
