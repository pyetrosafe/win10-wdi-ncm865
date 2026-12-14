#include "../mhi.h"
#include "../bootimage.h"
#include "../bootdma.h"
#include "../bhiio.h"
#include "../mhiboot.h"
#include "../rddmassert.h"
#include <dot11wdi.h>

typedef struct {
    NDIS_HANDLE handle;
    NDIS_WDI_OPEN_ADAPTER_COMPLETE_HANDLER openComplete;
    NDIS_WDI_CLOSE_ADAPTER_COMPLETE_HANDLER closeComplete;
    EX_RUNDOWN_REF hardwareAccess;
    volatile LONG removed;
    volatile LONG stopRequested;
    volatile LONG probePending;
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

// One-shot SBL (first 256 KiB of wlanfw20.mbn) publication to the real NCM865.
// The buffers are released only after the endpoint acknowledged the transfer
// (BHI status == 2) or after a SoC global reset that stopped the endpoint.
static VOID NcmRunRequestedSblTransfer(HANDLE key, NcmAdapter *adapter,
                                       PDEVICE_OBJECT pdo)
{
    UNICODE_STRING request = RTL_CONSTANT_STRING(L"Ncm865SblTransferOnce");
    UNICODE_STRING resultName = RTL_CONSTANT_STRING(L"Ncm865SblTransferResult");
    struct {
        KEY_VALUE_PARTIAL_INFORMATION value;
        ULONG padding;
    } input;
    ULONG size;
    PVOID image = NULL;
    ULONG bytes = 0;
    NcmBootDma *dma = NULL;
    NcmBhiDevice device;
    NcmBhiIo io;
    NcmBhiOwnership ownership = NcmBhiHostOwned;
    PCI_COMMON_CONFIG pci;
    NTSTATUS status, resetStatus = (NTSTATUS)0xC0000000L; // STATUS_NOT_SET-like marker.
    ULONG before = MAXULONG, after = MAXULONG, peek = MAXULONG;
    ULONG doorbell = MAXULONG, environment = MAXULONG;
    ULONG result[16] = {0};

    if (!NT_SUCCESS(ZwQueryValueKey(key, &request, KeyValuePartialInformation,
                                    &input, sizeof(input), &size)) ||
        input.value.Type != REG_DWORD || input.value.DataLength != sizeof(ULONG) ||
        *(UNALIGNED ULONG *)input.value.Data != 1)
        return;
    if (!NT_SUCCESS(ZwDeleteValueKey(key, &request)) || !NT_SUCCESS(ZwFlushKey(key)))
        return;

    status = NcmReadPciConfig(adapter->handle, &pci);
    result[0] = (ULONG)status;
    if (!NT_SUCCESS(status))
        goto done;
    status = NcmLoadBootImage(owner, &image, &bytes);
    result[1] = (ULONG)status;
    result[2] = bytes;
    if (!NT_SUCCESS(status))
        goto done;
    status = NcmPrepareBootDma(pdo, image, bytes, &dma);
    result[3] = (ULONG)status;
    if (!NT_SUCCESS(status))
        goto done;
    status = NcmBhiDeviceOpen(adapter->handle, &adapter->stopRequested, &device);
    result[4] = (ULONG)status;
    if (!NT_SUCCESS(status))
        goto done;

    NcmBhiDeviceFillIo(&device, &io);
    status = NcmBhiTransferSbl(&pci, dma, &io, &ownership);
    result[5] = (ULONG)status;
    result[6] = (ULONG)ownership;
    (void)NcmBhiDevicePeek(&device, 0x2c, &peek);
    (void)NcmBhiDevicePeek(&device, 0x18, &doorbell);
    (void)NcmBhiDevicePeek(&device, 0x28, &environment);
    result[7] = peek;
    result[12] = doorbell;
    result[13] = environment;
    NcmBhiDeviceClose(&device);

    if (ownership == NcmBhiPublished) {
        // The endpoint may still own the buffer; stop it before releasing.
        resetStatus = NcmPulseSocReset(adapter->handle, &before, &after);
        result[8] = (ULONG)resetStatus;
        result[9] = before;
        result[10] = after;
    }
    {
        NcmTransferState afterState;
        if (NcmReadTransferState(adapter->handle, &afterState) == NDIS_STATUS_SUCCESS) {
            result[14] = afterState.mhiStatus;
            result[15] = afterState.executionEnvironment;
        }
    }
done:
    if (image)
        NcmReleaseBootImage(image);
    if (dma && (ownership != NcmBhiPublished || NT_SUCCESS(resetStatus))) {
        NcmFreeBootDma(dma);
        result[11] = 1; // Buffers released.
    } else if (dma) {
        result[11] = 2; // Retained: endpoint ownership is unproven.
    }
    ZwSetValueKey(key, &resultName, 0, REG_BINARY, result, sizeof(result));
}

typedef struct {
    ULONG registrationStatus;
    ULONG interruptType;
    ULONG messageCount;
    volatile LONG interrupts;
} NcmProbeInterrupts;

static MINIPORT_MESSAGE_INTERRUPT NcmProbeMessageIsr;

static BOOLEAN NcmProbeMessageIsr(NDIS_HANDLE context, ULONG message,
                                   PBOOLEAN queueDpc, PULONG targetProcessors)
{
    NcmProbeInterrupts *probe = context;
    UNREFERENCED_PARAMETER(message);
    *queueDpc = FALSE;
    *targetProcessors = 0;
    InterlockedIncrement(&probe->interrupts);
    return TRUE;
}

// Remove all target-origin byte arrays before evidence is persisted. They may
// contain SSIDs, MAC addresses or other identifiers even in debug/RDDM data.
static VOID NcmRedactProbeEvidence(NcmQmiWireEvidence *wire, NcmRddmEvidence *rddm)
{
    NcmRddmAssert found;
    if (!NcmRddmFindAssert(rddm->q6, min(rddm->q6Bytes, (ULONG)sizeof(rddm->q6)), &found) ||
        !NcmRddmFindAssert(rddm->trace, min(rddm->traceBytes, (ULONG)sizeof(rddm->trace)), &found)) {
        wire->rddmAssertFound = 1;
        wire->rddmAssertFunction = found.function;
        wire->rddmAssertCaller = found.caller;
        wire->rddmAssertLine = found.line;
    }
#define NCM_CLEAR_FIELD(field) RtlSecureZeroMemory((field), sizeof(field))
    NCM_CLEAR_FIELD(wire->request); NCM_CLEAR_FIELD(wire->reply);
    NCM_CLEAR_FIELD(wire->frame); NCM_CLEAR_FIELD(wire->bdf);
    NCM_CLEAR_FIELD(wire->wlanCfg); NCM_CLEAR_FIELD(wire->qrtrHeaders);
    NCM_CLEAR_FIELD(wire->ce1FirstBuffer); NCM_CLEAR_FIELD(wire->htcConnectResponse);
    NCM_CLEAR_FIELD(wire->wmiConnectResponse); NCM_CLEAR_FIELD(wire->htcFirstEvent);
    NCM_CLEAR_FIELD(wire->wmiEvents); NCM_CLEAR_FIELD(wire->wmiEchoFrame);
    NCM_CLEAR_FIELD(wire->targetDeviceMemoryTlv); NCM_CLEAR_FIELD(wire->wmiInitFrame);
    NCM_CLEAR_FIELD(wire->httFrame); NCM_CLEAR_FIELD(wire->wmiPostEchoFrame);
    NCM_CLEAR_FIELD(wire->vdevResponse); NCM_CLEAR_FIELD(wire->postInitEvents);
    NCM_CLEAR_FIELD(wire->scanFrames); NCM_CLEAR_FIELD(wire->httCapturedFrames);
    NCM_CLEAR_FIELD(wire->postEchoFrames); NCM_CLEAR_FIELD(wire->scanMgmtFrames);
    NCM_CLEAR_FIELD(wire->targetBeacon);
    NCM_CLEAR_FIELD(wire->frameLength); NCM_CLEAR_FIELD(wire->wmiEventLengths);
    NCM_CLEAR_FIELD(wire->postInitEventLengths); NCM_CLEAR_FIELD(wire->scanFrameLengths);
    NCM_CLEAR_FIELD(wire->httCapturedLengths); NCM_CLEAR_FIELD(wire->postEchoLengths);
    NCM_CLEAR_FIELD(wire->scanMgmtLengths);
    wire->requestBytes = wire->requestChecksum = wire->replyBytes = wire->replyChecksum = 0;
    wire->frameCount = wire->bdfBytes = wire->bdfChecksum = 0;
    wire->wlanCfgBytes = wire->wlanCfgChecksum = wire->qrtrHeaderCount = 0;
    wire->ce1FirstBufferBytes = wire->htcConnectResponseBytes = 0;
    wire->wmiConnectResponseBytes = wire->htcFirstEventBytes = 0;
    wire->wmiEchoBytes = wire->targetDeviceMemoryTlvBytes = wire->wmiInitFrameBytes = 0;
    wire->httFrameBytes = wire->wmiPostEchoBytes = wire->vdevResponseBytes = 0;
    wire->scanCapturedCount = wire->httCapturedCount = wire->postEchoCapturedCount = 0;
    wire->scanMgmtCapturedCount = wire->targetBeaconBytes = 0;
    wire->privacyRedacted = 1;
    NCM_CLEAR_FIELD(rddm->header); NCM_CLEAR_FIELD(rddm->q6); NCM_CLEAR_FIELD(rddm->trace);
    rddm->headerBytes = rddm->q6Bytes = rddm->traceBytes = 0;
#undef NCM_CLEAR_FIELD
}

// Exercise the APIs from a WDI open work item without claiming WDI readiness.
// On any uncertain worker/reset outcome retain the device-owned allocations.
static VOID NcmRunLifecycleProbe(NcmAdapter *adapter, PDEVICE_OBJECT pdo,
                                 NcmProbeDump *dump, NcmRddmEvidence *rddm,
                                 NcmQmiWireEvidence *wire,
                                 NcmIpcrWorkerStats *stats)
{
    NcmBootResources *resources = NULL;
    NcmIpcrDiagnosticWorker *worker = NULL;
    NTSTATUS status, releaseStatus, queryStatus = STATUS_PENDING;
    NTSTATUS workerStatus = STATUS_DEVICE_NOT_READY;
    LARGE_INTEGER interval;
    ULONG pass;
    BOOLEAN joined = TRUE;
    RtlZeroMemory(dump, sizeof(*dump));
    RtlZeroMemory(rddm, sizeof(*rddm));
    RtlZeroMemory(wire, sizeof(*wire));
    dump->final[NcmProbeFinalResetStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    status = NcmBootResourcesCreate(adapter->handle, &adapter->removed, &resources);
    if (status == STATUS_SUCCESS) {
        status = NcmBootResourcesBringupQmi(resources, pdo, owner,
                                             &adapter->stopRequested, dump, rddm, wire);
        dump->final[NcmProbeFinalResetStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
        if (status == STATUS_SUCCESS)
            status = NcmBootResourcesProbeWmi(resources, &adapter->stopRequested,
                                               dump, wire);
        if (status == STATUS_SUCCESS)
            status = NcmIpcrWorkerStart(resources, &adapter->stopRequested,
                                         dump, wire, NULL, NULL, &worker);
        if (status == STATUS_SUCCESS) {
            joined = FALSE;
            interval.QuadPart = -50LL * 10000;
            for (pass = 0; pass < 100; ++pass) {
                queryStatus = NcmIpcrWorkerQuery(worker, &workerStatus);
                if (queryStatus != STATUS_PENDING ||
                    InterlockedCompareExchange(&adapter->stopRequested, 0, 0))
                    break;
                KeDelayExecutionThread(KernelMode, FALSE, &interval);
            }
            status = NcmIpcrWorkerStopAndJoin(&worker, &workerStatus, stats);
            if (status == STATUS_SUCCESS) {
                joined = TRUE;
                status = (queryStatus == STATUS_PENDING || queryStatus == STATUS_SUCCESS)
                    ? workerStatus : queryStatus;
                // A service which exited before being asked to stop cannot
                // establish persistent readiness, even if it returned zero.
                if (queryStatus == STATUS_SUCCESS && status == STATUS_SUCCESS)
                    status = STATUS_DEVICE_NOT_READY;
                if (InterlockedCompareExchange(&adapter->stopRequested, 0, 0) &&
                    status == STATUS_SUCCESS)
                    status = STATUS_CANCELLED;
            }
        }
        dump->ipcr[NcmIpcrStatus] = (ULONG)status;
        if (joined) {
            releaseStatus = NcmBootResourcesReleaseHostOwned(&resources);
            if (releaseStatus == STATUS_DEVICE_BUSY) {
                releaseStatus = NcmBootResourcesShutdown(&resources, 1);
                dump->final[NcmProbeFinalResetStatus] = (ULONG)releaseStatus;
            }
        } else {
            releaseStatus = STATUS_DEVICE_BUSY;
        }
        dump->final[NcmProbeFinalBuffersReleased] =
            releaseStatus == STATUS_SUCCESS ? 1 : 2;
        if (status == STATUS_SUCCESS && releaseStatus != STATUS_SUCCESS)
            status = releaseStatus;
    }
    dump->final[NcmProbeFinalStatus] = (ULONG)status;
}

// One-shot boot probe: SBL, BHIe firmware and READY -> M0. The result
// keeps every register snapshot so a failure can be diagnosed without a
// debugger attached to the endpoint.
static VOID NcmWriteBootProbe(HANDLE key, NcmAdapter *adapter,
                              PDEVICE_OBJECT pdo, ULONG profile)
{
    UNICODE_STRING resultName = RTL_CONSTANT_STRING(L"Ncm865BootProbeResult");
    UNICODE_STRING msiName = RTL_CONSTANT_STRING(L"Ncm865ProbeMsiResult");
    UNICODE_STRING rddmName = RTL_CONSTANT_STRING(L"Ncm865RddmResult");
    UNICODE_STRING wireName = RTL_CONSTANT_STRING(L"Ncm865QmiWireResult");
    UNICODE_STRING lifecycleName = RTL_CONSTANT_STRING(L"Ncm865LifecycleMetrics");
    NDIS_MINIPORT_INTERRUPT_CHARACTERISTICS irq = {0};
    NDIS_HANDLE interrupt = NULL;
    NcmProbeInterrupts *interrupts;
    NcmProbeDump *dump;
    NcmRddmEvidence *rddm;
    NcmQmiWireEvidence *wire;
    NcmIpcrWorkerStats lifecycleStats = {0};

    dump = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*dump), 'dBpN');
    if (!dump)
        return;
    rddm = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*rddm), 'rBpN');
    if (!rddm) {
        ExFreePoolWithTag(dump, 'dBpN');
        return;
    }
    wire = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*wire), 'wBpN');
    if (!wire) {
        ExFreePoolWithTag(rddm, 'rBpN');
        ExFreePoolWithTag(dump, 'dBpN');
        return;
    }
    interrupts = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*interrupts), 'iBpN');
    if (!interrupts) {
        ExFreePoolWithTag(wire, 'wBpN');
        ExFreePoolWithTag(rddm, 'rBpN');
        ExFreePoolWithTag(dump, 'dBpN');
        return;
    }
    irq.Header.Type = NDIS_OBJECT_TYPE_MINIPORT_INTERRUPT;
    irq.Header.Revision = NDIS_MINIPORT_INTERRUPT_REVISION_1;
    irq.Header.Size = NDIS_SIZEOF_MINIPORT_INTERRUPT_CHARACTERISTICS_REVISION_1;
    irq.MsiSupported = TRUE;
    irq.MessageInterruptHandler = NcmProbeMessageIsr;
    interrupts->registrationStatus = NdisMRegisterInterruptEx(
        adapter->handle, interrupts, &irq, &interrupt);
    if (interrupts->registrationStatus == NDIS_STATUS_SUCCESS) {
        interrupts->interruptType = irq.InterruptType;
        if (irq.MessageInfoTable)
            interrupts->messageCount = irq.MessageInfoTable->MessageCount;
    }
    if (interrupts->interruptType == NDIS_CONNECT_MESSAGE_BASED && interrupts->messageCount) {
        if (profile == 0xFFFFFFFE)
            NcmRunLifecycleProbe(adapter, pdo, dump, rddm, wire, &lifecycleStats);
        else
            (void)NcmRunBootProbe(adapter->handle, pdo, owner, &adapter->stopRequested,
                                  &adapter->removed, dump, rddm, wire);
    } else {
        dump->final[NcmProbeFinalStatus] = (ULONG)STATUS_DEVICE_CONFIGURATION_ERROR;
    }
    if (interrupt)
        NdisMDeregisterInterruptEx(interrupt);
    NcmRedactProbeEvidence(wire, rddm);
    ZwSetValueKey(key, &msiName, 0, REG_BINARY, interrupts, sizeof(*interrupts));
    ExFreePoolWithTag(interrupts, 'iBpN');
    ZwSetValueKey(key, &rddmName, 0, REG_BINARY, rddm, sizeof(*rddm));
    ExFreePoolWithTag(rddm, 'rBpN');
    ZwSetValueKey(key, &wireName, 0, REG_BINARY, wire, sizeof(*wire));
    ExFreePoolWithTag(wire, 'wBpN');
    if (profile == 0xFFFFFFFE)
        ZwSetValueKey(key, &lifecycleName, 0, REG_BINARY,
                      &lifecycleStats, sizeof(lifecycleStats));
    dump->final[NcmProbeFinalProfile] = profile;
    ZwSetValueKey(key, &resultName, 0, REG_BINARY, dump, sizeof(*dump));
    ExFreePoolWithTag(dump, 'dBpN');
}

