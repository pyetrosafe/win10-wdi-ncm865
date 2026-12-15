#include "tal.h"
#include <assert.h>

static NcmTal storage;
static NDIS_HANDLE expectedPath;
static ULONG flushCalls;
static volatile KIRQL currentIrql = PASSIVE_LEVEL;
static NET_BUFFER_LIST receiveNbl;
static NET_BUFFER receiveNb;
static MDL receiveMdl;
static WDI_FRAME_METADATA receiveMetadata;
static UCHAR receiveBuffer[2304];
static BOOLEAN receiveAllocated;
static ULONG receiveFreed;
static BOOLEAN failMdl;
static ULONG bufferFreed;
static LONG rundownReferences;
static PNDIS_MINIPORT_WDI_DATA_HANDLERS currentHandlers;
static BOOLEAN withholdReceive;
static BOOLEAN peerActive, peerReady, pendingPeerDelete, peerDeleteSignaled;
static const UCHAR testPeer[6] = {2, 0, 0, 0, 0, 1};

static VOID TestRundown(PEX_RUNDOWN_REF ref)
{
    assert(ref == &storage.receiveAccess && rundownReferences == 0);
}

static BOOLEAN TestAcquireRundown(PEX_RUNDOWN_REF ref)
{
    assert(ref == &storage.receiveAccess);
    ++rundownReferences;
    return TRUE;
}

static VOID TestReleaseRundown(PEX_RUNDOWN_REF ref)
{
    assert(ref == &storage.receiveAccess && rundownReferences > 0);
    --rundownReferences;
}

static VOID TestInitializeSpin(PKSPIN_LOCK lock)
{
    assert(lock == &storage.receiveLock);
}

static VOID TestAcquireSpin(PKSPIN_LOCK lock, PKIRQL oldIrql)
{
    assert(lock == &storage.receiveLock);
    *oldIrql = currentIrql;
    currentIrql = DISPATCH_LEVEL;
}

static VOID TestReleaseSpin(PKSPIN_LOCK lock, KIRQL oldIrql)
{
    assert(lock == &storage.receiveLock && currentIrql == DISPATCH_LEVEL);
    currentIrql = oldIrql;
}

static VOID TestInitializeEvent(PRKEVENT event, EVENT_TYPE type, BOOLEAN state)
{
    assert(event == &storage.receivePeerDeleted && type == NotificationEvent && !state);
    peerDeleteSignaled = state;
}

static VOID TestClearEvent(PRKEVENT event)
{
    assert(event == &storage.receivePeerDeleted);
    peerDeleteSignaled = FALSE;
}

static VOID TestSetEvent(PRKEVENT event, KPRIORITY priority, BOOLEAN wait)
{
    assert(event == &storage.receivePeerDeleted && !priority && !wait);
    peerDeleteSignaled = TRUE;
}

static NTSTATUS TestWait(PVOID event, KWAIT_REASON reason, KPROCESSOR_MODE mode,
                         BOOLEAN alertable, PLARGE_INTEGER timeout)
{
    assert(event == &storage.receivePeerDeleted && reason == Executive && mode == KernelMode);
    assert(!alertable && timeout && timeout->QuadPart < 0);
    return peerDeleteSignaled ? STATUS_SUCCESS : STATUS_TIMEOUT;
}

static NDIS_HANDLE TestAllocatePool(NDIS_HANDLE adapter, PNET_BUFFER_LIST_POOL_PARAMETERS pool)
{
    assert(adapter && pool->fAllocateNetBuffer && !pool->DataSize);
    return &receiveNbl;
}

static VOID TestFreePool(NDIS_HANDLE pool)
{
    assert(pool == &receiveNbl && !receiveAllocated);
}

static PMDL TestAllocateMdl(NDIS_HANDLE adapter, PVOID data, UINT bytes)
{
    assert(adapter && data == receiveBuffer && bytes <= sizeof(receiveBuffer));
    receiveMdl.ByteCount = bytes;
    receiveMdl.StartVa = data;
    return failMdl ? NULL : &receiveMdl;
}

static VOID TestFreeMdl(PMDL mdl)
{
    assert(mdl == &receiveMdl && !receiveAllocated);
}

