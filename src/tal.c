#include "tal.h"

enum { NcmTalReceiveBytes = 2304, NcmTalStationPort = 0, NcmTalStationPeer = 1,
       NcmTalReceiveLimit = 64 };
enum { NcmTalPeerIdle, NcmTalPeerActive, NcmTalPeerDeleting };

static VOID NcmFreeReceive(NcmTal *tal, PNET_BUFFER_LIST nbl)
{
    PUCHAR data = nbl->MiniportReserved[1];
    PWDI_FRAME_METADATA metadata = nbl->MiniportReserved[0];
    RtlSecureZeroMemory(data, NcmTalReceiveBytes);
    nbl->MiniportReserved[0] = NULL;
    nbl->MiniportReserved[1] = NULL;
    tal->api->FreeWiFiFrameMetaData(tal->dataPathHandle, metadata);
    NdisFreeNetBufferList(nbl);
    ExReleaseRundownProtection(&tal->receiveAccess);
}

static VOID NcmFreeReceiveChain(NcmTal *tal, PNET_BUFFER_LIST nbl)
{
    while (nbl) {
        PNET_BUFFER_LIST next = NET_BUFFER_LIST_NEXT_NBL(nbl);
        NET_BUFFER_LIST_NEXT_NBL(nbl) = NULL;
        NcmFreeReceive(tal, nbl);
        nbl = next;
    }
}

static PNET_BUFFER_LIST NcmDetachReceiveLocked(NcmTal *tal)
{
    PNET_BUFFER_LIST nbl = tal->receivePending;
    tal->receivePending = NULL;
    tal->receiveTail = NULL;
    tal->receiveCount = 0;
    return nbl;
}

static PNET_BUFFER_LIST NcmTakeReceive(NcmTal *tal, BOOLEAN flushing)
{
    PNET_BUFFER_LIST nbl = NULL;
    KIRQL irql;
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    if (flushing || !tal->receiveStopped)
        nbl = NcmDetachReceiveLocked(tal);
    KeReleaseSpinLock(&tal->receiveLock, irql);
    return nbl;
}

static VOID NcmConfirmStationTxAbort(NcmTal *tal)
{
    KIRQL irql;
    BOOLEAN confirm;
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    confirm = tal->stationTxAbortPending && !tal->stationTxDequeuing && !tal->stationTxCount;
    if (confirm)
        tal->stationTxAbortPending = FALSE;
    KeReleaseSpinLock(&tal->receiveLock, irql);
    if (confirm)
        tal->api->TxAbortConfirm(tal->dataPathHandle);
}

static ULONG NcmStationTxLimit(const NcmTal *tal)
{
    return tal->stationTxAuthorized ? NcmTalStationTxSlots : 1;
}

static VOID NcmReturnStationTxCredit(NcmTal *tal)
{
    KIRQL irql;
    BOOLEAN restart;
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    restart = tal->stationTxCreditPaused && !tal->stationTxDequeuing &&
              tal->stationTxCount < NcmStationTxLimit(tal);
    if (restart)
        tal->stationTxCreditPaused = FALSE;
    KeReleaseSpinLock(&tal->receiveLock, irql);
    if (restart)
        tal->api->TxSendRestartIndication(tal->dataPathHandle, NcmTalStationPort,
            WDI_PEER_ANY, UINT32_MAX, WDI_TX_PAUSE_REASON_CREDIT);
}

