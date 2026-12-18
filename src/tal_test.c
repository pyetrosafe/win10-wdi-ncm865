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
static BOOLEAN failMapping;
static LONG rundownReferences;
static PNDIS_MINIPORT_WDI_DATA_HANDLERS currentHandlers;
static BOOLEAN withholdReceive;
static BOOLEAN peerActive, peerReady, pendingPeerDelete, confirmPeerInline;
static BOOLEAN submitTx, abortWhileCopy;
static BOOLEAN burstTx, burstCancel, burstDmaError;
static ULONG burstSent;
static NET_BUFFER_LIST txNbl;
static NET_BUFFER txNb;
static WDI_FRAME_METADATA txMetadata;
static const UCHAR txPacket[36] = {0x08, 0x01};
static ULONG txTransferred, txSent, txWorkerCalls, txAborted, txRestarts, creditPauses, creditRestarts;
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

static NDIS_HANDLE TestAllocatePool(NDIS_HANDLE adapter, PNET_BUFFER_LIST_POOL_PARAMETERS pool)
{
    assert(adapter && pool->fAllocateNetBuffer && pool->DataSize == sizeof(receiveBuffer));
    return &receiveNbl;
}

static VOID TestFreePool(NDIS_HANDLE pool)
{
    assert(pool == &receiveNbl && !receiveAllocated);
}

static PVOID TestMapMdl(PMDL mdl, ULONG priority)
{
    assert(mdl == &receiveMdl && priority == NormalPagePriority);
    return failMapping ? NULL : receiveBuffer;
}

static PNET_BUFFER_LIST TestAllocateNbl(NDIS_HANDLE pool, USHORT context, USHORT backfill)
{
    assert(pool == &receiveNbl && !receiveAllocated && !context && !backfill);
    receiveMdl.ByteCount = sizeof(receiveBuffer);
    receiveMdl.StartVa = receiveBuffer;
    receiveAllocated = TRUE;
    NET_BUFFER_LIST_FIRST_NB(&receiveNbl) = &receiveNb;
    NET_BUFFER_FIRST_MDL(&receiveNb) = &receiveMdl;
    NET_BUFFER_CURRENT_MDL(&receiveNb) = NULL;
    NET_BUFFER_CURRENT_MDL_OFFSET(&receiveNb) = 2;
    NET_BUFFER_DATA_OFFSET(&receiveNb) = 2;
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
    for (i = 0; i < sizeof(receiveBuffer); ++i)
        assert(receiveBuffer[i] == 0);
}

static BOOLEAN deferReceiveReturn;

static VOID TestIndicate(NDIS_HANDLE path, WDI_RX_INDICATION_LEVEL level, WDI_PEER_ID peer,
                         WDI_EXTENDED_TID tid, PNDIS_RECEIVE_THROTTLE_PARAMETERS throttle,
                         NDIS_STATUS *status)
{
    PNET_BUFFER_LIST nbl;
    assert(path == expectedPath);
    assert(level == (deferReceiveReturn ? WDI_RX_INDICATION_PASSIVE :
                    WDI_RX_INDICATION_PASSIVE_WITH_LOW_RESOURCES));
    assert(peerActive && peerReady && peer == 1 && tid == WDI_EXT_TID_UNKNOWN && !throttle);
    if (!withholdReceive) {
        currentHandlers->RxGetMpdusHandler(&storage, peer, tid, &nbl);
        assert(nbl == &receiveNbl && receiveBuffer[0] == 0x08 && receiveBuffer[1] == 0x02);
        assert(NET_BUFFER_CURRENT_MDL(&receiveNb) == &receiveMdl &&
               !NET_BUFFER_CURRENT_MDL_OFFSET(&receiveNb) && !NET_BUFFER_DATA_OFFSET(&receiveNb));
        assert(NET_BUFFER_DATA_LENGTH(&receiveNb) == 24);
        if (!deferReceiveReturn)
            currentHandlers->RxReturnFramesHandler(&storage, nbl);
    }
    if (submitTx) {
        NDIS_STATUS admit;
        currentHandlers->TxTargetDescInitHandler(&storage, &txNbl, &admit);
        assert(admit == NDIS_STATUS_SUCCESS && txMetadata.u.txMetaData.TxCost == 1);
        currentHandlers->TxDataSendHandler(&storage, 0, peer, tid, 1, 1, FALSE);
    }
    *status = NDIS_STATUS_SUCCESS;
}

