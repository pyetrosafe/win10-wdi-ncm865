#include "bssindication.h"
#include "../wdibss.h"

NDIS_STATUS NcmIndicateWmiBss(NDIS_HANDLE adapter, NDIS_PORT_NUMBER ndisPort,
                             WDI_PORT_ID wdiPort, const UCHAR *frame,
                             ULONG frameBytes, ULONG linkQuality,
                             UCHAR *scratch, ULONG scratchBytes)
{
    NDIS_STATUS_INDICATION indication = {0};
    uint32_t bytes;
    if (!adapter || !frame || !scratch || wdiPort == WDI_PORT_ID_ADAPTER)
        return NDIS_STATUS_INVALID_PARAMETER;
    if (NcmWdiBuildBssIndication(scratch, scratchBytes, &bytes, wdiPort,
                                 frame, frameBytes, linkQuality))
        return NDIS_STATUS_INVALID_DATA;
    indication.Header.Type = NDIS_OBJECT_TYPE_STATUS_INDICATION;
    indication.Header.Revision = NDIS_STATUS_INDICATION_REVISION_1;
    indication.Header.Size = NDIS_SIZEOF_STATUS_INDICATION_REVISION_1;
    indication.SourceHandle = adapter;
    indication.PortNumber = ndisPort;
    indication.StatusCode = NDIS_STATUS_WDI_INDICATION_BSS_ENTRY_LIST;
    indication.StatusBuffer = scratch;
    indication.StatusBufferSize = bytes;
    NdisMIndicateStatusEx(adapter, &indication);
    return NDIS_STATUS_SUCCESS;
}

void NcmWdiIndicateBeaconSink(void *context, const UCHAR *frame, ULONG bytes)
{
    NcmWdiBssSink *sink = context;
    NcmBeacon beacon;
    int32_t rssi;
    ULONG quality;
    if (!sink)
        return;
    if (!frame || NcmWmiParseBeacon(frame, bytes, &beacon)) {
        sink->lastStatus = NDIS_STATUS_INVALID_DATA;
        return;
    }
    // Conventional linear mapping of measured RSSI to 0..100 link quality.
    rssi = beacon.rssi;
    if (rssi < -100) rssi = -100;
    if (rssi > -50) rssi = -50;
    quality = (ULONG)((rssi + 100) * 2);
    sink->lastStatus = NcmIndicateWmiBss(sink->adapter, sink->ndisPort,
                                         sink->wdiPort, frame, bytes, quality,
                                         sink->scratch, sink->scratchBytes);
    if (sink->lastStatus == NDIS_STATUS_SUCCESS)
        ++sink->indicated;
}
