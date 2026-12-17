#pragma once
#pragma warning(push)
#pragma warning(disable:4324 4201)
#include <ndis.h>
#pragma warning(pop)
#include <dot11wdi.h>
#include "dpplan.h"

enum { NcmTalStationTxSlots = NcmDpStationTxSlots };
typedef struct {
    WDI_FRAME_ID id;
    ULONG bytes;
    ULONG exemption;
    ULONGLONG queuedAt;
    UCHAR frame[NcmDpStationTxMaxBytes];
} NcmTalTxSlot;

typedef struct {
    ULONG oldestUs;
    ULONG newestUs;
} NcmTalTxQueueAge;

/* The TAL owns RX storage until WDI returns each indicated frame. */
typedef struct NcmTal {
    NDIS_HANDLE adapter;             /* NDIS miniport adapter handle */
    NDIS_HANDLE dataPathHandle;       /* NdisMiniportDataPathHandle */
    PNDIS_WDI_DATA_API api;           /* borrowed; WDI owns it */
    PVOID owner;                     /* adapter context for detaching the TAL */
    VOID (*stationTxReady)(PVOID owner);
    EX_RUNDOWN_REF receiveAccess;
    NDIS_HANDLE receivePool;
    KSPIN_LOCK receiveLock;
    PNET_BUFFER_LIST receivePending;
    PNET_BUFFER_LIST receiveTail;
    ULONG receiveCount;
    BOOLEAN receiveStopped;
    BOOLEAN receivePaused;
    ULONG receiveResumes;
    volatile LONG receivePeerState;
    BOOLEAN stationTxWindow;
    BOOLEAN stationTxAuthorized;
    BOOLEAN stationTxDequeuing;
    BOOLEAN stationTxAbortPending;
    BOOLEAN stationTxCreditPaused;
    ULONG stationTxHead;
    ULONG stationTxCount;
    NcmTalTxSlot stationTx[NcmTalStationTxSlots];
    volatile LONG removed;
    /* Scalar counters only; safe to log without redaction. */
    volatile LONG txDataSendCalls;
    volatile LONG txTalSendCalls;
    volatile LONG stationTxDescRequests;
    volatile LONG stationTxDescAccepted;
    volatile LONG stationTxSendCompletions;
    volatile LONG stationTxLastEtherType;
    volatile LONG txAbortCalls;
    volatile LONG rxStopCalls;
    volatile LONG rxFlushCalls;
    volatile LONG *talStartCalls;    /* Borrowed from the adapter context */
    volatile LONG peerConfigCalls;
} NcmTal;

/* Full MINIPORT_WDI_TAL_TXRX_INITIALIZE implementation. */
_IRQL_requires_(PASSIVE_LEVEL)
NDIS_STATUS
NcmTalInitialize(NDIS_HANDLE adapterHandle, NDIS_HANDLE path, PNDIS_WDI_DATA_API api,
                  PTAL_TXRX_HANDLE tal, PNDIS_MINIPORT_WDI_DATA_HANDLERS handlers,
                  UINT32 *extraSpace, volatile LONG *startCalls);

VOID
NcmTalDeinitialize(TAL_TXRX_HANDLE tal);

typedef NDIS_STATUS (*NcmTalStationSend)(PVOID context, const UCHAR *frame, ULONG bytes, ULONG exemption);
typedef VOID (*NcmTalStationBatchSend)(PVOID context, NcmDpStationTxFrame *frames, ULONG count);
/* The station worker owns the peer lifetime and holds receiveAccess during callbacks. */
NDIS_STATUS NcmTalStartStation(NcmTal *tal, const UCHAR bssid[6]);
NDIS_STATUS NcmTalStationReceive(NcmTal *tal, const UCHAR *frame, ULONG bytes);
NDIS_STATUS NcmTalQueueStationReceive(NcmTal *tal, const UCHAR *frame, ULONG bytes);
NDIS_STATUS NcmTalIndicateStationReceive(NcmTal *tal, ULONG *accepted);
VOID NcmTalServiceStationTx(NcmTal *tal, NcmTalStationSend send, PVOID sendContext);
BOOLEAN NcmTalServiceStationTxBatch(NcmTal *tal, NcmTalStationBatchSend send, PVOID sendContext,
                                    NcmTalTxQueueAge *age);
NDIS_STATUS NcmTalStopStation(NcmTal *tal);
VOID NcmTalAuthorizeStation(NcmTal *tal);

/* Surprise-removal signal from the adapter: fail every handler promptly. */
VOID NcmTalMarkRemoved(TAL_TXRX_HANDLE tal);