static PVOID TestGetTxData(PNET_BUFFER nb, ULONG bytes, PVOID scratch, UINT alignment, UINT offset)
{
    assert(nb == &txNb && bytes == sizeof(txPacket) && scratch && alignment == 1 && !offset);
    return (PVOID)txPacket;
}

static VOID TestDequeueTx(NDIS_HANDLE path, UINT32 quantum, UINT8 maxFrames, UINT16 credit,
                          PNET_BUFFER_LIST *nbl)
{
    assert(path == expectedPath && quantum == WDI_QUANTUM_INVALID && maxFrames == 1 && credit == 1);
    *nbl = &txNbl;
}

static VOID TestTransferComplete(NDIS_HANDLE path, WDI_TX_FRAME_STATUS status, PNET_BUFFER_LIST nbl)
{
    assert(path == expectedPath && status == WDI_TxFrameStatus_Ok && nbl == &txNbl);
    if (!burstTx)
        assert(creditPauses == creditRestarts + 1);
    else
        ++txMetadata.FrameID;
    ++txTransferred;
    currentHandlers->TxDataSendHandler(&storage, 0, 1, WDI_EXT_TID_UNKNOWN, 1, 1, FALSE);
    if (abortWhileCopy) {
        NDIS_STATUS abortStatus;
        currentHandlers->TxAbortHandler(&storage, 0, 1, &abortStatus);
        assert(abortStatus == NDIS_STATUS_PENDING);
    }
}

static VOID TestSendComplete(NDIS_HANDLE path, WDI_TX_FRAME_STATUS status, UINT16 frames,
                              WDI_FRAME_ID *ids, WDI_TX_COMPLETE_DATA *details)
{
    if (burstTx) {
        assert(path == expectedPath && frames == 1 && ids[0] == 100 + burstSent && !details);
        assert(status == (burstCancel || (burstDmaError && burstSent == 2)
                         ? WDI_TxFrameStatus_SendCancelled : WDI_TxFrameStatus_Ok));
        ++burstSent;
        return;
    }
    assert(path == expectedPath && frames == 1 && ids[0] == 9 && !details && txWorkerCalls == 1);
    assert(status == (abortWhileCopy ? WDI_TxFrameStatus_SendCancelled : WDI_TxFrameStatus_Ok));
    ++txSent;
}

static VOID TestTxAbortConfirm(NDIS_HANDLE path)
{
    assert(path == expectedPath);
    ++txAborted;
}

static VOID TestTxRestart(NDIS_HANDLE path, WDI_PORT_ID port, WDI_PEER_ID peer, UINT32 tids,
                          WDI_TX_PAUSE_REASON reason)
{
    assert(path == expectedPath && port == 0 && peerActive && tids == UINT32_MAX);
    if (reason == WDI_TX_PAUSE_REASON_CREDIT) {
        assert(peer == WDI_PEER_ANY && creditPauses == creditRestarts + 1);
        ++creditRestarts;
    } else {
        assert(peer == 1 && reason == WDI_TX_PAUSE_REASON_PEER_CREATE);
        ++txRestarts;
    }
}

static VOID TestTxPause(NDIS_HANDLE path, WDI_PORT_ID port, WDI_PEER_ID peer, UINT32 tids,
                        WDI_TX_PAUSE_REASON reason)
{
    assert(path == expectedPath && port == 0 && peer == WDI_PEER_ANY && peerActive);
    assert(tids == UINT32_MAX && reason == WDI_TX_PAUSE_REASON_CREDIT);
    assert(creditPauses == creditRestarts);
    ++creditPauses;
}

static NDIS_STATUS TestSend(PVOID context, const UCHAR *frame, ULONG bytes, ULONG exemption)
{
    assert(exemption == (ULONG)txMetadata.u.txMetaData.ExemptionAction);
    assert(context == &storage && txTransferred == 1);
    assert(bytes == sizeof(txPacket) && !memcmp(frame, txPacket, bytes));
    ++txWorkerCalls;
    return NDIS_STATUS_SUCCESS;
}

static NDIS_STATUS TestDeferSend(PVOID context, const UCHAR *frame, ULONG bytes, ULONG exemption)
{
    assert(exemption == (ULONG)txMetadata.u.txMetaData.ExemptionAction);
    assert(context == &storage && txTransferred == 1 && !txSent);
    assert(bytes == sizeof(txPacket) && !memcmp(frame, txPacket, bytes));
    return NDIS_STATUS_PENDING;
}

