#pragma once
#pragma warning(push)
#pragma warning(disable:4324 4201)
#include <ndis.h>
#pragma warning(pop)
#include <dot11wdi.h>

/* Caller owns a live adapter and port, holds their rundown protection, and
 * supplies nonpaged scratch memory exclusive to this call. The WDI port ID
 * and NDIS port number are distinct and must not be assumed interchangeable.
 * No pointer to scratch is retained by this helper.
 */
_IRQL_requires_max_(DISPATCH_LEVEL)
NDIS_STATUS NcmIndicateWmiBss(NDIS_HANDLE adapter, NDIS_PORT_NUMBER ndisPort,
                             WDI_PORT_ID wdiPort, const UCHAR *frame,
                             ULONG frameBytes, ULONG linkQuality,
                             UCHAR *scratch, ULONG scratchBytes);
