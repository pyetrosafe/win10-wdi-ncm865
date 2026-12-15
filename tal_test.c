#include "tal.h"
#include <assert.h>

static NcmTal storage;
static NDIS_HANDLE expectedPath;
static ULONG flushCalls;
static volatile KIRQL currentIrql = PASSIVE_LEVEL;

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
    expectedPath = &api;
    api.Header.Type = NDIS_OBJECT_TYPE_WDI_DATA_API;
    api.Header.Revision = NDIS_OBJECT_TYPE_WDI_DATA_API_REVISION_1;
    api.Header.Size = NDIS_SIZEOF_WDI_DATA_API_REVISION_1;
    assert(NcmTalInitialize(adapter, expectedPath, &api, &tal, &handlers,
                            &extraSpace, &starts) == NDIS_STATUS_INVALID_PARAMETER);
    api.RxFlushConfirm = TestConfirm;
    assert(NcmTalInitialize(adapter, expectedPath, &api, &tal, &handlers,
                            &extraSpace, &starts) == NDIS_STATUS_SUCCESS);
    handlers.RxStopHandler(tal, 0, &status);
    assert(status == NDIS_STATUS_SUCCESS && flushCalls == 0);
    handlers.RxFlushHandler(tal, 0);
    assert(flushCalls == 1);
    NcmTalMarkRemoved(tal);
    handlers.RxFlushHandler(tal, WDI_PORT_ID_ADAPTER);
    assert(flushCalls == 2 && storage.rxFlushCalls == 2);
    NcmTalDeinitialize(tal);
    return 0;
}
