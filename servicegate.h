#pragma once

/* The caller must keep the containing object alive across every call. */
typedef struct NcmServiceGate {
    volatile LONG state; /* 0 idle, 1 service, 2 shutdown, 3 failed shutdown */
} NcmServiceGate;

/* This guard requires external synchronization of the owner's lifetime. */
static __forceinline int NcmWorkerTryStart(volatile LONG *active)
{
    return InterlockedCompareExchange(active, 1, 0) == 0;
}

static __forceinline int NcmWorkerIsActive(volatile LONG *active)
{
    return InterlockedCompareExchange(active, 0, 0) != 0;
}

/* Only valid after thread creation failed or the thread was really joined. */
static __forceinline void NcmWorkerJoined(volatile LONG *active)
{
    InterlockedExchange(active, 0);
}

static __forceinline int NcmServiceGateEnter(NcmServiceGate *gate)
{
    return InterlockedCompareExchange(&gate->state, 1, 0) == 0;
}

static __forceinline void NcmServiceGateLeave(NcmServiceGate *gate)
{
    InterlockedExchange(&gate->state, 0);
}

static __forceinline int NcmServiceGateShutdown(NcmServiceGate *gate)
{
    if (InterlockedCompareExchange(&gate->state, 2, 0) == 0)
        return 1;
    return InterlockedCompareExchange(&gate->state, 2, 3) == 3;
}

static __forceinline void NcmServiceGateShutdownFailed(NcmServiceGate *gate)
{
    InterlockedExchange(&gate->state, 3);
}
