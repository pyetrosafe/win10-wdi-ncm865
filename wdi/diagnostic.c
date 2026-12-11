#include "../mhi.h"
#include "../bootimage.h"
#include "../bootdma.h"
#include <dot11wdi.h>

typedef struct {
    NDIS_HANDLE handle;
    NDIS_WDI_OPEN_ADAPTER_COMPLETE_HANDLER openComplete;
    EX_RUNDOWN_REF hardwareAccess;
} NcmAdapter;

static NDIS_HANDLE driverHandle;
static PDRIVER_OBJECT owner;
DRIVER_INITIALIZE DriverEntry;
static MINIPORT_UNLOAD NcmUnload;
static MINIPORT_OID_REQUEST NcmOid;
static MINIPORT_DEVICE_PNP_EVENT_NOTIFY NcmPnp;
static MINIPORT_WDI_ALLOCATE_ADAPTER NcmAllocate;
static MINIPORT_WDI_FREE_ADAPTER NcmFree;
static MINIPORT_WDI_OPEN_ADAPTER NcmOpen;
static MINIPORT_WDI_CLOSE_ADAPTER NcmClose;
static MINIPORT_WDI_TAL_TXRX_INITIALIZE NcmTalInitialize;
static MINIPORT_WDI_TAL_TXRX_DEINITIALIZE NcmTalDeinitialize;
static MINIPORT_WDI_ADAPTER_HANG_DIAGNOSE NcmHangDiagnose;
static NDIS_IO_WORKITEM_FUNCTION NcmProbe;

static VOID NcmRunRequestedReset(HANDLE key, NDIS_HANDLE adapter)
{
    UNICODE_STRING request = RTL_CONSTANT_STRING(L"Ncm865SocResetOnce");
    UNICODE_STRING resultName = RTL_CONSTANT_STRING(L"Ncm865SocResetResult");
    struct {
        KEY_VALUE_PARTIAL_INFORMATION value;
        ULONG padding;
    } input;
    ULONG size;
    NcmBootState post = {0};
    ULONG result[7] = {0};

    if (!NT_SUCCESS(ZwQueryValueKey(key, &request, KeyValuePartialInformation,
                                    &input, sizeof(input), &size)) ||
        input.value.Type != REG_DWORD || input.value.DataLength != sizeof(ULONG) ||
        *(UNALIGNED ULONG *)input.value.Data != 1)
        return;
    if (!NT_SUCCESS(ZwDeleteValueKey(key, &request)) || !NT_SUCCESS(ZwFlushKey(key)))
        return;
    result[0] = (ULONG)NcmPulseSocReset(adapter, &result[1], &result[2]);
    result[3] = (ULONG)NcmReadBootState(adapter, &post);
    result[4] = post.bhiOffset;
    result[5] = ((ULONG)post.majorVersion << 8) | post.minorVersion;
    result[6] = post.executionEnvironment;
    ZwSetValueKey(key, &resultName, 0, REG_BINARY, result, sizeof(result));
}

NDIS_STATUS
NcmAllocate(NDIS_HANDLE handle, NDIS_HANDLE driver,
            PNDIS_MINIPORT_INIT_PARAMETERS init, PNDIS_WDI_INIT_PARAMETERS wdi,
            PNDIS_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES attributes)
{
    NcmAdapter *adapter;
    UNREFERENCED_PARAMETER(driver);
    UNREFERENCED_PARAMETER(init);
    adapter = NdisAllocateMemoryWithTagPriority(handle, sizeof(*adapter),
                                                'DmcN', NormalPoolPriority);
    if (!adapter)
        return NDIS_STATUS_RESOURCES;
    adapter->handle = handle;
    adapter->openComplete = wdi->OpenAdapterCompleteHandler;
    ExInitializeRundownProtection(&adapter->hardwareAccess);
    attributes->MiniportAdapterContext = adapter;
    attributes->InterfaceType = NdisInterfacePci;
    return NDIS_STATUS_SUCCESS;
}

VOID
NcmPnp(NDIS_HANDLE context, PNET_DEVICE_PNP_EVENT event)
{
    NcmAdapter *adapter = context;
    if (event->DevicePnPEvent == NdisDevicePnPEventSurpriseRemoved)
        ExWaitForRundownProtectionRelease(&adapter->hardwareAccess);
}

VOID
NcmFree(NDIS_HANDLE context)
{
    NdisFreeMemory(context, sizeof(NcmAdapter), 0);
}

