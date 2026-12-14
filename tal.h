#pragma once
#pragma warning(push)
#pragma warning(disable:4324 4201)
#include <ndis.h>
#pragma warning(pop)
#include <dot11wdi.h>

/* TAL data-path context. NcmTalInitialize stores the WDI data API table and
 * publishes the miniport handler table. Handlers fail closed: they record
 * activity and return NOT_SUPPORTED where the signature allows, because no
 * firmware data path is wired yet. This does not establish Wi-Fi readiness.
 */
typedef struct NcmTal {
    NDIS_HANDLE adapter;             /* NDIS miniport adapter handle */
    NDIS_HANDLE dataPathHandle;       /* NdisMiniportDataPathHandle */
    PNDIS_WDI_DATA_API api;           /* borrowed; WDI owns it */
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

/* Surprise-removal signal from the adapter: fail every handler promptly. */
VOID NcmTalMarkRemoved(TAL_TXRX_HANDLE tal);