static NDIS_STATUS TestBurstSend(PVOID context, const UCHAR *frame, ULONG bytes, ULONG exemption)
{
    assert(context == &storage && bytes == sizeof(txPacket) &&
           exemption == WDI_EXEMPT_NO_EXEMPTION && !memcmp(frame, txPacket, bytes));
    return NDIS_STATUS_SUCCESS;
}

static VOID TestBurstDma(PVOID context, NcmDpStationTxFrame *frames, ULONG count)
{
    ULONG i;
    assert(context == &storage && count == (burstDmaError ? (ULONG)NcmTalStationTxSlots : 2u));
    for (i = 0; i < count; ++i) {
        assert(frames[i].bytes == sizeof(txPacket) && !memcmp(frames[i].frame, txPacket, sizeof(txPacket)));
        assert(frames[i].exemption == WDI_EXEMPT_NO_EXEMPTION);
        assert(!i || frames[i - 1].frame != frames[i].frame);
        frames[i].status = i == 2 ? NDIS_STATUS_FAILURE : NDIS_STATUS_SUCCESS;
    }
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
    if (pendingPeerDelete && confirmPeerInline)
        currentHandlers->TalTxRxPeerDeleteConfirmHandler(&storage, port, peer);
}

static PVOID TestAllocate(NDIS_HANDLE adapter, UINT bytes, ULONG tag,
                          EX_POOL_PRIORITY priority)
{
    UNREFERENCED_PARAMETER(adapter);
    UNREFERENCED_PARAMETER(tag);
    UNREFERENCED_PARAMETER(priority);
    assert(bytes == sizeof(storage));
    return &storage;
}

static VOID TestFree(PVOID allocation, UINT bytes, UINT flags)
{
    UNREFERENCED_PARAMETER(flags);
    assert(allocation == &storage && bytes == sizeof(storage));
}

static VOID TestConfirm(NDIS_HANDLE path)
{
    assert(path == expectedPath);
    ++flushCalls;
}

static ULONGLONG TestInterruptTime(PULONGLONG qpc)
{
    static ULONGLONG ticks;
    *qpc = 0;
    ticks += 10;
    return ticks;
}

#undef KeGetCurrentIrql
#define KeGetCurrentIrql() currentIrql
#define KeQueryInterruptTimePrecise TestInterruptTime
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
#define NdisAllocateNetBufferListPool TestAllocatePool
#define NdisFreeNetBufferListPool TestFreePool
#undef MmGetSystemAddressForMdlSafe
#define MmGetSystemAddressForMdlSafe TestMapMdl
#define NdisAllocateNetBufferList TestAllocateNbl
#define NdisFreeNetBufferList TestFreeNbl
#define NdisGetDataBuffer TestGetTxData
#include "tal.c"

static ULONG txWakeups;

static VOID TestSignalStationTx(PVOID owner)
{
    assert(owner == &storage && storage.stationTxCount);
    assert(!storage.stationTxDequeuing);
    ++txWakeups;
}