VOID
NcmProbe(PVOID context, NDIS_HANDLE workItem)
{
    NcmAdapter *adapter = context;
    NDIS_STATUS status = NDIS_STATUS_ADAPTER_REMOVED;
    NcmBootState state = {0};

    if (ExAcquireRundownProtection(&adapter->hardwareAccess)) {
        PDEVICE_OBJECT pdo = NULL;
        HANDLE key;
        status = NcmReadBootState(adapter->handle, &state);
        NdisMGetDeviceProperty(adapter->handle, &pdo, NULL, NULL, NULL, NULL);
        if (pdo && NT_SUCCESS(IoOpenDeviceRegistryKey(pdo, PLUGPLAY_REGKEY_DEVICE,
                                                      KEY_QUERY_VALUE | KEY_SET_VALUE, &key))) {
            UNICODE_STRING name = RTL_CONSTANT_STRING(L"Ncm865ProbeResult");
            ULONG result[] = {(ULONG)status, state.bhiOffset, state.majorVersion,
                              state.minorVersion, state.executionEnvironment};
            ZwSetValueKey(key, &name, 0, REG_BINARY, result, sizeof(result));
            {
                UNICODE_STRING transferName = RTL_CONSTANT_STRING(L"Ncm865TransferState");
                struct {
                    NDIS_STATUS status;
                    NcmTransferState registers;
                    ULONG pciCommand;
                } snapshot = {0};
                USHORT command;
                snapshot.status = NcmReadTransferState(adapter->handle, &snapshot.registers);
                snapshot.pciCommand = MAXULONG;
                if (NdisMGetBusData(adapter->handle, PCI_WHICHSPACE_CONFIG,
                                    FIELD_OFFSET(PCI_COMMON_CONFIG, Command),
                                    &command, sizeof(command)) == sizeof(command))
                    snapshot.pciCommand = command;
                ZwSetValueKey(key, &transferName, 0, REG_BINARY, &snapshot, sizeof(snapshot));
            }
            {
                UNICODE_STRING resetName = RTL_CONSTANT_STRING(L"Ncm865ResetCapabilities");
                ULONG capabilities[2] = {0};
                capabilities[0] = (ULONG)NcmQueryResetTypes(adapter->handle, &capabilities[1]);
                ZwSetValueKey(key, &resetName, 0, REG_BINARY, capabilities, sizeof(capabilities));
            }
            if (status == NDIS_STATUS_SUCCESS && state.majorVersion == 2 &&
                state.executionEnvironment == 0) {
                UNICODE_STRING fwName = RTL_CONSTANT_STRING(L"Ncm865FirmwarePreparation");
                PVOID image;
                ULONG bytes;
                NcmBootDma *dma;
                ULONG preparation[4] = {0};
                status = NcmLoadBootImage(owner, &image, &bytes);
                preparation[0] = status;
                preparation[1] = bytes;
                preparation[2] = (ULONG)STATUS_NOT_SUPPORTED;
                if (NT_SUCCESS(status)) {
                    status = NcmPrepareBootDma(pdo, image, bytes, &dma);
                    NcmReleaseBootImage(image);
                    preparation[2] = status;
                    if (NT_SUCCESS(status)) {
                        preparation[3] = NcmBootDmaVectorBytes(dma);
                        // No doorbell written: the endpoint has not acquired the buffers.
                        NcmFreeBootDma(dma);
                    }
                }
                ZwSetValueKey(key, &fwName, 0, REG_BINARY, preparation, sizeof(preparation));
                if (NT_SUCCESS(status))
                    NcmRunRequestedReset(key, adapter->handle);
            }
            ZwClose(key);
        }
        ExReleaseRundownProtection(&adapter->hardwareAccess);
    }
    if (status == NDIS_STATUS_SUCCESS) {
        DbgPrintEx(DPFLTR_IHVNETWORK_ID, DPFLTR_INFO_LEVEL,
                   "NCM865: BHI offset=%#lx version=%u.%u EE=%#lx\n",
                   state.bhiOffset, state.majorVersion, state.minorVersion,
                   state.executionEnvironment);
        // Reading the registers did not start firmware or initialize the NIC.
        status = NDIS_STATUS_NOT_SUPPORTED;
    } else {
        DbgPrintEx(DPFLTR_IHVNETWORK_ID, DPFLTR_ERROR_LEVEL,
                   "NCM865: boot state unavailable (%#lx)\n", (ULONG)status);
    }
    NdisFreeIoWorkItem(workItem);
    adapter->openComplete(adapter->handle, status);
}

