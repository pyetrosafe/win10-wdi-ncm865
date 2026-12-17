#include <windows.h>
#include <assert.h>
#include <stdio.h>
#include "servicegate.h"

typedef struct {
    NcmServiceGate gate;
    volatile LONG workerActive;
    HANDLE entered;
    HANDLE release;
} Fixture;

static DWORD WINAPI ServiceThread(void *arg)
{
    Fixture *fixture = arg;
    assert(NcmServiceGateEnter(&fixture->gate));
    assert(NcmWorkerTryStart(&fixture->workerActive));
    SetEvent(fixture->entered);
    assert(WaitForSingleObject(fixture->release, 5000) == WAIT_OBJECT_0);
    NcmServiceGateLeave(&fixture->gate);
    return 0;
}

int main(void)
{
    Fixture fixture = {0};
    HANDLE thread;
    fixture.entered = CreateEvent(NULL, TRUE, FALSE, NULL);
    fixture.release = CreateEvent(NULL, TRUE, FALSE, NULL);
    assert(fixture.entered && fixture.release);
    thread = CreateThread(NULL, 0, ServiceThread, &fixture, 0, NULL);
    assert(thread);
    assert(WaitForSingleObject(fixture.entered, 5000) == WAIT_OBJECT_0);
    assert(!NcmServiceGateEnter(&fixture.gate));
    assert(!NcmServiceGateShutdown(&fixture.gate));
    assert(NcmWorkerIsActive(&fixture.workerActive));
    assert(!NcmWorkerTryStart(&fixture.workerActive));
    SetEvent(fixture.release);
    assert(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
    /* A terminated thread is still active for the owner until joined. */
    assert(NcmWorkerIsActive(&fixture.workerActive));
    NcmWorkerJoined(&fixture.workerActive);
    assert(!NcmWorkerIsActive(&fixture.workerActive));
    assert(NcmWorkerTryStart(&fixture.workerActive));
    NcmWorkerJoined(&fixture.workerActive);
    assert(NcmServiceGateShutdown(&fixture.gate));
    assert(!NcmServiceGateEnter(&fixture.gate));
    assert(!NcmServiceGateShutdown(&fixture.gate));
    NcmServiceGateShutdownFailed(&fixture.gate);
    assert(!NcmServiceGateEnter(&fixture.gate));
    assert(NcmServiceGateShutdown(&fixture.gate));
    CloseHandle(thread);
    CloseHandle(fixture.release);
    CloseHandle(fixture.entered);
    puts("Service gate concurrency tests passed");
    return 0;
}