NDIS_STATUS NcmTalQueueStationReceive(NcmTal *tal, const UCHAR *frame, ULONG bytes)
{
    PNET_BUFFER_LIST nbl;
    PNET_BUFFER nb;
    PMDL mdl;
    PWDI_FRAME_METADATA metadata;
    PUCHAR data;
    NDIS_STATUS status = NDIS_STATUS_RESOURCES;
    KIRQL irql;

    if (!frame || bytes < 24 || bytes > NcmTalReceiveBytes)
        return NDIS_STATUS_INVALID_PARAMETER;
    if (InterlockedCompareExchange(&tal->receivePeerState, NcmTalPeerActive,
                                    NcmTalPeerActive) != NcmTalPeerActive)
        return NDIS_STATUS_ADAPTER_NOT_READY;
    if (!ExAcquireRundownProtection(&tal->receiveAccess))
        return NDIS_STATUS_ADAPTER_NOT_READY;
    nbl = NdisAllocateNetBufferList(tal->receivePool, 0, 0);
    if (!nbl)
        goto releaseAccess;
    nb = NET_BUFFER_LIST_FIRST_NB(nbl);
    mdl = nb ? NET_BUFFER_FIRST_MDL(nb) : NULL;
    if (!mdl || MmGetMdlByteCount(mdl) < NcmTalReceiveBytes) {
        status = NDIS_STATUS_INVALID_DATA;
        goto freeNbl;
    }
    data = MmGetSystemAddressForMdlSafe(mdl, NormalPagePriority);
    if (!data)
        goto freeNbl;
    metadata = tal->api->AllocateWiFiFrameMetaData(tal->dataPathHandle);
    if (!metadata) {
        status = NDIS_STATUS_FAILURE;
        goto freeNbl;
    }
    RtlCopyMemory(data, frame, bytes);
    // Start each indication at the beginning of the pool's backing MDL.
    NET_BUFFER_CURRENT_MDL(nb) = mdl;
    NET_BUFFER_CURRENT_MDL_OFFSET(nb) = 0;
    NET_BUFFER_DATA_OFFSET(nb) = 0;
    NET_BUFFER_DATA_LENGTH(nb) = bytes;
    nbl->SourceHandle = tal->adapter;
    nbl->MiniportReserved[0] = metadata;
    nbl->MiniportReserved[1] = data;
    metadata->pNBL = nbl;
    metadata->u.rxMetaData.PayloadType = WDI_FRAME_MSDU;
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    if (tal->receiveStopped || tal->receivePaused ||
        tal->receiveCount >= NcmTalReceiveLimit ||
        InterlockedCompareExchange(&tal->removed, 0, 0) ||
        InterlockedCompareExchange(&tal->receivePeerState, 0, 0) != NcmTalPeerActive) {
        KeReleaseSpinLock(&tal->receiveLock, irql);
        NcmFreeReceive(tal, nbl);
        return NDIS_STATUS_ADAPTER_NOT_READY;
    }
    NET_BUFFER_LIST_NEXT_NBL(nbl) = NULL;
    if (tal->receiveTail)
        NET_BUFFER_LIST_NEXT_NBL(tal->receiveTail) = nbl;
    else
        tal->receivePending = nbl;
    tal->receiveTail = nbl;
    ++tal->receiveCount;
    KeReleaseSpinLock(&tal->receiveLock, irql);
    return NDIS_STATUS_SUCCESS;
freeNbl:
    NdisFreeNetBufferList(nbl);
releaseAccess:
    ExReleaseRundownProtection(&tal->receiveAccess);
    return status;
}

static NDIS_STATUS NcmIndicateStationReceive(NcmTal *tal, WDI_RX_INDICATION_LEVEL level,
                                            ULONG *accepted)
{
    PNET_BUFFER_LIST pending;
    NDIS_STATUS status = NDIS_STATUS_NOT_ACCEPTED;
    ULONG resumes, count;
    KIRQL irql;
    if (accepted)
        *accepted = 0;
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    if (!tal->receivePending) {
        KeReleaseSpinLock(&tal->receiveLock, irql);
        return status;
    }
    if (tal->receiveStopped || tal->receivePaused ||
        InterlockedCompareExchange(&tal->removed, 0, 0) ||
        InterlockedCompareExchange(&tal->receivePeerState, 0, 0) != NcmTalPeerActive) {
        pending = NcmDetachReceiveLocked(tal);
        KeReleaseSpinLock(&tal->receiveLock, irql);
        NcmFreeReceiveChain(tal, pending);
        return NDIS_STATUS_ADAPTER_NOT_READY;
    }
    resumes = tal->receiveResumes;
    count = tal->receiveCount;
    KeReleaseSpinLock(&tal->receiveLock, irql);

    tal->api->RxInorderDataIndication(tal->dataPathHandle,
        level, NcmTalStationPeer, WDI_EXT_TID_UNKNOWN, NULL, &status);
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    if (status == NDIS_STATUS_PAUSED && resumes == tal->receiveResumes)
        tal->receivePaused = TRUE;
    pending = NcmDetachReceiveLocked(tal);
    KeReleaseSpinLock(&tal->receiveLock, irql);
    if (pending && status == NDIS_STATUS_SUCCESS)
        status = NDIS_STATUS_NOT_ACCEPTED;
    if (accepted && status == NDIS_STATUS_SUCCESS)
        *accepted = count;
    NcmFreeReceiveChain(tal, pending);
    return status;
}

NDIS_STATUS NcmTalIndicateStationReceive(NcmTal *tal, ULONG *accepted)
{
    return NcmIndicateStationReceive(tal, WDI_RX_INDICATION_PASSIVE, accepted);
}

NDIS_STATUS NcmTalStationReceive(NcmTal *tal, const UCHAR *frame, ULONG bytes)
{
    NDIS_STATUS status = NcmTalQueueStationReceive(tal, frame, bytes);
    if (status != NDIS_STATUS_SUCCESS)
        return status;
    return NcmIndicateStationReceive(tal, WDI_RX_INDICATION_PASSIVE_WITH_LOW_RESOURCES, NULL);
}