NDIS_STATUS
NcmOpen(NDIS_HANDLE context, PNDIS_MINIPORT_INIT_PARAMETERS init)
{
    NcmAdapter *adapter = context;
    NDIS_HANDLE workItem;
    UNREFERENCED_PARAMETER(init);
    workItem = NdisAllocateIoWorkItem(adapter->handle);
    if (!workItem)
        return NDIS_STATUS_RESOURCES;
    NdisQueueIoWorkItem(workItem, NcmProbe, context);
    return NDIS_STATUS_SUCCESS; // Task accepted; NcmProbe reports final status.
}

NDIS_STATUS
NcmClose(NDIS_HANDLE context)
{
    UNREFERENCED_PARAMETER(context);
    return NDIS_STATUS_INVALID_STATE; // Open never completes successfully.
}

NDIS_STATUS
NcmOid(NDIS_HANDLE context, PNDIS_OID_REQUEST request)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(request);
    return NDIS_STATUS_NOT_SUPPORTED;
}

NDIS_STATUS
NcmTalInitialize(NDIS_HANDLE context, NDIS_HANDLE path, PNDIS_WDI_DATA_API api,
                 PTAL_TXRX_HANDLE tal, PNDIS_MINIPORT_WDI_DATA_HANDLERS handlers,
                 UINT32 *extraSpace)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(path);
    UNREFERENCED_PARAMETER(api);
    UNREFERENCED_PARAMETER(handlers);
    *tal = NULL;
    *extraSpace = 0;
    return NDIS_STATUS_NOT_SUPPORTED;
}

VOID
NcmTalDeinitialize(TAL_TXRX_HANDLE tal)
{
    UNREFERENCED_PARAMETER(tal); // No TAL context was created.
}

NDIS_STATUS
NcmHangDiagnose(NDIS_HANDLE context, eDiagnoseLevel level, UINT32 capacity,
                UINT8 *buffer, UINT32 *size)
{
    UNREFERENCED_PARAMETER(context);
    UNREFERENCED_PARAMETER(level);
    UNREFERENCED_PARAMETER(capacity);
    UNREFERENCED_PARAMETER(buffer);
    *size = 0;
    return NDIS_STATUS_NOT_SUPPORTED;
}

VOID
NcmUnload(PDRIVER_OBJECT driver)
{
    UNREFERENCED_PARAMETER(driver);
    NdisMDeregisterWdiMiniportDriver(driverHandle);
}

NTSTATUS
DriverEntry(PDRIVER_OBJECT driver, PUNICODE_STRING path)
{
    NDIS_MINIPORT_DRIVER_CHARACTERISTICS miniport = {0};
    NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS wdi = {0};
    owner = driver;

    miniport.Header.Type = NDIS_OBJECT_TYPE_MINIPORT_DRIVER_CHARACTERISTICS;
    miniport.Header.Revision = NDIS_MINIPORT_DRIVER_CHARACTERISTICS_REVISION_3;
    miniport.Header.Size = NDIS_SIZEOF_MINIPORT_DRIVER_CHARACTERISTICS_REVISION_3;
    miniport.MajorNdisVersion = 6;
    miniport.MinorNdisVersion = 80;
    miniport.MajorDriverVersion = 1;
    miniport.OidRequestHandler = NcmOid;
    miniport.UnloadHandler = NcmUnload;
    miniport.DevicePnPEventNotifyHandler = NcmPnp;

    wdi.Header.Type = NDIS_OBJECT_TYPE_MINIPORT_WDI_CHARACTERISTICS;
    wdi.Header.Revision = NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS_REVISION_1;
    wdi.Header.Size = NDIS_SIZEOF_MINIPORT_WDI_CHARACTERISTICS_REVISION_1;
    wdi.WdiVersion = WDI_VERSION_LATEST;
    wdi.AllocateAdapterHandler = NcmAllocate;
    wdi.FreeAdapterHandler = NcmFree;
    wdi.OpenAdapterHandler = NcmOpen;
    wdi.CloseAdapterHandler = NcmClose;
    wdi.TalTxRxInitializeHandler = NcmTalInitialize;
    wdi.TalTxRxDeinitializeHandler = NcmTalDeinitialize;
    wdi.HangDiagnoseHandler = NcmHangDiagnose;
    return NdisMRegisterWdiMiniportDriver(driver, path, NULL, &miniport, &wdi,
                                          &driverHandle);
}
