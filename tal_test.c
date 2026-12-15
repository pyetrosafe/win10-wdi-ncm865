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
static ULONG receiveCapacity = sizeof(receiveBuffer);

static VOID TestRundown(PEX_RUNDOWN_REF ref)
{
    assert(ref == &storage.receiveAccess);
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

static PNET_BUFFER_LIST TestAllocateNbl(NDIS_HANDLE pool, USHORT context, USHORT backfill)
{
    assert(pool == &receiveNbl && !receiveAllocated && !context && !backfill);
    receiveAllocated = TRUE;
    NET_BUFFER_LIST_FIRST_NB(&receiveNbl) = &receiveNb;
    receiveMdl.ByteCount = receiveCapacity;
    NET_BUFFER_CURRENT_MDL(&receiveNb) = &receiveMdl;
    NET_BUFFER_DATA_LENGTH(&receiveNb) = 0;
    return &receiveNbl;
}

static VOID TestFreeNbl(PNET_BUFFER_LIST nbl)
{
    assert(nbl == &receiveNbl && receiveAllocated && !nbl->MiniportReserved[0]);
    receiveAllocated = FALSE;
    ++receiveFreed;
}

static PVOID TestGetBuffer(PNET_BUFFER nb, ULONG bytes, PVOID scratch, UINT align, UINT offset)
{
    assert(nb == &receiveNb && bytes <= NET_BUFFER_DATA_LENGTH(nb));
    assert(!scratch && align == 1 && !offset);
    return receiveBuffer;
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

#undef KeGetCurrentIrql
#define KeGetCurrentIrql() currentIrql
#define NdisAllocateMemoryWithTagPriority TestAllocate
#define NdisFreeMemory TestFree
#define ExInitializeRundownProtection TestRundown
#define ExWaitForRundownProtectionRelease TestRundown
#define NdisAllocateNetBufferListPool TestAllocatePool
#define NdisFreeNetBufferListPool TestFreePool
#define NdisAllocateNetBufferList TestAllocateNbl
#define NdisFreeNetBufferList TestFreeNbl
#define NdisGetDataBuffer TestGetBuffer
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
    api.Header.Type = NDIS_OBJECT_TYPE_WDI_DATA_API;
    api.Header.Revision = NDIS_OBJECT_TYPE_WDI_DATA_API_REVISION_1;
    api.Header.Size = NDIS_SIZEOF_WDI_DATA_API_REVISION_1;
    assert(NcmTalInitialize(adapter, expectedPath, &api, &tal, &handlers,
                            &extraSpace, &starts) == NDIS_STATUS_INVALID_PARAMETER);
    api.RxFlushConfirm = TestConfirm;
    assert(NcmTalInitialize(adapter, expectedPath, &api, &tal, &handlers,
                            &extraSpace, &starts) == NDIS_STATUS_SUCCESS);
    assert(NcmTalProbeReceive(tal, frame, sizeof(frame)) == NDIS_STATUS_NOT_SUPPORTED);
    api.AllocateWiFiFrameMetaData = TestAllocateMetadata;
    api.FreeWiFiFrameMetaData = TestFreeMetadata;
    assert(NcmTalProbeReceive(tal, frame, sizeof(frame)) == NDIS_STATUS_SUCCESS);
    assert(receiveFreed == 1 && !receiveAllocated);
    receiveCapacity = sizeof(frame) - 1;
    assert(NcmTalProbeReceive(tal, frame, sizeof(frame)) == NDIS_STATUS_BUFFER_TOO_SHORT);
    assert(receiveFreed == 2 && !receiveAllocated);
    handlers.RxStopHandler(tal, 0, &status);
    assert(status == NDIS_STATUS_SUCCESS && flushCalls == 0);
    handlers.RxFlushHandler(tal, 0);
    assert(flushCalls == 1);
    NcmTalMarkRemoved(tal);
    assert(NcmTalProbeReceive(tal, frame, sizeof(frame)) == NDIS_STATUS_ADAPTER_REMOVED);
    handlers.RxFlushHandler(tal, WDI_PORT_ID_ADAPTER);
    assert(flushCalls == 2 && storage.rxFlushCalls == 2);
    NcmTalDeinitialize(tal);
    return 0;
}