NDIS_STATUS NcmTalStartStation(NcmTal *tal, const UCHAR bssid[6])
{
    WDI_MAC_ADDRESS peer;
    KIRQL irql;

    C_ASSERT(sizeof(peer) == 6);
    if (!tal || !bssid || (bssid[0] & 1))
        return NDIS_STATUS_INVALID_PARAMETER;
    if (InterlockedCompareExchange(&tal->removed, 0, 0))
        return NDIS_STATUS_ADAPTER_REMOVED;
    if (!tal->api->AllocateWiFiFrameMetaData || !tal->api->FreeWiFiFrameMetaData ||
        !tal->api->RxInorderDataIndication || !tal->api->PeerCreateIndication ||
        !tal->api->PeerDeleteIndication)
        return NDIS_STATUS_NOT_SUPPORTED;
    if (InterlockedCompareExchange(&tal->receivePeerState, NcmTalPeerActive,
                                    NcmTalPeerIdle) != NcmTalPeerIdle)
        return NDIS_STATUS_ADAPTER_NOT_READY;
    RtlCopyMemory(&peer, bssid, sizeof(peer));
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    tal->stationTxAuthorized = FALSE;
    tal->stationTxWindow = tal->api->TxDequeueIndication && tal->api->TxTransferCompleteIndication &&
              tal->api->TxSendCompleteIndication && tal->api->TxAbortConfirm &&
              tal->api->TxSendPauseIndication && tal->api->TxSendRestartIndication &&
              !tal->stationTxDequeuing && !tal->stationTxAbortPending;
    KeReleaseSpinLock(&tal->receiveLock, irql);
    InterlockedExchange(&tal->stationTxDescRequests, 0);
    InterlockedExchange(&tal->stationTxDescAccepted, 0);
    InterlockedExchange(&tal->stationTxSendCompletions, 0);
    InterlockedExchange(&tal->stationTxLastEtherType, 0);
    InterlockedExchange(&tal->txDataSendCalls, 0);
    InterlockedExchange(&tal->txTalSendCalls, 0);
    tal->api->PeerCreateIndication(tal->dataPathHandle, NcmTalStationPort, NcmTalStationPeer, peer);
    if (tal->stationTxWindow)
        tal->api->TxSendRestartIndication(tal->dataPathHandle, NcmTalStationPort,
            NcmTalStationPeer, UINT32_MAX, WDI_TX_PAUSE_REASON_PEER_CREATE);
    return NDIS_STATUS_SUCCESS;
}

VOID NcmTalAuthorizeStation(NcmTal *tal)
{
    KIRQL irql;
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    if (tal->stationTxWindow)
        tal->stationTxAuthorized = TRUE;
    KeReleaseSpinLock(&tal->receiveLock, irql);
}

static VOID NcmCompleteStationTxHead(NcmTal *tal, NcmTalTxSlot *slot, NDIS_STATUS status)
{
    KIRQL irql;
    WDI_FRAME_ID id = slot->id;
    InterlockedIncrement(&tal->stationTxSendCompletions);
    tal->api->TxSendCompleteIndication(tal->dataPathHandle,
        status == NDIS_STATUS_SUCCESS ? WDI_TxFrameStatus_Ok : WDI_TxFrameStatus_SendCancelled,
        1, &id, NULL);
    RtlSecureZeroMemory(slot->frame, slot->bytes);
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    slot->bytes = 0;
    tal->stationTxHead = (tal->stationTxHead + 1) % NcmTalStationTxSlots;
    --tal->stationTxCount;
    KeReleaseSpinLock(&tal->receiveLock, irql);
}

VOID NcmTalServiceStationTx(NcmTal *tal, NcmTalStationSend send, PVOID sendContext)
{
    KIRQL irql;
    ULONG served;

    for (served = 0; served < NcmTalStationTxSlots; ++served) {
        NcmTalTxSlot *slot;
        BOOLEAN canSend;
        NDIS_STATUS status;
        KeAcquireSpinLock(&tal->receiveLock, &irql);
        if (!send) {
            tal->stationTxWindow = FALSE;
            tal->stationTxAuthorized = FALSE;
        }
        if (!tal->stationTxCount) {
            KeReleaseSpinLock(&tal->receiveLock, irql);
            break;
        }
        canSend = send && tal->stationTxWindow &&
                  !InterlockedCompareExchange(&tal->removed, 0, 0);
        // Arrivals during a single send can now form a batch. Let the worker
        // revisit the batch path instead of waiting for each frame in turn.
        if (served && canSend && tal->stationTxAuthorized && tal->stationTxCount >= 2) {
            KeReleaseSpinLock(&tal->receiveLock, irql);
            break;
        }
        slot = &tal->stationTx[tal->stationTxHead];
        KeReleaseSpinLock(&tal->receiveLock, irql);

        status = canSend ? send(sendContext, slot->frame, slot->bytes, slot->exemption)
                         : NDIS_STATUS_REQUEST_ABORTED;
        if (status == NDIS_STATUS_PENDING)
            break;
        NcmCompleteStationTxHead(tal, slot, status);

        // On failure the worker may have a DMA buffer it cannot yet reclaim.
        if (canSend && status != NDIS_STATUS_SUCCESS)
            break;
    }
    NcmConfirmStationTxAbort(tal);
    NcmReturnStationTxCredit(tal);
}

