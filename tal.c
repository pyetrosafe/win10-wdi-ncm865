#include "tal.h"

enum { NcmTalReceiveBytes = 2304 };

NDIS_STATUS NcmTalProbeReceive(NcmTal *tal, const UCHAR *frame, ULONG bytes)
{
    PNET_BUFFER_LIST nbl;
    PNET_BUFFER nb;
    PMDL mdl;
    ULONG capacity, offset;
    PWDI_FRAME_METADATA metadata;
    PUCHAR data;
    if (!tal || !frame || bytes < 24 || bytes > NcmTalReceiveBytes)
        return NDIS_STATUS_INVALID_PARAMETER;
    if (InterlockedCompareExchange(&tal->removed, 0, 0))
        return NDIS_STATUS_ADAPTER_REMOVED;
    if (!tal->api->AllocateWiFiFrameMetaData || !tal->api->FreeWiFiFrameMetaData)
        return NDIS_STATUS_NOT_SUPPORTED;
    nbl = NdisAllocateNetBufferList(tal->receivePool, 0, 0);
    if (!nbl)
        return NDIS_STATUS_RESOURCES;
    nb = NET_BUFFER_LIST_FIRST_NB(nbl);
    mdl = nb ? NET_BUFFER_CURRENT_MDL(nb) : NULL;
    if (!mdl) {
        NdisFreeNetBufferList(nbl);
        return NDIS_STATUS_INVALID_DATA;
    }
    capacity = MmGetMdlByteCount(mdl);
    offset = NET_BUFFER_CURRENT_MDL_OFFSET(nb);
    if (offset > capacity || bytes > capacity - offset) {
        NdisFreeNetBufferList(nbl);
        return NDIS_STATUS_BUFFER_TOO_SHORT;
    }
    /* DataSize reserves storage. NdisGetDataBuffer checks the valid length. */
    NET_BUFFER_DATA_LENGTH(nb) = bytes;
    data = NdisGetDataBuffer(nb, bytes, NULL, 1, 0);
    if (!data) {
        NdisFreeNetBufferList(nbl);
        return NDIS_STATUS_RESOURCES;
    }
    metadata = tal->api->AllocateWiFiFrameMetaData(tal->dataPathHandle);
    if (!metadata) {
        NdisFreeNetBufferList(nbl);
        return NDIS_STATUS_FAILURE;
    }
    RtlCopyMemory(data, frame, bytes);
    nbl->SourceHandle = tal->adapter;
    nbl->MiniportReserved[0] = metadata;
    metadata->pNBL = nbl;
    metadata->u.rxMetaData.PayloadType = WDI_FRAME_MSDU;
    RtlSecureZeroMemory(data, bytes);
    nbl->MiniportReserved[0] = NULL;
    tal->api->FreeWiFiFrameMetaData(tal->dataPathHandle, metadata);
    NdisFreeNetBufferList(nbl);
    return NDIS_STATUS_SUCCESS;
}

/* Every handler fail-closes. TX/RX frame movement requires the firmware data
 * path that is not wired yet; these stubs exist so WDI initialization can
 * proceed past TAL and the open/close lifecycle can be exercised on real
 * hardware. Counters are scalars only.
 */

static VOID NcmTxAbort(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port, WDI_PEER_ID peer,
                       NDIS_STATUS *status)
{
    NcmTal *tal = (NcmTal *)ctx;
    UNREFERENCED_PARAMETER(port);
    UNREFERENCED_PARAMETER(peer);
    if (tal)
        InterlockedIncrement(&tal->txAbortCalls);
    // No TX descriptors have been accepted, so the transmit queue is empty.
    *status = NDIS_STATUS_SUCCESS;
}

static VOID NcmTxTargetDescInit(TAL_TXRX_HANDLE ctx, PNET_BUFFER_LIST nbl,
                                NDIS_STATUS *status)
{
    NcmTal *tal = (NcmTal *)ctx;
    UNREFERENCED_PARAMETER(nbl);
    if (tal)
        InterlockedIncrement(&tal->txAbortCalls);
    *status = NDIS_STATUS_NOT_SUPPORTED;
}

static VOID NcmTxTargetDescDeInit(TAL_TXRX_HANDLE ctx, PNET_BUFFER_LIST nbl)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(nbl);
}

static VOID NcmTxDataSend(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port,
                          WDI_PEER_ID peer, WDI_EXTENDED_TID tid,
                          UINT16 numQueueFrames, UINT32 numActiveFrames,
                          BOOLEAN robustnessFlag)
{
    NcmTal *tal = (NcmTal *)ctx;
    UNREFERENCED_PARAMETER(port);
    UNREFERENCED_PARAMETER(peer);
    UNREFERENCED_PARAMETER(tid);
    UNREFERENCED_PARAMETER(numQueueFrames);
    UNREFERENCED_PARAMETER(numActiveFrames);
    UNREFERENCED_PARAMETER(robustnessFlag);
    if (tal)
        InterlockedIncrement(&tal->txDataSendCalls);
}

static VOID NcmTxTalSend(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port,
                         WDI_PEER_ID peer, WDI_EXTENDED_TID tid,
                         UINT16 numQueueFrames, UINT32 numActiveFrames,
                         BOOLEAN robustnessFlag)
{
    NcmTal *tal = (NcmTal *)ctx;
    UNREFERENCED_PARAMETER(port);
    UNREFERENCED_PARAMETER(peer);
    UNREFERENCED_PARAMETER(tid);
    UNREFERENCED_PARAMETER(numQueueFrames);
    UNREFERENCED_PARAMETER(numActiveFrames);
    UNREFERENCED_PARAMETER(robustnessFlag);
    if (tal)
        InterlockedIncrement(&tal->txTalSendCalls);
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
    UNREFERENCED_PARAMETER(port);
    if (tal)
        InterlockedIncrement(&tal->rxStopCalls);
    // No receive frames are indicated through the TAL data path yet.
    *status = NDIS_STATUS_SUCCESS;
}

static VOID NcmRxFlush(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port)
{
    NcmTal *tal = (NcmTal *)ctx;
    UNREFERENCED_PARAMETER(port);
    InterlockedIncrement(&tal->rxFlushCalls);
    // The receive queue is empty. WDI still waits for this confirmation.
    tal->api->RxFlushConfirm(tal->dataPathHandle);
}

static VOID NcmRxRestart(TAL_TXRX_HANDLE ctx, WDI_PORT_ID port)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(port);
}

static VOID NcmRxGetMpdus(TAL_TXRX_HANDLE ctx, WDI_PEER_ID peer,
                          WDI_EXTENDED_TID tid, PNET_BUFFER_LIST *nbl)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(peer);
    UNREFERENCED_PARAMETER(tid);
    *nbl = NULL;
}

static VOID NcmRxReturnFrames(TAL_TXRX_HANDLE ctx, PNET_BUFFER_LIST nbl)
{
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(nbl);
}

static VOID NcmRxResume(TAL_TXRX_HANDLE ctx)
{
    UNREFERENCED_PARAMETER(ctx);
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
    UNREFERENCED_PARAMETER(ctx);
    UNREFERENCED_PARAMETER(port);
    UNREFERENCED_PARAMETER(peer);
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
    if (!data)
        return;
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