static NDIS_STATUS TestStationFrame(NcmTal *tal, const UCHAR *frame, ULONG bytes, NcmTalStationSend send)
{
    NDIS_STATUS status = NcmTalStartStation(tal, testPeer);
    if (status != NDIS_STATUS_SUCCESS)
        return status;
    TestPeerReady(&storage, testPeer);
    status = NcmTalStationReceive(tal, frame, bytes);
    if (send && submitTx && !abortWhileCopy) {
        NcmTalServiceStationTx(tal, TestDeferSend, &storage);
        assert(!txSent && storage.stationTxCount == 1 &&
               storage.stationTx[storage.stationTxHead].bytes == sizeof(txPacket));
        assert(creditPauses == creditRestarts + 1);
    }
    NcmTalServiceStationTx(tal, send, &storage);
    assert(NcmTalStopStation(tal) == NDIS_STATUS_SUCCESS);
    return status;
}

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
    storage.owner = &storage;
    storage.stationTxReady = TestSignalStationTx;
    assert(TestStationFrame(tal, frame, sizeof(frame), NULL) == NDIS_STATUS_NOT_SUPPORTED);
    api.AllocateWiFiFrameMetaData = TestAllocateMetadata;
    api.FreeWiFiFrameMetaData = TestFreeMetadata;
    api.RxInorderDataIndication = TestIndicate;
    api.PeerCreateIndication = TestPeerCreate;
    api.PeerDeleteIndication = TestPeerDelete;
    api.TxDequeueIndication = TestDequeueTx;
    api.TxTransferCompleteIndication = TestTransferComplete;
    api.TxSendCompleteIndication = TestSendComplete;
    api.TxAbortConfirm = TestTxAbortConfirm;
    api.TxSendPauseIndication = TestTxPause;
    api.TxSendRestartIndication = TestTxRestart;
    NET_BUFFER_LIST_FIRST_NB(&txNbl) = &txNb;
    NET_BUFFER_DATA_LENGTH(&txNb) = sizeof(txPacket);
    txNbl.MiniportReserved[0] = &txMetadata;
    txMetadata.u.txMetaData.Ethertype = 0x888e;
    txMetadata.u.txMetaData.bTxCompleteRequired = FALSE; /* Every accepted TX requires completion. */
    txMetadata.FrameID = 9;
    submitTx = TRUE;
    txMetadata.u.txMetaData.ExemptionAction = WDI_EXEMPT_ON_KEY_MAPPING_KEY_UNAVAILABLE;
    assert(TestStationFrame(tal, frame, sizeof(frame), TestSend) == NDIS_STATUS_SUCCESS);
    assert(receiveFreed == 1 && !receiveAllocated);
    assert(txSent == 1 && txRestarts == 1 && !storage.stationTxCount &&
           !storage.stationTx[0].frame[0]);
    assert(storage.stationTxSendCompletions == 1);
    assert(txWakeups == 1);
    abortWhileCopy = TRUE;
    assert(TestStationFrame(tal, frame, sizeof(frame), TestSend) == NDIS_STATUS_SUCCESS);
    assert(txTransferred == 2 && txSent == 2 && txAborted == 1 && txWorkerCalls == 1);
    assert(storage.stationTxSendCompletions == 1);
    assert(txWakeups == 1);
    assert(creditPauses == 2 && creditRestarts == 2);
    submitTx = FALSE;
    withholdReceive = TRUE;
    pendingPeerDelete = TRUE;
    confirmPeerInline = TRUE;
    assert(TestStationFrame(tal, frame, sizeof(frame), NULL) == NDIS_STATUS_NOT_ACCEPTED);
    assert(receiveFreed == 3 && rundownReferences == 0);
    failMapping = TRUE;
    assert(TestStationFrame(tal, frame, sizeof(frame), NULL) == NDIS_STATUS_RESOURCES);
    assert(receiveFreed == 4 && !receiveAllocated && !rundownReferences);
    failMapping = FALSE;
    withholdReceive = FALSE;
    assert(NcmTalStartStation(tal, testPeer) == NDIS_STATUS_SUCCESS);
    TestPeerReady(&storage, testPeer);
    txMetadata.u.txMetaData.Ethertype = 0x0800;
    txMetadata.u.txMetaData.ExemptionAction = WDI_EXEMPT_NO_EXEMPTION;
    handlers.TxTargetDescInitHandler(tal, &txNbl, &status);
    assert(status == NDIS_STATUS_NOT_SUPPORTED);
    NcmTalAuthorizeStation(tal);
    handlers.TxTargetDescInitHandler(tal, &txNbl, &status);
    assert(status == NDIS_STATUS_SUCCESS);
    txMetadata.u.txMetaData.ExemptionAction = WDI_EXEMPT_ALWAYS;
    handlers.TxTargetDescInitHandler(tal, &txNbl, &status);
    assert(status == NDIS_STATUS_NOT_SUPPORTED);
    abortWhileCopy = FALSE;
    burstTx = TRUE;
    txMetadata.FrameID = 100;
    txMetadata.u.txMetaData.ExemptionAction = WDI_EXEMPT_NO_EXEMPTION;
    handlers.TxDataSendHandler(tal, 0, 1, WDI_EXT_TID_UNKNOWN,
                               NcmTalStationTxSlots + 1, 0, FALSE);
    assert(storage.stationTxCount == NcmTalStationTxSlots &&
           txMetadata.FrameID == 100 + NcmTalStationTxSlots);
    assert(creditPauses == creditRestarts + 1);
    burstDmaError = TRUE;
    {
        NcmTalTxQueueAge age;
        assert(NcmTalServiceStationTxBatch(tal, TestBurstDma, &storage, &age));
        assert(age.oldestUs == NcmTalStationTxSlots && age.newestUs == 1);
    }
    burstDmaError = FALSE;
    assert(!storage.stationTxCount && burstSent == NcmTalStationTxSlots &&
           creditPauses == creditRestarts);
    handlers.TxDataSendHandler(tal, 0, 1, WDI_EXT_TID_UNKNOWN, 3, 0, FALSE);
    NcmTalServiceStationTx(tal, TestBurstSend, &storage);
    assert(storage.stationTxCount == 2 && burstSent == NcmTalStationTxSlots + 1);
    {
        NcmTalTxQueueAge age;
        assert(NcmTalServiceStationTxBatch(tal, TestBurstDma, &storage, &age));
    }
    assert(!storage.stationTxCount && burstSent == NcmTalStationTxSlots + 3);
    handlers.TxDataSendHandler(tal, 0, 1, WDI_EXT_TID_UNKNOWN, NcmTalStationTxSlots, 0, FALSE);
    handlers.TxAbortHandler(tal, 0, 1, &status);
    assert(status == NDIS_STATUS_PENDING && txAborted == 1);
    burstCancel = TRUE;
    NcmTalServiceStationTx(tal, NULL, NULL);
    assert(!storage.stationTxCount && burstSent == 2 * NcmTalStationTxSlots + 3 &&
           creditPauses == creditRestarts && txAborted == 2);
    burstTx = FALSE;
    assert(NcmTalStationReceive(tal, frame, sizeof(frame)) == NDIS_STATUS_SUCCESS);
    assert(NcmTalStationReceive(tal, frame, sizeof(frame)) == NDIS_STATUS_SUCCESS);
    confirmPeerInline = FALSE;
    assert(peerActive && receiveFreed == 6 && NcmTalStopStation(tal) == NDIS_STATUS_PENDING);
    assert(NcmTalStartStation(tal, testPeer) == NDIS_STATUS_ADAPTER_NOT_READY);
    assert(NcmTalStationReceive(tal, frame, sizeof(frame)) == NDIS_STATUS_ADAPTER_NOT_READY);
    handlers.TalTxRxPeerDeleteConfirmHandler(tal, 0, 2);
    assert(NcmTalStartStation(tal, testPeer) == NDIS_STATUS_ADAPTER_NOT_READY);
    handlers.TalTxRxPeerDeleteConfirmHandler(tal, 0, 1);
    assert(NcmTalStartStation(tal, testPeer) == NDIS_STATUS_SUCCESS);
    pendingPeerDelete = FALSE;
    {
        ULONG accepted = 0;
        TestPeerReady(&storage, testPeer);
        assert(NcmTalQueueStationReceive(tal, frame, sizeof(frame)) == NDIS_STATUS_SUCCESS);
        assert(receiveAllocated && storage.receiveTail == &receiveNbl && storage.receiveCount == 1);
        deferReceiveReturn = TRUE;
        assert(NcmTalIndicateStationReceive(tal, &accepted) == NDIS_STATUS_SUCCESS);
        deferReceiveReturn = FALSE;
        assert(accepted == 1 && receiveAllocated && rundownReferences == 1 &&
               !storage.receiveTail && !storage.receiveCount);
        handlers.RxReturnFramesHandler(tal, &receiveNbl);
        assert(!receiveAllocated && !rundownReferences);
        assert(NcmTalQueueStationReceive(tal, frame, sizeof(frame)) == NDIS_STATUS_SUCCESS);
    }
    assert(NcmTalStopStation(tal) == NDIS_STATUS_SUCCESS);
    assert(!receiveAllocated && !storage.receivePending && !storage.receiveTail &&
           !storage.receiveCount && !rundownReferences);
    handlers.RxStopHandler(tal, 0, &status);
    assert(status == NDIS_STATUS_SUCCESS && flushCalls == 0);
    handlers.RxFlushHandler(tal, 0);
    assert(flushCalls == 1);
    NcmTalMarkRemoved(tal);
    assert(TestStationFrame(tal, frame, sizeof(frame), NULL) == NDIS_STATUS_ADAPTER_REMOVED);
    handlers.RxFlushHandler(tal, WDI_PORT_ID_ADAPTER);
    assert(flushCalls == 2 && storage.rxFlushCalls == 2);
    NcmTalDeinitialize(tal);
    return 0;
}