BOOLEAN NcmTalServiceStationTxBatch(NcmTal *tal, NcmTalStationBatchSend send, PVOID sendContext,
                                    NcmTalTxQueueAge *age)
{
    NcmDpStationTxFrame frames[NcmTalStationTxSlots];
    ULONG count, head, i;
    ULONGLONG now, qpc;
    KIRQL irql;

    KeAcquireSpinLock(&tal->receiveLock, &irql);
    if (!send || !tal->stationTxWindow || !tal->stationTxAuthorized ||
        tal->stationTxCount < 2 || InterlockedCompareExchange(&tal->removed, 0, 0)) {
        KeReleaseSpinLock(&tal->receiveLock, irql);
        return FALSE;
    }
    count = tal->stationTxCount;
    head = tal->stationTxHead;
    now = KeQueryInterruptTimePrecise(&qpc);
    age->oldestUs = (ULONG)min((now - tal->stationTx[head].queuedAt) / 10, MAXULONG);
    age->newestUs = (ULONG)min(
        (now - tal->stationTx[(head + count - 1) % NcmTalStationTxSlots].queuedAt) / 10,
        MAXULONG);
    for (i = 0; i < count; ++i) {
        const NcmTalTxSlot *slot = &tal->stationTx[(head + i) % NcmTalStationTxSlots];
        frames[i].frame = slot->frame;
        frames[i].bytes = slot->bytes;
        frames[i].exemption = slot->exemption;
        frames[i].status = NDIS_STATUS_REQUEST_ABORTED;
    }
    KeReleaseSpinLock(&tal->receiveLock, irql);

    send(sendContext, frames, count);
    for (i = 0; i < count; ++i)
        NcmCompleteStationTxHead(tal, &tal->stationTx[(head + i) % NcmTalStationTxSlots],
                                 (NDIS_STATUS)frames[i].status);
    NcmConfirmStationTxAbort(tal);
    NcmReturnStationTxCredit(tal);
    return TRUE;
}

NDIS_STATUS NcmTalStopStation(NcmTal *tal)
{
    NDIS_STATUS deleted = NDIS_STATUS_FAILURE;

    if (InterlockedCompareExchange(&tal->receivePeerState, NcmTalPeerDeleting,
                                    NcmTalPeerActive) != NcmTalPeerActive)
        return NDIS_STATUS_ADAPTER_NOT_READY;
    NcmTalServiceStationTx(tal, NULL, NULL);
    NcmFreeReceiveChain(tal, NcmTakeReceive(tal, TRUE));
    tal->api->PeerDeleteIndication(tal->dataPathHandle, NcmTalStationPort, NcmTalStationPeer, &deleted);
    if (deleted == NDIS_STATUS_SUCCESS)
        InterlockedCompareExchange(&tal->receivePeerState, NcmTalPeerIdle, NcmTalPeerDeleting);
    // The firmware worker may finish the disconnect while WDI drains its peer.
    // The peer ID remains reserved until Windows confirms the deletion.
    return InterlockedCompareExchange(&tal->receivePeerState, NcmTalPeerIdle, NcmTalPeerIdle)
        == NcmTalPeerIdle ? NDIS_STATUS_SUCCESS : NDIS_STATUS_PENDING;
}

/* TX handlers remain fail-closed until the worker carries host traffic. */

static VOID NcmTxAbort(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port, WDI_PEER_ID peer,
                       NDIS_STATUS *status)
{
    NcmTal *tal = (NcmTal *)ctx;
    KIRQL irql;
    *status = NDIS_STATUS_SUCCESS;
    if (tal) {
        InterlockedIncrement(&tal->txAbortCalls);
        if ((port == NcmTalStationPort || port == WDI_PORT_ANY) &&
            (peer == NcmTalStationPeer || peer == WDI_PEER_ANY)) {
            KeAcquireSpinLock(&tal->receiveLock, &irql);
            tal->stationTxWindow = FALSE;
            tal->stationTxAuthorized = FALSE;
            if (tal->stationTxDequeuing || tal->stationTxCount) {
                tal->stationTxAbortPending = TRUE;
                *status = NDIS_STATUS_PENDING;
            }
            KeReleaseSpinLock(&tal->receiveLock, irql);
        }
    }
}