static PNET_BUFFER_LIST TestAllocateNbl(NDIS_HANDLE pool, USHORT context, USHORT backfill,
                                        PMDL mdl, ULONG offset, SIZE_T bytes)
{
    assert(pool == &receiveNbl && !receiveAllocated && !context && !backfill);
    assert(mdl == &receiveMdl && !offset && bytes == mdl->ByteCount);
    receiveAllocated = TRUE;
    NET_BUFFER_LIST_FIRST_NB(&receiveNbl) = &receiveNb;
    NET_BUFFER_CURRENT_MDL(&receiveNb) = mdl;
    NET_BUFFER_DATA_LENGTH(&receiveNb) = (ULONG)bytes;
    return &receiveNbl;
}

static VOID TestFreeNbl(PNET_BUFFER_LIST nbl)
{
    assert(nbl == &receiveNbl && receiveAllocated && !nbl->MiniportReserved[0]);
    receiveAllocated = FALSE;
    ++receiveFreed;
}

static PWDI_FRAME_METADATA TestAllocateMetadata(NDIS_HANDLE path)
{
    assert(path == expectedPath && receiveAllocated);
    return &receiveMetadata;
}

static VOID TestFreeMetadata(NDIS_HANDLE path, PWDI_FRAME_METADATA metadata)
{
    ULONG i;
    assert(path == expectedPath && metadata == &receiveMetadata);
    assert(metadata->pNBL == &receiveNbl && metadata->u.rxMetaData.PayloadType == WDI_FRAME_MSDU);
    for (i = 0; i < NET_BUFFER_DATA_LENGTH(&receiveNb); ++i)
        assert(receiveBuffer[i] == 0);
}

static VOID TestIndicate(NDIS_HANDLE path, WDI_RX_INDICATION_LEVEL level, WDI_PEER_ID peer,
                         WDI_EXTENDED_TID tid, PNDIS_RECEIVE_THROTTLE_PARAMETERS throttle,
                         NDIS_STATUS *status)
{
    PNET_BUFFER_LIST nbl;
    assert(path == expectedPath && level == WDI_RX_INDICATION_PASSIVE_WITH_LOW_RESOURCES);
    assert(peerActive && peerReady && peer == 1 && tid == WDI_EXT_TID_UNKNOWN && !throttle);
    if (!withholdReceive) {
        currentHandlers->RxGetMpdusHandler(&storage, peer, tid, &nbl);
        assert(nbl == &receiveNbl && receiveBuffer[0] == 0x08 && receiveBuffer[1] == 0x02);
        currentHandlers->RxReturnFramesHandler(&storage, nbl);
    }
    *status = NDIS_STATUS_SUCCESS;
}

static VOID TestPeerCreate(NDIS_HANDLE path, WDI_PORT_ID port, WDI_PEER_ID peer, WDI_MAC_ADDRESS address)
{
    assert(path == expectedPath && port == 0 && peer == 1 && !peerActive);
    assert(!memcmp(&address, testPeer, sizeof(testPeer)));
    peerActive = TRUE;
    peerReady = FALSE;
}

static VOID TestPeerReady(PVOID context, const UCHAR bssid[6])
{
    assert(context == &storage && bssid == testPeer && peerActive && !peerReady);
    peerReady = TRUE;
}

static VOID TestPeerDelete(NDIS_HANDLE path, WDI_PORT_ID port, WDI_PEER_ID peer, NDIS_STATUS *status)
{
    assert(path == expectedPath && port == 0 && peer == 1 && peerActive);
    peerActive = FALSE;
    *status = pendingPeerDelete ? NDIS_STATUS_PENDING : NDIS_STATUS_SUCCESS;
    if (pendingPeerDelete)
        currentHandlers->TalTxRxPeerDeleteConfirmHandler(&storage, port, peer);
}

static PVOID TestAllocate(NDIS_HANDLE adapter, UINT bytes, ULONG tag,
                          EX_POOL_PRIORITY priority)
{
    UNREFERENCED_PARAMETER(adapter);
    UNREFERENCED_PARAMETER(tag);
    UNREFERENCED_PARAMETER(priority);
    if (tag == 'RmcN') {
        assert(bytes <= sizeof(receiveBuffer));
        return receiveBuffer;
    }
    assert(bytes == sizeof(storage));
    return &storage;
}

static VOID TestFree(PVOID allocation, UINT bytes, UINT flags)
{
    UNREFERENCED_PARAMETER(flags);
    if (allocation == receiveBuffer) {
        assert(!receiveAllocated && bytes <= sizeof(receiveBuffer));
        ++bufferFreed;
        return;
    }
    assert(allocation == &storage && bytes == sizeof(storage));
}

static VOID TestConfirm(NDIS_HANDLE path)
{
    assert(path == expectedPath);
    ++flushCalls;
}