static VOID NcmRunRequestedBootProbe(HANDLE key, NcmAdapter *adapter,
                                     PDEVICE_OBJECT pdo)
{
    UNICODE_STRING request = RTL_CONSTANT_STRING(L"Ncm865BootProbeOnce");
    struct {
        KEY_VALUE_PARTIAL_INFORMATION value;
        ULONG padding;
    } input;
    ULONG size;

    if (!NT_SUCCESS(ZwQueryValueKey(key, &request, KeyValuePartialInformation,
                                    &input, sizeof(input), &size)) ||
        input.value.Type != REG_DWORD || input.value.DataLength != sizeof(ULONG) ||
        (*(UNALIGNED ULONG *)input.value.Data != 1 &&
         *(UNALIGNED ULONG *)input.value.Data != 2))
        return;
    if (!NT_SUCCESS(ZwDeleteValueKey(key, &request)) || !NT_SUCCESS(ZwFlushKey(key)))
        return;

    NcmWriteBootProbe(key, adapter, pdo,
                      *(UNALIGNED ULONG *)input.value.Data == 2
                          ? 0xFFFFFFFE : 0xFFFFFFFF);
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
    RtlZeroMemory(adapter, sizeof(*adapter));
    adapter->handle = handle;
    adapter->openComplete = wdi->OpenAdapterCompleteHandler;
    adapter->closeComplete = wdi->CloseAdapterCompleteHandler;
    ExInitializeRundownProtection(&adapter->hardwareAccess);
    attributes->MiniportAdapterContext = adapter;
    attributes->InterfaceType = NdisInterfacePci;
    return NDIS_STATUS_SUCCESS;
}