static BOOLEAN NcmStationTxAllowed(const NcmTal *tal, const WDI_TX_METADATA *metadata)
{
    if (metadata->PortID != NcmTalStationPort)
        return FALSE;
    if (metadata->Ethertype == 0x888e || metadata->Ethertype == 0x8e88)
        return TRUE;
    return tal->stationTxAuthorized && metadata->ExemptionAction == WDI_EXEMPT_NO_EXEMPTION;
}

static VOID NcmTxTargetDescInit(TAL_TXRX_HANDLE ctx, PNET_BUFFER_LIST nbl,
                                NDIS_STATUS *status)
{
    NcmTal *tal = (NcmTal *)ctx;
    PWDI_FRAME_METADATA metadata = nbl ? nbl->MiniportReserved[0] : NULL;
    KIRQL irql;
    *status = NDIS_STATUS_NOT_SUPPORTED;
    if (tal) {
        InterlockedIncrement(&tal->stationTxDescRequests);
        if (metadata)
            InterlockedExchange(&tal->stationTxLastEtherType, metadata->u.txMetaData.Ethertype);
    }
    if (!tal || !metadata)
        return;
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    if (tal->stationTxWindow && NcmStationTxAllowed(tal, &metadata->u.txMetaData)) {
        metadata->u.txMetaData.TxCost = 1;
        *status = NDIS_STATUS_SUCCESS;
        InterlockedIncrement(&tal->stationTxDescAccepted);
    }
    KeReleaseSpinLock(&tal->receiveLock, irql);
}

static VOID NcmTxTargetDescDeInit(TAL_TXRX_HANDLE ctx, PNET_BUFFER_LIST nbl)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(nbl);
}

static BOOLEAN NcmTakeStationTxOne(NcmTal *tal)
{
    PNET_BUFFER_LIST nbl = NULL;
    PNET_BUFFER nb;
    PWDI_FRAME_METADATA metadata;
    PVOID data;
    NcmTalTxSlot *slot;
    ULONG bytes = 0;
    KIRQL irql;
    BOOLEAN copied = FALSE, pause = FALSE, cancelNotify = FALSE;
    WDI_FRAME_ID cancelledId = 0;

    KeAcquireSpinLock(&tal->receiveLock, &irql);
    if (!tal->stationTxWindow || tal->stationTxDequeuing ||
        tal->stationTxCount >= NcmStationTxLimit(tal) || tal->stationTxCreditPaused) {
        KeReleaseSpinLock(&tal->receiveLock, irql);
        return FALSE;
    }
    tal->stationTxDequeuing = TRUE;
    slot = &tal->stationTx[(tal->stationTxHead + tal->stationTxCount) % NcmTalStationTxSlots];
    KeReleaseSpinLock(&tal->receiveLock, irql);

    tal->api->TxDequeueIndication(tal->dataPathHandle, WDI_QUANTUM_INVALID, 1, 1, &nbl);
    if (nbl && !NET_BUFFER_LIST_NEXT_NBL(nbl)) {
        nb = NET_BUFFER_LIST_FIRST_NB(nbl);
        metadata = nbl->MiniportReserved[0];
        bytes = nb ? NET_BUFFER_DATA_LENGTH(nb) : 0;
        KeAcquireSpinLock(&tal->receiveLock, &irql);
        if (tal->stationTxWindow && bytes >= 24 && bytes <= sizeof(slot->frame) &&
            !NET_BUFFER_NEXT_NB(nb) && metadata && NcmStationTxAllowed(tal, &metadata->u.txMetaData)) {
            data = NdisGetDataBuffer(nb, bytes, slot->frame, 1, 0);
            if (data) {
                if (data != slot->frame)
                    RtlCopyMemory(slot->frame, data, bytes);
                slot->id = metadata->FrameID;
                slot->exemption = (ULONG)metadata->u.txMetaData.ExemptionAction;
                pause = tal->stationTxCount + 1 >= NcmStationTxLimit(tal);
                if (pause)
                    tal->stationTxCreditPaused = TRUE;
                copied = TRUE;
            }
        }
        KeReleaseSpinLock(&tal->receiveLock, irql);
    }
    if (pause)
        tal->api->TxSendPauseIndication(tal->dataPathHandle, NcmTalStationPort,
            WDI_PEER_ANY, UINT32_MAX, WDI_TX_PAUSE_REASON_CREDIT);
    if (nbl)
        tal->api->TxTransferCompleteIndication(tal->dataPathHandle,
            copied ? WDI_TxFrameStatus_Ok : WDI_TxFrameStatus_TransferFailed, nbl);
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    if (copied) {
        if (tal->stationTxWindow) {
            ULONGLONG qpc;
            slot->bytes = bytes;
            slot->queuedAt = KeQueryInterruptTimePrecise(&qpc);
            ++tal->stationTxCount;
        } else {
            cancelNotify = TRUE;
            cancelledId = slot->id;
            RtlSecureZeroMemory(slot->frame, bytes);
        }
    }
    tal->stationTxDequeuing = FALSE;
    KeReleaseSpinLock(&tal->receiveLock, irql);
    if (copied && !cancelNotify && tal->stationTxReady)
        tal->stationTxReady(tal->owner);
    if (cancelNotify) {
        InterlockedIncrement(&tal->stationTxSendCompletions);
        tal->api->TxSendCompleteIndication(tal->dataPathHandle,
            WDI_TxFrameStatus_SendCancelled, 1, &cancelledId, NULL);
    }
    NcmConfirmStationTxAbort(tal);
    NcmReturnStationTxCredit(tal);
    return copied && !cancelNotify;
}

