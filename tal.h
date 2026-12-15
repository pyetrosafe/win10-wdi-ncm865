#pragma once
#pragma warning(push)
#pragma warning(disable:4324 4201)
#include <ndis.h>
#pragma warning(pop)
#include <dot11wdi.h>
#include "dpplan.h"

/* The TAL owns RX storage until WDI returns each indicated frame. */
typedef struct NcmTal {
    NDIS_HANDLE adapter;             /* NDIS miniport adapter handle */
    NDIS_HANDLE dataPathHandle;       /* NdisMiniportDataPathHandle */
    PNDIS_WDI_DATA_API api;           /* borrowed; WDI owns it */
    PVOID owner;                     /* adapter context for detaching the TAL */
    EX_RUNDOWN_REF receiveAccess;
    NDIS_HANDLE receivePool;
    KSPIN_LOCK receiveLock;
    PNET_BUFFER_LIST receivePending;
    BOOLEAN receiveStopped;
    BOOLEAN receivePaused;
    ULONG receiveResumes;
    volatile LONG receivePeerState;
    KEVENT receivePeerDeleted;
    KEVENT stationTxReady;
    BOOLEAN stationTxWindow;
    BOOLEAN stationTxDequeuing;
    BOOLEAN stationTxAbortPending;
    BOOLEAN stationTxNotify;
    WDI_FRAME_ID stationTxId;
    ULONG stationTxBytes;
    UCHAR stationTxFrame[NcmDpStationTxMaxBytes];
    volatile LONG removed;
    /* Scalar counters only; safe to log without redaction. */
    volatile LONG txDataSendCalls;
    volatile LONG txTalSendCalls;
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

/* Indicate one received MSDU while the worker holds receiveAccess. */
typedef VOID (*NcmTalPeerReady)(PVOID context, const UCHAR bssid[6]);
typedef NDIS_STATUS (*NcmTalStationSend)(PVOID context, const UCHAR *frame, ULONG bytes);
NDIS_STATUS NcmTalIndicateReceive(NcmTal *tal, const UCHAR bssid[6], const UCHAR *frame, ULONG bytes,
                                  NcmTalPeerReady ready, PVOID context,
                                  NcmTalStationSend send, PVOID sendContext);

/* Surprise-removal signal from the adapter: fail every handler promptly. */
VOID NcmTalMarkRemoved(TAL_TXRX_HANDLE tal);