VOID
NcmPnp(NDIS_HANDLE context, PNET_DEVICE_PNP_EVENT event)
{
    NcmAdapter *adapter = context;
    if (event->DevicePnPEvent == NdisDevicePnPEventSurpriseRemoved) {
        InterlockedExchange(&adapter->removed, 1);
        InterlockedExchange(&adapter->stopRequested, 1);
        ExWaitForRundownProtectionRelease(&adapter->hardwareAccess);
    }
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
    NDIS_HANDLE handle = adapter->handle;
    NDIS_WDI_OPEN_ADAPTER_COMPLETE_HANDLER complete = adapter->openComplete;
    NDIS_STATUS status = NDIS_STATUS_ADAPTER_REMOVED;
    NcmBootState state = {0};

    // NcmOpen acquired rundown before queuing and transferred it to this work
    // item, so surprise-removal rundown also waits for a queued worker.
    {
        PDEVICE_OBJECT pdo = NULL;
        HANDLE key;
        // A queued work item may start after stop/removal was requested but
        // before rundown blocks new acquisitions. Do not touch hardware then.
        if (InterlockedCompareExchange(&adapter->stopRequested, 0, 0))
            goto releaseHardware;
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
                NcmRunRequestedSblTransfer(key, adapter, pdo);
                NcmRunRequestedBootProbe(key, adapter, pdo);
            }
            ZwClose(key);
        }