static VOID NcmTakeStationTx(NcmTal *tal, WDI_PORT_ID port, WDI_PEER_ID peer, UINT16 queued)
{
    ULONG i;
    if (port != NcmTalStationPort || (peer != NcmTalStationPeer && peer != WDI_PEER_ANY))
        return;
    for (i = 0; i < queued && i < NcmTalStationTxSlots; ++i)
        if (!NcmTakeStationTxOne(tal))
            break;
}

static VOID NcmTxDataSend(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port,
                          WDI_PEER_ID peer, WDI_EXTENDED_TID tid,
                          UINT16 numQueueFrames, UINT32 numActiveFrames,
                          BOOLEAN robustnessFlag)
{
    NcmTal *tal = (NcmTal *)ctx;
    UNREFERENCED_PARAMETER(tid);
    UNREFERENCED_PARAMETER(numActiveFrames);
    UNREFERENCED_PARAMETER(robustnessFlag);
    if (tal) {
        InterlockedIncrement(&tal->txDataSendCalls);
        NcmTakeStationTx(tal, port, peer, numQueueFrames);
    }
}

static VOID NcmTxTalSend(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port,
                         WDI_PEER_ID peer, WDI_EXTENDED_TID tid,
                         UINT16 numQueueFrames, UINT32 numActiveFrames,
                         BOOLEAN robustnessFlag)
{
    NcmTal *tal = (NcmTal *)ctx;
    UNREFERENCED_PARAMETER(tid);
    UNREFERENCED_PARAMETER(numActiveFrames);
    UNREFERENCED_PARAMETER(robustnessFlag);
    if (tal) {
        InterlockedIncrement(&tal->txTalSendCalls);
        NcmTakeStationTx(tal, port, peer, numQueueFrames);
    }
}

static VOID NcmTxTalSendComplete(TAL_TXRX_HANDLE ctx, PNET_BUFFER_LIST nbl,
                                 WDI_TX_FRAME_STATUS frameStatus)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(nbl);
    UNREFERENCED_PARAMETER(frameStatus);
}

static VOID NcmTxTalQueueInOrder(TAL_TXRX_HANDLE ctx, WDI_PEER_ID peer,
                                 UINT32 tidBitmask)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(peer);
    UNREFERENCED_PARAMETER(tidBitmask);
}

static VOID NcmTxPeerBacklog(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port,
                             WDI_PEER_ID peer, BOOLEAN backlogged)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(port);
    UNREFERENCED_PARAMETER(peer);
    UNREFERENCED_PARAMETER(backlogged);
}

static VOID NcmRxStop(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port, NDIS_STATUS *status)
{
    NcmTal *tal = (NcmTal *)ctx;
    KIRQL irql;
    UNREFERENCED_PARAMETER(port);
    if (tal) {
        InterlockedIncrement(&tal->rxStopCalls);
        KeAcquireSpinLock(&tal->receiveLock, &irql);
        tal->receiveStopped = TRUE;
        KeReleaseSpinLock(&tal->receiveLock, irql);
    }
    *status = NDIS_STATUS_SUCCESS;
}

static VOID NcmRxFlush(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port)
{
    NcmTal *tal = (NcmTal *)ctx;
    PNET_BUFFER_LIST pending = NcmTakeReceive(tal, TRUE);
    UNREFERENCED_PARAMETER(port);
    InterlockedIncrement(&tal->rxFlushCalls);
    NcmFreeReceiveChain(tal, pending);
    tal->api->RxFlushConfirm(tal->dataPathHandle);
}

static VOID NcmRxRestart(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port)
{
    NcmTal *tal = (NcmTal *)ctx;
    KIRQL irql;
    UNREFERENCED_PARAMETER(port);
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    tal->receiveStopped = FALSE;
    tal->receivePaused = FALSE;
    ++tal->receiveResumes;
    KeReleaseSpinLock(&tal->receiveLock, irql);
}