#undef KeGetCurrentIrql
#define KeGetCurrentIrql() currentIrql
#define NdisAllocateMemoryWithTagPriority TestAllocate
#define NdisFreeMemory TestFree
#define ExInitializeRundownProtection TestRundown
#define ExWaitForRundownProtectionRelease TestRundown
#define ExAcquireRundownProtection TestAcquireRundown
#define ExReleaseRundownProtection TestReleaseRundown
#undef KeInitializeSpinLock
#undef KeAcquireSpinLock
#undef KeReleaseSpinLock
#define KeInitializeSpinLock TestInitializeSpin
#define KeAcquireSpinLock TestAcquireSpin
#define KeReleaseSpinLock TestReleaseSpin
#define KeInitializeEvent TestInitializeEvent
#define KeClearEvent TestClearEvent
#define KeSetEvent TestSetEvent
#define KeWaitForSingleObject TestWait
#define NdisAllocateNetBufferListPool TestAllocatePool
#define NdisFreeNetBufferListPool TestFreePool
#define NdisAllocateMdl TestAllocateMdl
#define NdisFreeMdl TestFreeMdl
#define NdisAllocateNetBufferAndNetBufferList TestAllocateNbl
#define NdisFreeNetBufferList TestFreeNbl
#include "tal.c"

int main(void)
{
    NDIS_WDI_DATA_API api = {0};
    NDIS_MINIPORT_WDI_DATA_HANDLERS handlers = {0};
    TAL_TXRX_HANDLE tal = NULL;
    UINT32 extraSpace;
    volatile LONG starts = 0;
    NDIS_STATUS status;
    NDIS_HANDLE adapter = &handlers;
    const UCHAR frame[24] = {0x08, 0x02};
    expectedPath = &api;
    currentHandlers = &handlers;
    api.Header.Type = NDIS_OBJECT_TYPE_WDI_DATA_API;
    api.Header.Revision = NDIS_OBJECT_TYPE_WDI_DATA_API_REVISION_1;
    api.Header.Size = NDIS_SIZEOF_WDI_DATA_API_REVISION_1;
    assert(NcmTalInitialize(adapter, expectedPath, &api, &tal, &handlers,
                            &extraSpace, &starts) == NDIS_STATUS_INVALID_PARAMETER);
    api.RxFlushConfirm = TestConfirm;
    assert(NcmTalInitialize(adapter, expectedPath, &api, &tal, &handlers,
                            &extraSpace, &starts) == NDIS_STATUS_SUCCESS);
    assert(NcmTalIndicateReceive(tal, testPeer, frame, sizeof(frame), TestPeerReady, &storage) == NDIS_STATUS_NOT_SUPPORTED);
    api.AllocateWiFiFrameMetaData = TestAllocateMetadata;
    api.FreeWiFiFrameMetaData = TestFreeMetadata;
    api.RxInorderDataIndication = TestIndicate;
    api.PeerCreateIndication = TestPeerCreate;
    api.PeerDeleteIndication = TestPeerDelete;
    assert(NcmTalIndicateReceive(tal, testPeer, frame, sizeof(frame), TestPeerReady, &storage) == NDIS_STATUS_SUCCESS);
    assert(receiveFreed == 1 && !receiveAllocated);
    withholdReceive = TRUE;
    pendingPeerDelete = TRUE;
    assert(NcmTalIndicateReceive(tal, testPeer, frame, sizeof(frame), TestPeerReady, &storage) == NDIS_STATUS_NOT_ACCEPTED);
    assert(receiveFreed == 2 && rundownReferences == 0);
    failMdl = TRUE;
    assert(NcmTalIndicateReceive(tal, testPeer, frame, sizeof(frame), TestPeerReady, &storage) == NDIS_STATUS_RESOURCES);
    assert(receiveFreed == 2 && bufferFreed == 3 && !receiveAllocated);
    handlers.RxStopHandler(tal, 0, &status);
    assert(status == NDIS_STATUS_SUCCESS && flushCalls == 0);
    handlers.RxFlushHandler(tal, 0);
    assert(flushCalls == 1);
    NcmTalMarkRemoved(tal);
    assert(NcmTalIndicateReceive(tal, testPeer, frame, sizeof(frame), TestPeerReady, &storage) == NDIS_STATUS_ADAPTER_REMOVED);
    handlers.RxFlushHandler(tal, WDI_PORT_ID_ADAPTER);
    assert(flushCalls == 2 && storage.rxFlushCalls == 2);
    NcmTalDeinitialize(tal);
    return 0;
}