releaseHardware:
        InterlockedExchange(&adapter->probePending, 0);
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
    complete(handle, status);
}

NDIS_STATUS
NcmOpen(NDIS_HANDLE context, PNDIS_MINIPORT_INIT_PARAMETERS init)
{
    NcmAdapter *adapter = context;
    NDIS_HANDLE workItem;
    UNREFERENCED_PARAMETER(init);
    if (!ExAcquireRundownProtection(&adapter->hardwareAccess))
        return NDIS_STATUS_ADAPTER_REMOVED;
    if (InterlockedCompareExchange(&adapter->removed, 0, 0)) {
        ExReleaseRundownProtection(&adapter->hardwareAccess);
        return NDIS_STATUS_ADAPTER_REMOVED;
    }
    if (InterlockedCompareExchange(&adapter->stopRequested, 0, 0)) {
        ExReleaseRundownProtection(&adapter->hardwareAccess);
        return NDIS_STATUS_INVALID_STATE;
    }
    if (InterlockedCompareExchange(&adapter->probePending, 1, 0)) {
        ExReleaseRundownProtection(&adapter->hardwareAccess);
        return NDIS_STATUS_INVALID_STATE;
    }
    workItem = NdisAllocateIoWorkItem(adapter->handle);
    if (!workItem) {
        InterlockedExchange(&adapter->probePending, 0);
        ExReleaseRundownProtection(&adapter->hardwareAccess);
        return NDIS_STATUS_RESOURCES;
    }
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