static VOID NcmRxGetMpdus(TAL_TXRX_HANDLE ctx, WDI_PEER_ID peer,
                          WDI_EXTENDED_TID tid, PNET_BUFFER_LIST *nbl)
{
    *nbl = peer == NcmTalStationPeer && tid == WDI_EXT_TID_UNKNOWN ? NcmTakeReceive(ctx, FALSE) : NULL;
}

static VOID NcmRxReturnFrames(TAL_TXRX_HANDLE ctx, PNET_BUFFER_LIST nbl)
{
    NcmFreeReceiveChain(ctx, nbl);
}

static VOID NcmRxResume(TAL_TXRX_HANDLE ctx)
{
    NcmTal *tal = (NcmTal *)ctx;
    KIRQL irql;
    KeAcquireSpinLock(&tal->receiveLock, &irql);
    tal->receivePaused = FALSE;
    ++tal->receiveResumes;
    KeReleaseSpinLock(&tal->receiveLock, irql);
}

static VOID NcmRxThrottle(TAL_TXRX_HANDLE ctx, WDI_RX_THROTTLE_LEVEL level)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(level);
}

static VOID NcmRxPpduRssi(TAL_TXRX_HANDLE ctx, PNET_BUFFER_LIST nbl, UINT8 *rssi)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(nbl);
    *rssi = 0;
}

static NDIS_STATUS NcmTalStart(TAL_TXRX_HANDLE ctx,
                               PWDI_TXRX_TARGET_CONFIGURATION config,
                               PTAL_TXRX_PARAMETERS parameters)
{
    NcmTal *tal = (NcmTal *)ctx;
    if (tal)
        InterlockedIncrement(tal->talStartCalls);
    if (!ctx || !config || !parameters)
        return NDIS_STATUS_INVALID_PARAMETER;
    if (InterlockedCompareExchange(&tal->removed, 0, 0))
        return NDIS_STATUS_ADAPTER_REMOVED;
    /* Queueing is host-managed; the firmware data path is not wired yet, so
     * publish conservative parameters and accept the start. This does not
     * assert Wi-Fi readiness.
     */
    parameters->MaxOutstandingTransfers = 1;
    return NDIS_STATUS_SUCCESS;
}

static VOID NcmTalStop(TAL_TXRX_HANDLE ctx)
{
    UNREFERENCED_PARAMETER(ctx);
}

static VOID NcmTalAddPort(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port,
                          WDI_OPERATION_MODE mode)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(port);
    UNREFERENCED_PARAMETER(mode);
}

static VOID NcmTalDeletePort(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(port);
}

static VOID NcmTalSetPortOpMode(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port,
                                WDI_OPERATION_MODE mode)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(port);
    UNREFERENCED_PARAMETER(mode);
}

static VOID NcmTalResetPort(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(port);
}

static VOID NcmTalPeerConfig(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port,
                             WDI_PEER_ID peer, PWDI_TXRX_PEER_CFG cfg)
{
    NcmTal *tal = (NcmTal *)ctx;
    UNREFERENCED_PARAMETER(port);
    UNREFERENCED_PARAMETER(peer);
    UNREFERENCED_PARAMETER(cfg);
    if (tal)
        InterlockedIncrement(&tal->peerConfigCalls);
}

static VOID NcmTalPeerDeleteConfirm(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port,
                                    WDI_PEER_ID peer)
{
    NcmTal *tal = ctx;
    if (port == NcmTalStationPort && peer == NcmTalStationPeer)
        InterlockedCompareExchange(&tal->receivePeerState, NcmTalPeerIdle, NcmTalPeerDeleting);
}

_IRQL_requires_(PASSIVE_LEVEL)
NDIS_STATUS
NcmTalInitialize(NDIS_HANDLE adapterHandle, NDIS_HANDLE path, PNDIS_WDI_DATA_API api,
                  PTAL_TXRX_HANDLE tal, PNDIS_MINIPORT_WDI_DATA_HANDLERS handlers,
                  UINT32 *extraSpace, volatile LONG *startCalls)
{
    NcmTal *data;
    NET_BUFFER_LIST_POOL_PARAMETERS pool = {0};
    if (!tal || !extraSpace)
        return NDIS_STATUS_INVALID_PARAMETER;
    *tal = NULL;
    *extraSpace = 0;
    if (!adapterHandle || !path || !api || !handlers || !startCalls)
        return NDIS_STATUS_INVALID_PARAMETER;
    if (api->Header.Type != NDIS_OBJECT_TYPE_WDI_DATA_API ||
        api->Header.Revision < NDIS_OBJECT_TYPE_WDI_DATA_API_REVISION_1 ||
        api->Header.Size < NDIS_SIZEOF_WDI_DATA_API_REVISION_1 ||
        !api->RxFlushConfirm)
        return NDIS_STATUS_INVALID_PARAMETER;
    if (KeGetCurrentIrql() != PASSIVE_LEVEL)
        return NDIS_STATUS_FAILURE;
    data = NdisAllocateMemoryWithTagPriority(adapterHandle, sizeof(*data), 'TmcN',
                                             NormalPoolPriority);
    if (!data)
        return NDIS_STATUS_RESOURCES;
    RtlZeroMemory(data, sizeof(*data));
    data->adapter = adapterHandle;
    data->dataPathHandle = path;
    data->api = api;
    data->talStartCalls = startCalls;
    ExInitializeRundownProtection(&data->receiveAccess);
    KeInitializeSpinLock(&data->receiveLock);
    pool.Header.Type = NDIS_OBJECT_TYPE_DEFAULT;
    pool.Header.Revision = NET_BUFFER_LIST_POOL_PARAMETERS_REVISION_1;
    pool.Header.Size = NDIS_SIZEOF_NET_BUFFER_LIST_POOL_PARAMETERS_REVISION_1;
    pool.fAllocateNetBuffer = TRUE;
    pool.PoolTag = 'RmcN';
    pool.DataSize = NcmTalReceiveBytes;
    data->receivePool = NdisAllocateNetBufferListPool(adapterHandle, &pool);
    if (!data->receivePool) {
        NdisFreeMemory(data, sizeof(*data), 0);
        return NDIS_STATUS_RESOURCES;
    }

    handlers->Header.Type = NDIS_OBJECT_TYPE_MINIPORT_WDI_DATA_HANDLERS;
    handlers->Header.Revision = NDIS_OBJECT_TYPE_MINIPORT_WDI_DATA_HANDLERS_REVISION_1;
    handlers->Header.Size = NDIS_SIZEOF_MINIPORT_WDI_DATA_HANDLERS_REVISION_1;
    handlers->TxAbortHandler = NcmTxAbort;
    handlers->TxTargetDescInitHandler = NcmTxTargetDescInit;
    handlers->TxTargetDescDeInitHandler = NcmTxTargetDescDeInit;
    handlers->TxDataSendHandler = NcmTxDataSend;
    handlers->TxTalSendHandler = NcmTxTalSend;
    handlers->TxTalSendCompleteHandler = NcmTxTalSendComplete;
    handlers->TxTalQueueInOrderHandler = NcmTxTalQueueInOrder;
    handlers->TxPeerBacklogHandler = NcmTxPeerBacklog;
    handlers->RxStopHandler = NcmRxStop;
    handlers->RxFlushHandler = NcmRxFlush;
    handlers->RxRestartHandler = NcmRxRestart;
    handlers->RxGetMpdusHandler = NcmRxGetMpdus;
    handlers->RxReturnFramesHandler = NcmRxReturnFrames;
    handlers->RxResumeHandler = NcmRxResume;
    handlers->RxThrottleHandler = NcmRxThrottle;
    handlers->RxPpduRssiHandler = NcmRxPpduRssi;
    handlers->TalTxRxStartHandler = NcmTalStart;
    handlers->TalTxRxStopHandler = NcmTalStop;
    handlers->TalTxRxAddPortHandler = NcmTalAddPort;
    handlers->TalTxRxDeletePortHandler = NcmTalDeletePort;
    handlers->TalTxRxSetPortOpModeHandler = NcmTalSetPortOpMode;
    handlers->TalTxRxResetPortHandler = NcmTalResetPort;
    handlers->TalTxRxPeerConfigHandler = NcmTalPeerConfig;
    handlers->TalTxRxPeerDeleteConfirmHandler = NcmTalPeerDeleteConfirm;

    *tal = (TAL_TXRX_HANDLE)data;
    return NDIS_STATUS_SUCCESS;
}

VOID
NcmTalDeinitialize(TAL_TXRX_HANDLE tal)
{
    NcmTal *data = (NcmTal *)tal;
    KIRQL irql;
    if (!data)
        return;
    KeAcquireSpinLock(&data->receiveLock, &irql);
    data->receiveStopped = TRUE;
    KeReleaseSpinLock(&data->receiveLock, irql);
    NcmFreeReceiveChain(data, NcmTakeReceive(data, TRUE));
    ExWaitForRundownProtectionRelease(&data->receiveAccess);
    NdisFreeNetBufferListPool(data->receivePool);
    NdisFreeMemory(data, sizeof(*data), 0);
}

VOID NcmTalMarkRemoved(TAL_TXRX_HANDLE tal)
{
    NcmTal *data = (NcmTal *)tal;
    if (data)
        InterlockedExchange(&data->removed, 1);
}
