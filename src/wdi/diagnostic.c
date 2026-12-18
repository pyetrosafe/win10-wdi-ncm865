#include "../mhi.h"
#include "../bootimage.h"
#include "../bootdma.h"
#include "../bhiio.h"
#include "../mhiboot.h"
#include "../rddmassert.h"
#include "../tal.h"
#include "../wdicaps.h"
#include "../wifichannel.h"
#include "bssindication.h"
#include <dot11wdi.h>
#include <evntprov.h>

static const GUID NcmTraceProvider =
    {0xa12f8651, 0xa479, 0x4c98, {0x81, 0x7c, 0x19, 0x8a, 0x65, 0x54, 0x32, 0x11}};
static REGHANDLE NcmTraceHandle;

VOID NcmTraceWdi(NcmWdiTraceEvent event, ULONG status, ULONG detail)
{
    EVENT_DESCRIPTOR descriptor = {0};
    EVENT_DATA_DESCRIPTOR data;
    ULONG values[] = {status, detail};
    if (!NcmTraceHandle || !EtwProviderEnabled(NcmTraceHandle, 4, 1))
        return;
    descriptor.Id = (USHORT)event;
    descriptor.Version = 1;
    descriptor.Level = 4;
    descriptor.Keyword = 1;
    EventDataDescCreate(&data, values, sizeof(values));
    (void)EtwWrite(NcmTraceHandle, &descriptor, NULL, 1, &data);
}

// Close-time evidence: scalars only, safe to persist without redaction.
typedef struct {
    ULONG workerStatus;
    ULONG joinStatus;
    ULONG releaseStatus;
    NcmIpcrWorkerStats stats;
} NCM865_CLOSE_METRICS;

typedef struct {
    ULONGLONG startedUtc;
    ULONG revision;
    ULONG phase;
    ULONG status;
    ULONG systemShutdown;
} NCM865_CLOSE_RECORD;

enum {
    NcmCloseStarted = 1,
    NcmCloseResetStarted,
    NcmCloseResetFinished,
    NcmCloseHostOwned,
    NcmCloseJoinFailed
};

static VOID NcmRecordClose(HANDLE key, NCM865_CLOSE_RECORD *record,
                           ULONG phase, NTSTATUS status)
{
    UNICODE_STRING name = RTL_CONSTANT_STRING(L"Ncm865CloseRecord");
    if (!key)
        return;
    record->phase = phase;
    record->status = (ULONG)status;
    (void)ZwSetValueKey(key, &name, 0, REG_BINARY, record, sizeof(*record));
}

typedef struct {
    ULONG revision;
    ULONG stage;
    ULONG status;
    ULONG mhiStatus;
    ULONG commandStatus;
    ULONG ipcrStatus;
    ULONG qmiStep;
    ULONG qmiReceived;
    ULONG rddmStatus;
    ULONG discardStatus;
    ULONG qmiSent;
    ULONG memReady;
    ULONG assertFound;
    ULONG assertFunction;
    ULONG assertCaller;
    ULONG assertLine;
    ULONG memAllocStatus;
    ULONG memFailedRegion;
    ULONG memAllocationFailure;
    ULONG initialWlfwFailure;
    ULONG retryResetStatus;
    ULONG initialExecEnv;
    ULONG bootRecoveryStatus;
} NCM865_OPEN_METRICS;
C_ASSERT(sizeof(NCM865_OPEN_METRICS) == 92);

// One persistent WDI open session. The worker holds its own rundown
// acquisition (released by its completion callback), so NcmPnp waits for the
// running service before NcmFree may destroy the adapter. On surprise removal
// the worker exits by itself and the session memory is intentionally leaked
// (small, scalars plus evidence buffers) instead of freeing objects the
// exiting worker may still reference.
typedef struct NcmOpenSession {
    NcmBootResources *boot;
    HANDLE metricsKey;
    NcmIpcrDiagnosticWorker *worker;
    NcmWdiBssSink *sink;
    NcmProbeDump *dump;
    NcmQmiWireEvidence *wire;
} NcmOpenSession;

typedef struct {
    NDIS_HANDLE handle;
    NDIS_WDI_OPEN_ADAPTER_COMPLETE_HANDLER openComplete;
    NDIS_WDI_CLOSE_ADAPTER_COMPLETE_HANDLER closeComplete;
    EX_RUNDOWN_REF hardwareAccess;
    volatile LONG removed;
    volatile LONG stopRequested;
    KEVENT stationTxReady;
    volatile LONG probePending;
    volatile LONG firstUnsupportedOid;
    volatile LONG capabilitiesCalls;
    volatile LONG capabilitiesStatus;
    volatile LONG talInitStatus;
    volatile LONG talApiRevision;
    volatile LONG talStartCalls;
    volatile LONG adapterConfigStatus;
    volatile LONG unsupportedConfigTlv;
    volatile LONG resetOidCalls;
    volatile LONG resetOidStatus;
    volatile LONG resetRequestType;
    volatile LONG resetUnsupportedTlv;
    volatile LONG resetCompletionCalls;
    volatile LONG resetCompletionStatus;
    NcmOpenSession *volatile session;
    KSPIN_LOCK portLock;
    BOOLEAN portClosing;
    BOOLEAN portActive;
    BOOLEAN portTaskPending;
    BOOLEAN portResetDefaultMib;
    NcmStationTask portTask;
    WDI_MESSAGE_HEADER portTaskHeader;
    UCHAR portTaskMac[6];
    NcmStationAttempt stationAttempt;
    BOOLEAN stationAssocReported;
    volatile LONG stationRxFilter;
    volatile LONG stationEapolExempt;
    NcmWdiMulticastList stationMulticast;
    BOOLEAN stationStatisticsActive;
    UCHAR stationStatisticsPeer[6];
    NcmWdiMacStatistics stationStatistics;
    PNDIS_OID_REQUEST stationKeyRequest;
    TAL_TXRX_HANDLE tal;
    UCHAR mac[6]; /* per-boot locally administered; never persisted */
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
/* NcmTalInitialize/NcmTalDeinitialize come from ../tal.h with the exact WDI
 * handler signatures; no local declaration is needed.
 */
static MINIPORT_WDI_ADAPTER_HANG_DIAGNOSE NcmHangDiagnose;
static NDIS_IO_WORKITEM_FUNCTION NcmProbe;
static NDIS_IO_WORKITEM_FUNCTION NcmCloseWorkItem;
static VOID NcmSessionWorkerCompleted(PVOID context);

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

static BOOLEAN NcmFindRddmAssert(const NcmRddmEvidence *rddm, NcmRddmAssert *found)
{
    return !NcmRddmFindAssert(rddm->q6, min(rddm->q6Bytes, (ULONG)sizeof(rddm->q6)), found) ||
           !NcmRddmFindAssert(rddm->trace, min(rddm->traceBytes, (ULONG)sizeof(rddm->trace)), found);
}

// Remove all target-origin byte arrays before evidence is persisted. They may
// contain SSIDs, MAC addresses or other identifiers even in debug/RDDM data.
static VOID NcmRedactProbeEvidence(NcmQmiWireEvidence *wire, NcmRddmEvidence *rddm)
{
    NcmRddmAssert found;
    if (NcmFindRddmAssert(rddm, &found)) {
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
    NcmWdiBssSink *sink = NULL;
    LARGE_INTEGER interval;
    ULONG pass;
    BOOLEAN joined = TRUE;
    RtlZeroMemory(dump, sizeof(*dump));
    RtlZeroMemory(rddm, sizeof(*rddm));
    RtlZeroMemory(wire, sizeof(*wire));
    dump->final[NcmProbeFinalResetStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
    status = NcmBootResourcesCreate(adapter->handle, &adapter->removed, &resources);
    if (status == STATUS_SUCCESS) {
        // Scratch exists only while the indication may run; the worker is
        // joined before this function returns, so the frame never outlives it.
        sink = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*sink), 'sWpN');
        if (sink) {
            RtlZeroMemory(sink, sizeof(*sink));
            sink->scratch = ExAllocatePool2(POOL_FLAG_NON_PAGED, 2048, 'bWpN');
            sink->scratchBytes = sink->scratch ? 2048 : 0;
        }
        status = sink && sink->scratch
            ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
        if (status == STATUS_SUCCESS)
            status = NcmBootResourcesBringupQmi(resources, pdo, owner,
                                                 &adapter->stopRequested, dump, rddm, wire,
                                                 FALSE);
        dump->final[NcmProbeFinalResetStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
        if (status == STATUS_SUCCESS)
            status = NcmBootResourcesProbeWmi(resources, &adapter->stopRequested,
                                               dump, wire, FALSE);
        if (status == STATUS_SUCCESS) {
            // NcmOpen transferred the open-task rundown to this work item and
            // NcmClose is not implemented yet, so adapter->handle stays valid
            // while this work item runs. Port 0 is the only NDIS port this
            // miniport exposes; WDI port 0 is the station port created by
            // NDIS. Any indication failure is diagnostic evidence, not a
            // reason to stop the service.
            sink->adapter = adapter->handle;
            sink->ndisPort = 0;
            sink->wdiPort = 0;
            status = NcmIpcrWorkerStart(resources, &adapter->stopRequested,
                                         dump, wire, NcmWdiIndicateBeaconSink,
                                         sink, NULL, NULL, NULL, &worker);
        }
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
    if (stats)
        stats->bssIndicated = sink ? sink->indicated : 0;
    if (sink) {
        if (sink->scratch)
            ExFreePoolWithTag(sink->scratch, 'bWpN');
        ExFreePoolWithTag(sink, 'sWpN');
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

static BOOLEAN NcmRunRequestedBootProbe(HANDLE key, NcmAdapter *adapter,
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
        return FALSE;
    if (!NT_SUCCESS(ZwDeleteValueKey(key, &request)) || !NT_SUCCESS(ZwFlushKey(key)))
        return FALSE;

    NcmWriteBootProbe(key, adapter, pdo,
                      *(UNALIGNED ULONG *)input.value.Data == 2
                          ? 0xFFFFFFFE : 0xFFFFFFFF);
    return TRUE;
}

// Released by the worker thread as its final resource access, before it
// signals resourcesReleased; NcmPnp therefore also waits for it.
static VOID NcmSessionWorkerCompleted(PVOID context)
{
    ExReleaseRundownProtection(&((NcmAdapter *)context)->hardwareAccess);
}

// Destroy a session that never reached the published state (open failed).
// Worker rundown (if any) has been released; DMA is only freed after a
// confirmed reset or host-owned proof.
static NTSTATUS NcmSessionDiscard(NcmOpenSession *session)
{
    NTSTATUS status = STATUS_SUCCESS;
    if (session->worker) {
        NTSTATUS workerStatus = STATUS_DEVICE_NOT_READY;
        status = NcmIpcrWorkerStopAndJoin(&session->worker, &workerStatus, NULL);
        if (status != STATUS_SUCCESS)
            return status;
    }
    if (session->boot) {
        status = NcmBootResourcesReleaseHostOwned(&session->boot);
        if (status != STATUS_SUCCESS)
            status = NcmBootResourcesShutdown(&session->boot, 1);
    }
    if (session->sink) {
        if (session->sink->scratch)
            ExFreePoolWithTag(session->sink->scratch, 'bWpN');
        ExFreePoolWithTag(session->sink, 'sWpN');
    }
    if (session->dump)
        ExFreePoolWithTag(session->dump, 'dBpN');
    if (session->wire)
        ExFreePoolWithTag(session->wire, 'wBpN');
    if (session->metricsKey)
        ZwClose(session->metricsKey);
    ExFreePoolWithTag(session, 'eSpN');
    return status;
}

// Start the persistent service on a healthy endpoint. On success the session
// is published on the adapter and the worker keeps servicing IPCR/CE2 until
// NcmClose joins it. QMI/WMI readiness here is still not full WDI readiness:
// the TAL data path is not implemented, so the adapter remains diagnostic.
static BOOLEAN NcmOpenStartSession(NcmAdapter *adapter, PDEVICE_OBJECT pdo,
                                    NDIS_STATUS *openStatus, NCM865_OPEN_METRICS *metrics)
{
    NcmOpenSession *session;
    NcmRddmEvidence *rddm = NULL;
    HANDLE metricsKey;
    NTSTATUS status;
    metrics->stage = 1; // Allocation
    *openStatus = NDIS_STATUS_FAILURE;
    if (InterlockedCompareExchangePointer(&adapter->session, NULL, NULL))
        return FALSE;
    session = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*session), 'eSpN');
    if (!session) {
        *openStatus = NDIS_STATUS_RESOURCES;
        return FALSE;
    }
    RtlZeroMemory(session, sizeof(*session));
    if (NT_SUCCESS(IoOpenDeviceRegistryKey(pdo, PLUGPLAY_REGKEY_DEVICE,
                                           KEY_SET_VALUE, &metricsKey)))
        session->metricsKey = metricsKey;
    session->sink = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*session->sink), 'sWpN');
    session->dump = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*session->dump), 'dBpN');
    session->wire = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*session->wire), 'wBpN');
    rddm = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*rddm), 'rBpN');
    if (session->sink) {
        RtlZeroMemory(session->sink, sizeof(*session->sink));
        session->sink->scratch = ExAllocatePool2(POOL_FLAG_NON_PAGED, 2048, 'bWpN');
        session->sink->scratchBytes = session->sink->scratch ? 2048 : 0;
    }
    if (!session->sink || !session->sink->scratch || !session->dump ||
        !session->wire || !rddm) {
        *openStatus = NDIS_STATUS_RESOURCES;
        if (rddm)
            ExFreePoolWithTag(rddm, 'rBpN');
        metrics->discardStatus = (ULONG)NcmSessionDiscard(session);
        return FALSE;
    }
    metrics->stage = 2; // Map hardware resources
    status = NcmBootResourcesCreate(adapter->handle, &adapter->removed,
                                    &session->boot);
    if (status == STATUS_SUCCESS) {
        NcmRddmAssert found;
        metrics->stage = 3; // MHI/QMI boot
        session->dump->mhi[NcmMhiProbeStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
        session->dump->command[NcmCommandStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
        session->dump->ipcr[NcmIpcrStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
        rddm->status = (ULONG)STATUS_DEVICE_NOT_READY;
        status = NcmBootResourcesBringupQmi(session->boot, pdo, owner,
                                              &adapter->stopRequested,
                                              session->dump, rddm, session->wire,
                                              FALSE);
        if (!session->dump->ipcr[NcmIpcrMemReady] &&
            !InterlockedCompareExchange(&adapter->stopRequested, 0, 0) &&
            !InterlockedCompareExchange(&adapter->removed, 0, 0) &&
            ((status == STATUS_IO_DEVICE_ERROR && rddm->status == STATUS_SUCCESS &&
              session->dump->ipcr[NcmIpcrQmiSent] == 4 &&
              session->dump->ipcr[NcmIpcrQmiReceived] == 3) ||
             (status == STATUS_INSUFFICIENT_RESOURCES &&
              session->dump->ipcr[NcmIpcrMemAllocStatus] == (ULONG)status))) {
            NTSTATUS reset = NcmBootResourcesShutdown(&session->boot, 1);
            metrics->initialWlfwFailure = (ULONG)status;
            metrics->retryResetStatus = (ULONG)reset;
            if (reset == STATUS_SUCCESS) {
                status = NcmBootResourcesCreate(adapter->handle, &adapter->removed,
                                                &session->boot);
                if (status == STATUS_SUCCESS)
                    status = NcmBootResourcesBringupQmi(session->boot, pdo, owner,
                                                        &adapter->stopRequested,
                                                        session->dump, rddm,
                                                        session->wire, TRUE);
            }
        }
        metrics->mhiStatus = session->dump->mhi[NcmMhiProbeStatus];
        metrics->commandStatus = session->dump->command[NcmCommandStatus];
        metrics->ipcrStatus = session->dump->ipcr[NcmIpcrStatus];
        metrics->qmiStep = session->dump->ipcr[NcmIpcrQmiStep];
        metrics->qmiReceived = session->dump->ipcr[NcmIpcrQmiReceived];
        metrics->rddmStatus = rddm->status;
        metrics->qmiSent = session->dump->ipcr[NcmIpcrQmiSent];
        metrics->memReady = session->dump->ipcr[NcmIpcrMemReady];
        metrics->memAllocStatus = session->dump->ipcr[NcmIpcrMemAllocStatus];
        if (session->boot)
            NcmBootResourcesWlfwFailure(session->boot, &metrics->memFailedRegion,
                                        &metrics->memAllocationFailure);
        if (rddm->status == STATUS_SUCCESS && NcmFindRddmAssert(rddm, &found)) {
            metrics->assertFound = 1;
            metrics->assertFunction = found.function;
            metrics->assertCaller = found.caller;
            metrics->assertLine = found.line;
        }
    }
    // The worker never reads rddm; free it right after bring-up.
    RtlSecureZeroMemory(rddm, sizeof(*rddm));
    ExFreePoolWithTag(rddm, 'rBpN');
    rddm = NULL;
    if (status == STATUS_SUCCESS) {
        metrics->stage = 4; // CE/WMI/HTT setup
        status = NcmBootResourcesProbeWmi(session->boot, &adapter->stopRequested,
                                            session->dump, session->wire, TRUE);
    }
    if (status == STATUS_SUCCESS) {
        metrics->stage = 5; // Worker startup
        // A WDI station port must exist before we can indicate BSS entries.
        session->sink->adapter = adapter->handle;
        session->sink->ndisPort = 0;
        session->sink->wdiPort = WDI_PORT_ID_ADAPTER;
        // Rundown is acquired before the worker can produce indications and
        // released by its completion callback on every exit path.
        if (!ExAcquireRundownProtection(&adapter->hardwareAccess))
            status = STATUS_DEVICE_REMOVED;
    }
    if (status == STATUS_SUCCESS) {
        status = NcmIpcrWorkerStart(session->boot, &adapter->stopRequested,
                                     session->dump, session->wire,
                                     NcmWdiIndicateBeaconSink, session->sink,
                                     NcmSessionWorkerCompleted, adapter,
                                     &adapter->stationTxReady,
                                     &session->worker);
        if (!NT_SUCCESS(status))
            ExReleaseRundownProtection(&adapter->hardwareAccess);
    }
    if (status != STATUS_SUCCESS) {
        *openStatus = NT_SUCCESS(status) ? NDIS_STATUS_FAILURE : (NDIS_STATUS)status;
        metrics->discardStatus = (ULONG)NcmSessionDiscard(session);
        return FALSE;
    }
    // Publish before completing the open: NcmClose may run immediately after
    // the completion callback returns.
    metrics->stage = 6; // Publish the session
    {
        KIRQL irql;
        PVOID previous;
        KeAcquireSpinLock(&adapter->portLock, &irql);
        previous = InterlockedCompareExchangePointer(&adapter->session, session, NULL);
        if (!previous) {
            adapter->portClosing = FALSE;
            adapter->portActive = FALSE;
            adapter->portTaskPending = FALSE;
        }
        KeReleaseSpinLock(&adapter->portLock, irql);
        if (previous) {
            metrics->discardStatus = (ULONG)NcmSessionDiscard(session);
            *openStatus = NDIS_STATUS_FAILURE;
            return FALSE;
        }
    }
    *openStatus = NDIS_STATUS_SUCCESS;
    return TRUE;
}

// Synchronized WDI close: join the service worker, then release DMA only
// after a confirmed reset (or host-owned proof). Failure retains the
// device-owned allocations per the hardware rules.
static NTSTATUS NcmCloseSession(NcmAdapter *adapter, BOOLEAN systemShutdown)
{
    NcmOpenSession *session;
    KIRQL irql;
    NTSTATUS status;
    KeAcquireSpinLock(&adapter->portLock, &irql);
    adapter->portClosing = TRUE;
    session = InterlockedExchangePointer(&adapter->session, NULL);
    KeReleaseSpinLock(&adapter->portLock, irql);
    if (!session)
        return STATUS_SUCCESS;
    {
        NCM865_CLOSE_METRICS closeMetrics;
        NCM865_CLOSE_RECORD closeRecord = {0};
        LARGE_INTEGER now;
        NTSTATUS workerStatus = STATUS_DEVICE_NOT_READY;
        NTSTATUS join = STATUS_SUCCESS, release;
        NcmIpcrWorkerStats stats = {0};
        KeQuerySystemTime(&now);
        closeRecord.startedUtc = (ULONGLONG)now.QuadPart;
        closeRecord.revision = 1;
        closeRecord.systemShutdown = systemShutdown;
        NcmRecordClose(session->metricsKey, &closeRecord, NcmCloseStarted, STATUS_PENDING);
        if (session->worker)
            join = NcmIpcrWorkerStopAndJoinTimed(&session->worker, &workerStatus, &stats,
                                                systemShutdown ? 3000 : 0);
        release = STATUS_DEVICE_NOT_READY;
        if (join == STATUS_SUCCESS) {
            release = NcmBootResourcesReleaseHostOwned(&session->boot);
            if (release != STATUS_SUCCESS) {
                NcmRecordClose(session->metricsKey, &closeRecord, NcmCloseResetStarted, STATUS_PENDING);
                release = NcmBootResourcesShutdown(&session->boot, 1);
                NcmRecordClose(session->metricsKey, &closeRecord, NcmCloseResetFinished, release);
            } else {
                NcmRecordClose(session->metricsKey, &closeRecord, NcmCloseHostOwned, release);
            }
        } else {
            NcmRecordClose(session->metricsKey, &closeRecord, NcmCloseJoinFailed, join);
        }
        status = join == STATUS_SUCCESS ? release : join;
        RtlZeroMemory(&closeMetrics, sizeof(closeMetrics));
        closeMetrics.workerStatus = (ULONG)workerStatus;
        closeMetrics.joinStatus = (ULONG)join;
        closeMetrics.releaseStatus = (ULONG)release;
        closeMetrics.stats = stats;
        if (session->metricsKey) {
            HANDLE key = session->metricsKey;
            UNICODE_STRING name = RTL_CONSTANT_STRING(L"Ncm865CloseMetrics");
            UNICODE_STRING oidName = RTL_CONSTANT_STRING(L"Ncm865OidMetrics");
            ULONG oidMetrics[] = {
                5,
                (ULONG)InterlockedCompareExchange(&adapter->capabilitiesCalls, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->capabilitiesStatus, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->firstUnsupportedOid, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->talInitStatus, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->talApiRevision, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->talStartCalls, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->adapterConfigStatus, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->unsupportedConfigTlv, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->resetOidCalls, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->resetOidStatus, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->resetRequestType, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->resetUnsupportedTlv, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->resetCompletionCalls, 0, 0),
                (ULONG)InterlockedCompareExchange(&adapter->resetCompletionStatus, 0, 0)
            };
            ZwSetValueKey(key, &name, 0, REG_BINARY, &closeMetrics, sizeof(closeMetrics));
            ZwSetValueKey(key, &oidName, 0, REG_BINARY, oidMetrics, sizeof(oidMetrics));
        }
    }
    if (status != STATUS_SUCCESS) {
        // Keep the owner reachable for a subsequent close attempt.
        InterlockedCompareExchangePointer(&adapter->session, session, NULL);
        return status;
    }
    if (session->sink) {
        if (session->sink->scratch)
            ExFreePoolWithTag(session->sink->scratch, 'bWpN');
        ExFreePoolWithTag(session->sink, 'sWpN');
    }
    if (session->dump)
        ExFreePoolWithTag(session->dump, 'dBpN');
    if (session->wire)
        ExFreePoolWithTag(session->wire, 'wBpN');
    if (session->metricsKey)
        ZwClose(session->metricsKey);
    ExFreePoolWithTag(session, 'eSpN');
    return STATUS_SUCCESS;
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
    KeInitializeSpinLock(&adapter->portLock);
    KeInitializeEvent(&adapter->stationTxReady, SynchronizationEvent, FALSE);
    adapter->handle = handle;
    adapter->talInitStatus = (LONG)STATUS_DEVICE_NOT_READY;
    adapter->adapterConfigStatus = (LONG)STATUS_DEVICE_NOT_READY;
    adapter->openComplete = wdi->OpenAdapterCompleteHandler;
    adapter->closeComplete = wdi->CloseAdapterCompleteHandler;
    ExInitializeRundownProtection(&adapter->hardwareAccess);
    {
        /* Locally administered unicast MAC, unique per boot. It is not the
         * device's burned-in address and is never persisted to the registry.
         */
        ULONGLONG seed = KeQueryInterruptTime() ^ KeQueryPerformanceCounter(NULL).QuadPart;
        adapter->mac[0] = 0x02; /* LAA, unicast */
        for (ULONG i = 1; i < RTL_NUMBER_OF(adapter->mac); ++i) {
            seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
            adapter->mac[i] = (UCHAR)(seed >> 33);
        }
    }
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
    BOOLEAN diagnosticRan = FALSE;
    BOOLEAN persistentOpened = FALSE;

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
                diagnosticRan = NcmRunRequestedBootProbe(key, adapter, pdo);
            }
            ZwClose(key);
        }
        if (!diagnosticRan && status == NDIS_STATUS_SUCCESS &&
            state.majorVersion == 2 && pdo &&
            (state.executionEnvironment == 0 || state.executionEnvironment == 2) &&
            !InterlockedCompareExchange(&adapter->removed, 0, 0) &&
            !InterlockedCompareExchange(&adapter->stopRequested, 0, 0)) {
            NCM865_OPEN_METRICS metrics = {0};
            metrics.revision = 6;
            metrics.mhiStatus = metrics.commandStatus = metrics.ipcrStatus =
                metrics.rddmStatus = metrics.discardStatus = (ULONG)STATUS_DEVICE_NOT_READY;
            metrics.initialExecEnv = state.executionEnvironment;
            metrics.bootRecoveryStatus = (ULONG)STATUS_DEVICE_NOT_READY;
            if (state.executionEnvironment == 2) {
                NcmBootResources *recovery = NULL;
                // This temporary owner has mapped registers only. Establish
                // PBL and quiescent MHI before publishing new DMA.
                status = (NDIS_STATUS)NcmBootResourcesCreate(handle, &adapter->removed,
                                                            &recovery);
                if (status == NDIS_STATUS_SUCCESS) {
                    if (InterlockedCompareExchange(&adapter->stopRequested, 0, 0) ||
                        InterlockedCompareExchangePointer(&adapter->session, NULL, NULL)) {
                        status = NDIS_STATUS_INVALID_STATE;
                    } else {
                        status = (NDIS_STATUS)NcmBootResourcesShutdown(&recovery, 1);
                    }
                }
                if (recovery)
                    (void)NcmBootResourcesReleaseHostOwned(&recovery);
                metrics.bootRecoveryStatus = (ULONG)status;
            }
            if (status == NDIS_STATUS_SUCCESS) {
                if (InterlockedCompareExchange(&adapter->stopRequested, 0, 0) ||
                    InterlockedCompareExchange(&adapter->removed, 0, 0))
                    status = NDIS_STATUS_ADAPTER_REMOVED;
                else
                    persistentOpened = NcmOpenStartSession(adapter, pdo, &status, &metrics);
            }
            metrics.status = (ULONG)status;
            if (NT_SUCCESS(IoOpenDeviceRegistryKey(pdo, PLUGPLAY_REGKEY_DEVICE,
                                                   KEY_SET_VALUE, &key))) {
                UNICODE_STRING name = RTL_CONSTANT_STRING(L"Ncm865OpenMetrics");
                ZwSetValueKey(key, &name, 0, REG_BINARY, &metrics, sizeof(metrics));
                ZwClose(key);
            }
        }
releaseHardware:
        InterlockedExchange(&adapter->probePending, 0);
        ExReleaseRundownProtection(&adapter->hardwareAccess);
    }
    if (persistentOpened) {
        DbgPrintEx(DPFLTR_IHVNETWORK_ID, DPFLTR_INFO_LEVEL,
                   "NCM865: persistent service started; WDI data path pending\n");
        NdisFreeIoWorkItem(workItem);
        complete(handle, NDIS_STATUS_SUCCESS);
        return;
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

VOID
NcmCloseWorkItem(PVOID context, NDIS_HANDLE workItem)
{
    NcmAdapter *adapter = context;
    NDIS_HANDLE handle = adapter->handle;
    NDIS_WDI_CLOSE_ADAPTER_COMPLETE_HANDLER complete = adapter->closeComplete;
    NTSTATUS status = NcmCloseSession(adapter, FALSE);
    NdisFreeIoWorkItem(workItem);
    complete(handle, status == STATUS_SUCCESS
        ? NDIS_STATUS_SUCCESS : (NT_SUCCESS(status) ? NDIS_STATUS_FAILURE : (NDIS_STATUS)status));
}

NDIS_STATUS
NcmClose(NDIS_HANDLE context)
{
    NcmAdapter *adapter = context;
    NDIS_HANDLE workItem;
    if (KeGetCurrentIrql() != PASSIVE_LEVEL)
        return NDIS_STATUS_INVALID_STATE;
    workItem = NdisAllocateIoWorkItem(adapter->handle);
    if (!workItem)
        return NDIS_STATUS_RESOURCES;
    NdisQueueIoWorkItem(workItem, NcmCloseWorkItem, adapter);
    return NDIS_STATUS_SUCCESS;
}

static MINIPORT_SHUTDOWN NcmSystemShutdown;

_Use_decl_annotations_
static VOID NcmSystemShutdown(NDIS_HANDLE context, NDIS_SHUTDOWN_ACTION action)
{
    if (action == NdisShutdownPowerOff && KeGetCurrentIrql() == PASSIVE_LEVEL)
        (void)NcmCloseSession(context, TRUE);
}

enum {
    NcmWdiTlvCreatePort = 0x28,
    NcmWdiTlvPortAttributes = 0x29,
    NcmWdiTlvDeletePort = 0x2a,
    NcmWdiTlvCreatePortMac = 0xd9
};

static VOID NcmWriteStationAttempt(HANDLE key, const NcmStationAttempt *attempt)
{
    UNICODE_STRING name = RTL_CONSTANT_STRING(L"Ncm865StationAttempt");
    const ULONG metrics[] = {1, attempt->stage, attempt->dot11Status, attempt->aid != 0,
                            (ULONG)attempt->exchangeStatus, (ULONG)attempt->cleanupStatus};
    if (key)
        ZwSetValueKey(key, &name, 0, REG_BINARY, (PVOID)metrics, sizeof(metrics));
}

static BOOLEAN NcmWdiIndicateAssocResult(NcmAdapter *adapter, WDI_PORT_ID port, const UCHAR bssid[6],
                                         ULONG dot11Status, BOOLEAN duringAuthentication,
                                         const NcmWdiAssocFrames *frames)
{
    NDIS_STATUS_INDICATION indication = {0};
    WDI_MESSAGE_HEADER header = {0};
    UCHAR local[sizeof(header) + NcmWdiAssocResultBytes];
    PUCHAR bytes = local;
    UINT capacity = sizeof(local);
    uint32_t written = NcmWdiAssocResultBytes;
    BOOLEAN succeeded = FALSE;

    if (frames) {
        if (frames->requestBytes > NcmWdiAssocBodyMax || frames->responseBytes > NcmWdiAssocBodyMax ||
            frames->beaconBytes > NcmWdiAssocBodyMax)
            return FALSE;
        capacity += 12 + frames->requestBytes + frames->responseBytes + frames->beaconBytes;
        bytes = NdisAllocateMemoryWithTagPriority(adapter->handle, capacity, 'cmcN', NormalPoolPriority);
        if (!bytes)
            return FALSE;
        if (NcmWdiBuildAssocSuccess(bytes + sizeof(header), capacity - sizeof(header), bssid, frames, &written))
            goto cleanup;
    } else if (NcmWdiBuildAssocResult(bytes + sizeof(header), NcmWdiAssocResultBytes, bssid,
                                     dot11Status, duringAuthentication)) {
        return FALSE;
    }
    header.PortId = port;
    RtlCopyMemory(bytes, &header, sizeof(header));
    indication.Header.Type = NDIS_OBJECT_TYPE_STATUS_INDICATION;
    indication.Header.Revision = NDIS_STATUS_INDICATION_REVISION_1;
    indication.Header.Size = NDIS_SIZEOF_STATUS_INDICATION_REVISION_1;
    indication.SourceHandle = adapter->handle;
    indication.PortNumber = NDIS_DEFAULT_PORT_NUMBER;
    indication.StatusCode = NDIS_STATUS_WDI_INDICATION_ASSOCIATION_RESULT;
    indication.StatusBuffer = bytes;
    indication.StatusBufferSize = written + sizeof(header);
    NdisMIndicateStatusEx(adapter->handle, &indication);
    succeeded = TRUE;
cleanup:
    RtlSecureZeroMemory(bytes, capacity);
    if (bytes != local)
        NdisFreeMemory(bytes, capacity, 0);
    return succeeded;
}

static VOID NcmWdiStationComplete(PVOID context, NTSTATUS status)
{
    NcmAdapter *adapter = context;
    NDIS_STATUS_INDICATION indication = {0};
    UCHAR bytes[sizeof(WDI_MESSAGE_HEADER) + 12] = {0};
    WDI_MESSAGE_HEADER header;
    KIRQL irql;
    NcmStationTask task;
    NcmStationAttempt attempt = {0};
    UCHAR bssid[6] = {0};
    HANDLE metricsKey = NULL;
    ULONG size = sizeof(header);

    KeAcquireSpinLock(&adapter->portLock, &irql);
    task = adapter->portTask;
    header = adapter->portTaskHeader;
    if (adapter->portClosing || !adapter->session)
        status = STATUS_CANCELLED;
    if (task == NcmStationConnect) {
        attempt = adapter->stationAttempt;
        RtlCopyMemory(bssid, adapter->portTaskMac, sizeof(bssid));
        RtlSecureZeroMemory(adapter->portTaskMac, sizeof(adapter->portTaskMac));
        if (adapter->session && !adapter->portClosing)
            metricsKey = adapter->session->metricsKey;
    }
    if (status == STATUS_SUCCESS &&
        (task == NcmStationCreate || task == NcmStationDelete)) {
        adapter->portActive = task == NcmStationCreate;
        adapter->session->sink->wdiPort = adapter->portActive ? 0 : WDI_PORT_ID_ADAPTER;
        if (task == NcmStationCreate) {
            bytes[sizeof(header)] = NcmWdiTlvPortAttributes;
            bytes[sizeof(header) + 2] = 8;
            RtlCopyMemory(bytes + sizeof(header) + 4, adapter->portTaskMac,
                          sizeof(adapter->portTaskMac));
            size = sizeof(bytes);
        }
    }
    if (status == STATUS_SUCCESS && (task == NcmStationReset || task == NcmStationDelete)) {
        RtlZeroMemory(&adapter->stationMulticast, sizeof(adapter->stationMulticast));
        if (task == NcmStationDelete || adapter->portResetDefaultMib) {
            InterlockedExchange(&adapter->stationRxFilter, 0);
            InterlockedExchange(&adapter->stationEapolExempt, 0);
        }
    }
    adapter->portResetDefaultMib = FALSE;
    adapter->portTaskPending = FALSE;
    KeReleaseSpinLock(&adapter->portLock, irql);
    header.Status = status == STATUS_CANCELLED ? NDIS_STATUS_REQUEST_ABORTED
                                                : (NDIS_STATUS)status;
    RtlCopyMemory(bytes, &header, sizeof(header));
    indication.Header.Type = NDIS_OBJECT_TYPE_STATUS_INDICATION;
    indication.Header.Revision = NDIS_STATUS_INDICATION_REVISION_1;
    indication.Header.Size = NDIS_SIZEOF_STATUS_INDICATION_REVISION_1;
    indication.SourceHandle = adapter->handle;
    indication.PortNumber = NDIS_DEFAULT_PORT_NUMBER;
    if (task == NcmStationCreate)
        indication.StatusCode = NDIS_STATUS_WDI_INDICATION_CREATE_PORT_COMPLETE;
    else if (task == NcmStationDelete)
        indication.StatusCode = NDIS_STATUS_WDI_INDICATION_DELETE_PORT_COMPLETE;
    else if (task == NcmStationReset) {
        InterlockedExchange(&adapter->resetCompletionStatus, (LONG)header.Status);
        InterlockedIncrement(&adapter->resetCompletionCalls);
        indication.StatusCode = NDIS_STATUS_WDI_INDICATION_DOT11_RESET_COMPLETE;
    }
    else if (task == NcmStationConnect) {
        if (status != STATUS_CANCELLED && (attempt.stage == 4 || attempt.stage == 5) &&
            attempt.dot11Status && attempt.dot11Status <= 0xffff)
            (void)NcmWdiIndicateAssocResult(adapter, header.PortId, bssid, attempt.dot11Status,
                                            attempt.stage == 4, NULL);
        RtlSecureZeroMemory(bssid, sizeof(bssid));
        indication.StatusCode = NDIS_STATUS_WDI_INDICATION_CONNECT_COMPLETE;
        NcmTraceWdi(NcmTraceConnectComplete, header.Status, attempt.stage);
        NcmWriteStationAttempt(metricsKey, &attempt);
    }
    else if (task == NcmStationDisconnect)
        indication.StatusCode = NDIS_STATUS_WDI_INDICATION_DISCONNECT_COMPLETE;
    else
        indication.StatusCode = NDIS_STATUS_WDI_INDICATION_SCAN_COMPLETE;
    if (task == NcmStationScan)
        NcmTraceWdi(NcmTraceScanIndicated, header.Status, 0);
    indication.StatusBuffer = bytes;
    indication.StatusBufferSize = size;
    NdisMIndicateStatusEx(adapter->handle, &indication);
}

static BOOLEAN NcmWdiStationPeerReady(PVOID context, const UCHAR bssid[6], const NcmWdiAssocFrames *frames)
{
    NcmAdapter *adapter = context;
    KIRQL irql;
    WDI_PORT_ID port;

    KeAcquireSpinLock(&adapter->portLock, &irql);
    if (adapter->portClosing || !adapter->portTaskPending || adapter->portTask != NcmStationConnect ||
        adapter->stationAssocReported) {
        KeReleaseSpinLock(&adapter->portLock, irql);
        return FALSE;
    }
    adapter->stationAssocReported = TRUE;
    port = adapter->portTaskHeader.PortId;
    KeReleaseSpinLock(&adapter->portLock, irql);
    return NcmWdiIndicateAssocResult(adapter, port, bssid, 0, FALSE, frames);
}

static NcmTal *NcmReferenceStationTal(NcmAdapter *adapter, BOOLEAN stopping)
{
    NcmTal *tal;
    KIRQL irql;

    KeAcquireSpinLock(&adapter->portLock, &irql);
    tal = adapter->tal;
    if ((!stopping && adapter->portClosing) || !tal || !ExAcquireRundownProtection(&tal->receiveAccess))
        tal = NULL;
    KeReleaseSpinLock(&adapter->portLock, irql);
    return tal;
}

static NDIS_STATUS NcmWdiStationDatapathStart(PVOID context, const UCHAR bssid[6], const NcmWdiAssocFrames *frames)
{
    NcmAdapter *adapter = context;
    NcmTal *tal = NcmReferenceStationTal(adapter, FALSE);
    NDIS_STATUS status;
    KIRQL irql;
    if (!tal)
        return NDIS_STATUS_ADAPTER_NOT_READY;
    status = NcmTalStartStation(tal, bssid);
    if (status == NDIS_STATUS_SUCCESS && !NcmWdiStationPeerReady(context, bssid, frames)) {
        (void)NcmTalStopStation(tal);
        status = NDIS_STATUS_FAILURE;
    }
    if (status == NDIS_STATUS_SUCCESS) {
        KeAcquireSpinLock(&adapter->portLock, &irql);
        RtlCopyMemory(adapter->stationStatisticsPeer, bssid, sizeof(adapter->stationStatisticsPeer));
        RtlZeroMemory(&adapter->stationStatistics, sizeof(adapter->stationStatistics));
        adapter->stationStatisticsActive = TRUE;
        KeReleaseSpinLock(&adapter->portLock, irql);
    }
    ExReleaseRundownProtection(&tal->receiveAccess);
    return status;
}

static NDIS_STATUS NcmWdiStationDatapathReceive(PVOID context, const UCHAR *frame, ULONG bytes)
{
    NcmAdapter *adapter = context;
    NcmTal *tal;
    NDIS_STATUS status;
    ULONG accepted, filter;

    if (!frame || bytes < 24)
        return NDIS_STATUS_INVALID_PARAMETER;
    accepted = NcmWdiRxDirected | NcmWdiRxNativeData;
    filter = (ULONG)InterlockedCompareExchange(&adapter->stationRxFilter, 0, 0);
    if (frame[1] & 0x40) {
        static const UCHAR broadcast[6] = {255, 255, 255, 255, 255, 255};
        if (RtlCompareMemory(frame + 4, broadcast, sizeof(broadcast)) == sizeof(broadcast))
            accepted = NcmWdiRxBroadcast;
        else if (frame[4] & 1) {
            accepted = NcmWdiRxAllMulticast;
            if ((filter & NcmWdiRxMulticast) && !(filter & NcmWdiRxAllMulticast)) {
                KIRQL irql;
                KeAcquireSpinLock(&adapter->portLock, &irql);
                if (NcmWdiFindMulticast(&adapter->stationMulticast, frame + 4))
                    accepted |= NcmWdiRxMulticast;
                KeReleaseSpinLock(&adapter->portLock, irql);
            }
        }
    } else if (!InterlockedCompareExchange(&adapter->stationEapolExempt, 0, 0)) {
        return NDIS_STATUS_NOT_ACCEPTED;
    }
    if (!(filter & accepted))
        return NDIS_STATUS_NOT_ACCEPTED;
    tal = NcmReferenceStationTal(adapter, FALSE);
    if (!tal)
        return NDIS_STATUS_ADAPTER_NOT_READY;
    if (frame[1] & 0x40)
        status = NcmTalQueueStationReceive(tal, frame, bytes);
    else
        status = NcmTalStationReceive(tal, frame, bytes);
    if (status == NDIS_STATUS_SUCCESS && !(frame[1] & 0x40)) {
        KIRQL irql;
        KeAcquireSpinLock(&adapter->portLock, &irql);
        if (adapter->stationStatisticsActive) {
            ++adapter->stationStatistics.received;
        }
        KeReleaseSpinLock(&adapter->portLock, irql);
    }
    ExReleaseRundownProtection(&tal->receiveAccess);
    return status;
}

static VOID NcmWdiStationDatapathFlushReceive(PVOID context)
{
    NcmAdapter *adapter = context;
    NcmTal *tal = NcmReferenceStationTal(adapter, FALSE);
    ULONG accepted;
    NDIS_STATUS status;
    KIRQL irql;
    if (!tal)
        return;
    status = NcmTalIndicateStationReceive(tal, &accepted);
    NcmTraceWdi(NcmTraceStationRxIndication, (ULONG)status, accepted);
    if (status == NDIS_STATUS_SUCCESS) {
        KeAcquireSpinLock(&adapter->portLock, &irql);
        if (adapter->stationStatisticsActive) {
            adapter->stationStatistics.received += accepted;
            adapter->stationStatistics.decrypted += accepted;
        }
        KeReleaseSpinLock(&adapter->portLock, irql);
    }
    ExReleaseRundownProtection(&tal->receiveAccess);
}

static VOID NcmWdiStationDatapathServiceTx(PVOID context, NcmWmiStationSend send, PVOID sendContext)
{
    NcmTal *tal = NcmReferenceStationTal(context, FALSE);
    if (tal) {
        NcmTalServiceStationTx(tal, send, sendContext);
        ExReleaseRundownProtection(&tal->receiveAccess);
    }
}

static BOOLEAN NcmWdiStationDatapathServiceTxBatch(PVOID context, NcmWmiStationBatchSend send,
                                                    PVOID sendContext)
{
    NcmTal *tal = NcmReferenceStationTal(context, FALSE);
    BOOLEAN handled;
    NcmTalTxQueueAge age;
    if (!tal)
        return FALSE;
    handled = NcmTalServiceStationTxBatch(tal, send, sendContext, &age);
    if (handled)
        NcmTraceWdi(NcmTraceStationTxQueueAge, age.oldestUs, age.newestUs);
    ExReleaseRundownProtection(&tal->receiveAccess);
    return handled;
}

static BOOLEAN NcmWdiStationDatapathReceiveBeacons(PVOID context)
{
    NcmAdapter *adapter = context;
    return (InterlockedCompareExchange(&adapter->stationRxFilter, 0, 0) & NcmWdiRxBroadcastManagement) != 0;
}

static VOID NcmWdiStationDatapathAuthorize(PVOID context)
{
    NcmTal *tal = NcmReferenceStationTal(context, FALSE);
    if (tal) {
        NcmTalAuthorizeStation(tal);
        ExReleaseRundownProtection(&tal->receiveAccess);
    }
}

static NDIS_STATUS NcmWdiStationDatapathStop(PVOID context)
{
    NcmTal *tal = NcmReferenceStationTal(context, TRUE);
    NDIS_STATUS status;
    if (!tal)
        return NDIS_STATUS_ADAPTER_NOT_READY;
    status = NcmTalStopStation(tal);
    NcmTraceWdi(NcmTraceTalTxDescriptors, (ULONG)InterlockedCompareExchange(&tal->stationTxDescRequests, 0, 0),
                 (ULONG)InterlockedCompareExchange(&tal->stationTxDescAccepted, 0, 0));
    NcmTraceWdi(NcmTraceStationTxCompleted, (ULONG)InterlockedCompareExchange(&tal->stationTxSendCompletions, 0, 0), 0);
    NcmTraceWdi(NcmTraceTalTxCallbacks, (ULONG)InterlockedCompareExchange(&tal->txDataSendCalls, 0, 0) +
                (ULONG)InterlockedCompareExchange(&tal->txTalSendCalls, 0, 0),
                 (ULONG)InterlockedCompareExchange(&tal->stationTxLastEtherType, 0, 0));
    ExReleaseRundownProtection(&tal->receiveAccess);
    return status;
}

static VOID NcmWdiStationDatapathRecord(PVOID context, NcmStationStatistic statistic)
{
    NcmAdapter *adapter = context;
    KIRQL irql;
    KeAcquireSpinLock(&adapter->portLock, &irql);
    if (adapter->stationStatisticsActive) {
        if (statistic == NcmStationTxCompleted)
            ++adapter->stationStatistics.transmitted;
        else if (statistic == NcmStationRxReplay)
            ++adapter->stationStatistics.ccmpReplays;
    }
    KeReleaseSpinLock(&adapter->portLock, irql);
}

static VOID NcmWdiStationDisassociated(PVOID context, const UCHAR bssid[6], ULONG reason)
{
    NcmAdapter *adapter = context;
    NDIS_STATUS_INDICATION indication = {0};
    WDI_MESSAGE_HEADER header = {0};
    UCHAR bytes[sizeof(header) + NcmWdiDisassociationBytes];
    KIRQL irql;
    BOOLEAN portActive;

    KeAcquireSpinLock(&adapter->portLock, &irql);
    portActive = adapter->portActive && !adapter->portClosing;
    adapter->stationStatisticsActive = FALSE;
    RtlZeroMemory(adapter->stationStatisticsPeer, sizeof(adapter->stationStatisticsPeer));
    KeReleaseSpinLock(&adapter->portLock, irql);
    if (!portActive || NcmWdiBuildDisassociation(bytes + sizeof(header), NcmWdiDisassociationBytes,
                                                  bssid, reason))
        return;
    RtlCopyMemory(bytes, &header, sizeof(header));
    indication.Header.Type = NDIS_OBJECT_TYPE_STATUS_INDICATION;
    indication.Header.Revision = NDIS_STATUS_INDICATION_REVISION_1;
    indication.Header.Size = NDIS_SIZEOF_STATUS_INDICATION_REVISION_1;
    indication.SourceHandle = adapter->handle;
    indication.PortNumber = NDIS_DEFAULT_PORT_NUMBER;
    indication.StatusCode = NDIS_STATUS_WDI_INDICATION_DISASSOCIATION;
    indication.StatusBuffer = bytes;
    indication.StatusBufferSize = sizeof(bytes);
    NdisMIndicateStatusEx(adapter->handle, &indication);
    RtlSecureZeroMemory(bytes, sizeof(bytes));
}

static const NcmWmiStationDatapath NcmWdiStationDatapath = {
    NcmWdiStationDatapathStart, NcmWdiStationDatapathReceive, NcmWdiStationDatapathFlushReceive,
    NcmWdiStationDatapathReceiveBeacons,
    NcmWdiStationDatapathServiceTx, NcmWdiStationDatapathServiceTxBatch,
    NcmWdiStationDatapathAuthorize, NcmWdiStationDatapathRecord,
    NcmWdiStationDatapathStop, NcmWdiStationDisassociated
};

static NDIS_STATUS NcmWdiQueueStation(NcmAdapter *adapter, NcmStationTask task,
                                      const WDI_MESSAGE_HEADER *header,
                                      const UCHAR *mac, ULONG scanTimeMs, BOOLEAN resetDefaultMib,
                                      const NcmWdiStationTarget *target)
{
    NTSTATUS status;
    KIRQL irql;
    KeAcquireSpinLock(&adapter->portLock, &irql);
    if (adapter->portClosing || !adapter->session || !adapter->session->worker ||
        adapter->portTaskPending ||
        adapter->portActive == (task == NcmStationCreate)) {
        KeReleaseSpinLock(&adapter->portLock, irql);
        return NDIS_STATUS_INVALID_STATE;
    }
    adapter->portTaskPending = TRUE;
    adapter->portResetDefaultMib = resetDefaultMib;
    adapter->portTask = task;
    adapter->portTaskHeader = *header;
    if (mac)
        RtlCopyMemory(adapter->portTaskMac, mac, sizeof(adapter->portTaskMac));
    if (task == NcmStationConnect) {
        adapter->stationAssocReported = FALSE;
        RtlCopyMemory(adapter->portTaskMac, target->bssid, sizeof(adapter->portTaskMac));
        RtlZeroMemory(&adapter->stationAttempt, sizeof(adapter->stationAttempt));
        adapter->stationAttempt.dot11Status = MAXULONG;
        adapter->stationAttempt.exchangeStatus = STATUS_DEVICE_NOT_READY;
        adapter->stationAttempt.cleanupStatus = STATUS_DEVICE_NOT_READY;
    }
    status = NcmIpcrWorkerQueueStation(adapter->session->worker, task, mac,
                                      scanTimeMs, target, &adapter->stationAttempt,
                                      task == NcmStationConnect ? &NcmWdiStationDatapath : NULL,
                                      NcmWdiStationComplete, adapter);
    if (status != STATUS_SUCCESS) {
        adapter->portTaskPending = FALSE;
        adapter->portResetDefaultMib = FALSE;
        if (task == NcmStationConnect)
            RtlSecureZeroMemory(adapter->portTaskMac, sizeof(adapter->portTaskMac));
    }
    KeReleaseSpinLock(&adapter->portLock, irql);
    return (NDIS_STATUS)status;
}

static NDIS_STATUS NcmWdiStationTask(NcmAdapter *adapter, PNDIS_OID_REQUEST request,
                                     BOOLEAN create)
{
    WDI_MESSAGE_HEADER header;
    PUCHAR cursor = request->DATA.METHOD_INFORMATION.InformationBuffer;
    UINT input = request->DATA.METHOD_INFORMATION.InputBufferLength;
    UINT remaining;
    UCHAR mac[6];
    BOOLEAN hasParameters = FALSE, hasMac = FALSE;
    NDIS_STATUS status;

    request->DATA.METHOD_INFORMATION.BytesRead = 0;
    request->DATA.METHOD_INFORMATION.BytesWritten = 0;
    request->DATA.METHOD_INFORMATION.BytesNeeded = 0;
    if (!cursor || input < sizeof(header))
        return NDIS_STATUS_INVALID_LENGTH;
    if (request->DATA.METHOD_INFORMATION.OutputBufferLength < sizeof(header)) {
        request->DATA.METHOD_INFORMATION.BytesNeeded = sizeof(header);
        return NDIS_STATUS_BUFFER_TOO_SHORT;
    }
    RtlCopyMemory(&header, cursor, sizeof(header));
    if (header.PortId != WDI_PORT_ID_ADAPTER)
        return NDIS_STATUS_INVALID_PARAMETER;
    RtlCopyMemory(mac, adapter->mac, sizeof(mac));
    cursor += sizeof(header);
    remaining = input - sizeof(header);
    while (remaining) {
        USHORT type, length;
        if (remaining < 4)
            return NDIS_STATUS_INVALID_LENGTH;
        RtlCopyMemory(&type, cursor, sizeof(type));
        RtlCopyMemory(&length, cursor + sizeof(type), sizeof(length));
        cursor += 4;
        remaining -= 4;
        if (length > remaining)
            return NDIS_STATUS_INVALID_LENGTH;
        if (create && type == NcmWdiTlvCreatePort) {
            USHORT mode;
            ULONG ndisPort;
            if (length != sizeof(mode) + sizeof(ndisPort) || hasParameters)
                return NDIS_STATUS_INVALID_PARAMETER;
            RtlCopyMemory(&mode, cursor, sizeof(mode));
            RtlCopyMemory(&ndisPort, cursor + sizeof(mode), sizeof(ndisPort));
            if (mode != WDI_OPERATION_MODE_STA || ndisPort != NDIS_DEFAULT_PORT_NUMBER)
                return NDIS_STATUS_NOT_SUPPORTED;
            hasParameters = TRUE;
        } else if (create && type == NcmWdiTlvCreatePortMac) {
            static const UCHAR zero[6] = {0};
            if (length != sizeof(mac) || hasMac || (cursor[0] & 1) ||
                RtlCompareMemory(cursor, zero, sizeof(zero)) == sizeof(zero))
                return NDIS_STATUS_INVALID_PARAMETER;
            RtlCopyMemory(mac, cursor, sizeof(mac));
            hasMac = TRUE;
        } else if (!create && type == NcmWdiTlvDeletePort) {
            USHORT port;
            if (length != sizeof(port) || hasParameters)
                return NDIS_STATUS_INVALID_PARAMETER;
            RtlCopyMemory(&port, cursor, sizeof(port));
            if (port != 0)
                return NDIS_STATUS_NOT_SUPPORTED;
            hasParameters = TRUE;
        } else {
            return NDIS_STATUS_NOT_SUPPORTED;
        }
        cursor += length;
        remaining -= length;
    }
    if (!hasParameters)
        return NDIS_STATUS_INVALID_PARAMETER;

    status = NcmWdiQueueStation(adapter, create ? NcmStationCreate : NcmStationDelete,
                                &header, mac, 0, FALSE, NULL);
    if (status != NDIS_STATUS_SUCCESS)
        return status;

    // The WDI task indication can precede this acknowledgement.
    header.Status = NDIS_STATUS_SUCCESS;
    RtlCopyMemory(request->DATA.METHOD_INFORMATION.InformationBuffer, &header,
                  sizeof(header));
    request->DATA.METHOD_INFORMATION.BytesRead = input;
    request->DATA.METHOD_INFORMATION.BytesWritten = sizeof(header);
    return NDIS_STATUS_SUCCESS;
}

static NDIS_STATUS NcmWdiResetTask(NcmAdapter *adapter, PNDIS_OID_REQUEST request)
{
    WDI_MESSAGE_HEADER header;
    PUCHAR buffer = request->DATA.METHOD_INFORMATION.InformationBuffer;
    UINT input = request->DATA.METHOD_INFORMATION.InputBufferLength;
    NcmWdiResetParameters reset;
    uint32_t unknownType;
    int parsed;
    NDIS_STATUS status;

    request->DATA.METHOD_INFORMATION.BytesRead = 0;
    request->DATA.METHOD_INFORMATION.BytesWritten = 0;
    request->DATA.METHOD_INFORMATION.BytesNeeded = 0;
    if (!buffer || input < sizeof(header))
        return NDIS_STATUS_INVALID_LENGTH;
    if (request->DATA.METHOD_INFORMATION.OutputBufferLength < sizeof(header)) {
        request->DATA.METHOD_INFORMATION.BytesNeeded = sizeof(header);
        return NDIS_STATUS_BUFFER_TOO_SHORT;
    }
    RtlCopyMemory(&header, buffer, sizeof(header));
    if (header.PortId != 0)
        return NDIS_STATUS_INVALID_PARAMETER;
    parsed = NcmWdiParseReset(buffer + sizeof(header), input - sizeof(header), &reset, &unknownType);
    if (parsed == NcmWdiResetUnknownTlv) {
        InterlockedExchange(&adapter->resetUnsupportedTlv, (LONG)unknownType);
        return NDIS_STATUS_NOT_SUPPORTED;
    }
    if (parsed == NcmWdiResetTruncated)
        return NDIS_STATUS_INVALID_LENGTH;
    if (parsed)
        return NDIS_STATUS_INVALID_PARAMETER;
    status = NcmWdiQueueStation(adapter, NcmStationReset, &header,
                                reset.hasMac ? reset.mac : NULL, 0, reset.defaultMib, NULL);
    if (status != NDIS_STATUS_SUCCESS)
        return status;
    header.Status = NDIS_STATUS_SUCCESS;
    RtlCopyMemory(buffer, &header, sizeof(header));
    request->DATA.METHOD_INFORMATION.BytesRead = input;
    request->DATA.METHOD_INFORMATION.BytesWritten = sizeof(header);
    return NDIS_STATUS_SUCCESS;
}

static NDIS_STATUS NcmScanReject(NDIS_STATUS status, ULONG detail)
{
    NcmTraceWdi(NcmTraceScanRejected, status, detail);
    return status;
}

static NDIS_STATUS NcmWdiScanTask(NcmAdapter *adapter, PNDIS_OID_REQUEST request)
{
    enum {
        TlvBssid = 2, TlvVendorIe = 5, TlvScanMode = 6,
        TlvDwell = 7, TlvBandChannel = 0x2c, TlvSsid = 0x3b,
        ScanTypePassive = 2, ScanTypeAuto = 3
    };
    static const UCHAR broadcast[6] = {255, 255, 255, 255, 255, 255};
    WDI_MESSAGE_HEADER header;
    PUCHAR cursor = request->DATA.METHOD_INFORMATION.InformationBuffer;
    UINT input = request->DATA.METHOD_INFORMATION.InputBufferLength;
    UINT remaining;
    ULONG timeMs = 0;
    BOOLEAN mode = FALSE, bssid = FALSE;
    NDIS_STATUS status;

    request->DATA.METHOD_INFORMATION.BytesRead = 0;
    request->DATA.METHOD_INFORMATION.BytesWritten = 0;
    request->DATA.METHOD_INFORMATION.BytesNeeded = 0;
    if (!cursor || input < sizeof(header))
        return NcmScanReject(NDIS_STATUS_INVALID_LENGTH, 0);
    if (request->DATA.METHOD_INFORMATION.OutputBufferLength < sizeof(header)) {
        request->DATA.METHOD_INFORMATION.BytesNeeded = sizeof(header);
        return NcmScanReject(NDIS_STATUS_BUFFER_TOO_SHORT, 0);
    }
    RtlCopyMemory(&header, cursor, sizeof(header));
    if (header.PortId != 0)
        return NcmScanReject(NDIS_STATUS_INVALID_PARAMETER, 0);
    cursor += sizeof(header);
    remaining = input - sizeof(header);
    while (remaining) {
        USHORT type, length;
        if (remaining < 4)
            return NcmScanReject(NDIS_STATUS_INVALID_LENGTH, 0);
        RtlCopyMemory(&type, cursor, sizeof(type));
        RtlCopyMemory(&length, cursor + sizeof(type), sizeof(length));
        cursor += 4;
        remaining -= 4;
        if (length > remaining)
            return NcmScanReject(NDIS_STATUS_INVALID_LENGTH, type);
        switch (type) {
        case TlvBssid:
            if (length != sizeof(broadcast) || bssid ||
                RtlCompareMemory(cursor, broadcast, sizeof(broadcast)) != sizeof(broadcast))
                return NcmScanReject(NDIS_STATUS_NOT_SUPPORTED, type);
            bssid = TRUE;
            break;
        case TlvSsid:
            if (length)
                return NcmScanReject(NDIS_STATUS_NOT_SUPPORTED, type);
            break;
        case TlvScanMode: {
            ULONG scanType;
            if (length != 10 || mode)
                return NcmScanReject(NDIS_STATUS_INVALID_PARAMETER, type);
            RtlCopyMemory(&scanType, cursor + 1, sizeof(scanType));
            if (cursor[0] != 1 ||
                (scanType != ScanTypePassive && scanType != ScanTypeAuto))
                return NcmScanReject(NDIS_STATUS_NOT_SUPPORTED, type);
            mode = TRUE;
            break;
        }
        case TlvDwell:
            if (length != 12 || timeMs)
                return NcmScanReject(NDIS_STATUS_INVALID_PARAMETER, type);
            RtlCopyMemory(&timeMs, cursor + 8, sizeof(timeMs));
            if (timeMs < 1800)
                return NcmScanReject(NDIS_STATUS_NOT_SUPPORTED, type);
            break;
        case TlvVendorIe:
        case TlvBandChannel:
            // Passive scans omit probe IEs. WDI permits scanning a superset.
            break;
        default:
            return NcmScanReject(NDIS_STATUS_NOT_SUPPORTED, type);
        }
        cursor += length;
        remaining -= length;
    }
    if (!mode || !bssid || !timeMs)
        return NcmScanReject(NDIS_STATUS_INVALID_PARAMETER, 0);
    status = NcmWdiQueueStation(adapter, NcmStationScan, &header, NULL,
                                min(timeMs, 5000u), FALSE, NULL);
    if (status != NDIS_STATUS_SUCCESS)
        return NcmScanReject(status, 0);
    header.Status = NDIS_STATUS_SUCCESS;
    // The WDK WDI_SCAN_RESULTS schema has no TLVs after the header.
    RtlCopyMemory(request->DATA.METHOD_INFORMATION.InformationBuffer, &header,
                  sizeof(header));
    request->DATA.METHOD_INFORMATION.BytesRead = input;
    request->DATA.METHOD_INFORMATION.BytesWritten = sizeof(header);
    return NDIS_STATUS_SUCCESS;
}

static NDIS_STATUS NcmSetAdapterConfiguration(NcmAdapter *adapter,
                                              PNDIS_OID_REQUEST request)
{
    enum {
        ConfiguredMacAddress = 0x99,
        UnreachableDetectionThreshold = 0xb1,
        P2pGoInternalResetPolicy = 0xb2,
        DisallowedBandList = 0xb6,
        LinkQualityBarMap = 0xd8,
        PldrSupport = 0x11a,
        AdapterNloScanMode = 0x125
    };
    WDI_MESSAGE_HEADER header;
    PUCHAR cursor = request->DATA.METHOD_INFORMATION.InformationBuffer;
    UINT input = request->DATA.METHOD_INFORMATION.InputBufferLength;
    UINT remaining;
    BOOLEAN hasBarMap = FALSE;
    UCHAR mac[sizeof(adapter->mac)];
    request->DATA.METHOD_INFORMATION.BytesRead = 0;
    request->DATA.METHOD_INFORMATION.BytesWritten = 0;
    request->DATA.METHOD_INFORMATION.BytesNeeded = 0;
    if (!cursor || input < sizeof(header))
        return NDIS_STATUS_INVALID_LENGTH;
    if (request->DATA.METHOD_INFORMATION.OutputBufferLength < sizeof(header)) {
        request->DATA.METHOD_INFORMATION.BytesNeeded = sizeof(header);
        return NDIS_STATUS_BUFFER_TOO_SHORT;
    }
    RtlCopyMemory(&header, cursor, sizeof(header));
    if (header.PortId != WDI_PORT_ID_ADAPTER)
        return NDIS_STATUS_INVALID_PARAMETER;
    RtlCopyMemory(mac, adapter->mac, sizeof(mac));
    cursor += sizeof(header);
    remaining = input - sizeof(header);
    while (remaining) {
        USHORT type, length;
        if (remaining < 4)
            return NDIS_STATUS_INVALID_LENGTH;
        RtlCopyMemory(&type, cursor, sizeof(type));
        RtlCopyMemory(&length, cursor + sizeof(type), sizeof(length));
        cursor += 4;
        remaining -= 4;
        if (length > remaining)
            return NDIS_STATUS_INVALID_LENGTH;
        switch (type) {
        case ConfiguredMacAddress: {
            static const UCHAR zero[6] = {0};
            if (length != sizeof(mac) || (cursor[0] & 1))
                return NDIS_STATUS_INVALID_PARAMETER;
            if (RtlCompareMemory(cursor, zero, sizeof(zero)) != sizeof(zero))
                RtlCopyMemory(mac, cursor, sizeof(mac));
            break;
        }
        case LinkQualityBarMap:
            if (hasBarMap || !length || length % 3)
                return NDIS_STATUS_INVALID_PARAMETER;
            // WDI computes the display bars from link quality.
            hasBarMap = TRUE;
            break;
        case PldrSupport:
            if (length != 1)
                return NDIS_STATUS_INVALID_LENGTH;
            break;
        case DisallowedBandList: {
            UINT offset;
            if (!length || length % sizeof(ULONG))
                return NDIS_STATUS_INVALID_LENGTH;
            for (offset = 0; offset < length; offset += sizeof(ULONG)) {
                ULONG band;
                RtlCopyMemory(&band, cursor + offset, sizeof(band));
                if (band == NcmWifiBand24 || band == NcmWifiBand5)
                    return NDIS_STATUS_NOT_SUPPORTED;
            }
            break;
        }
        case UnreachableDetectionThreshold:
            // The current datapath has no connected link to monitor.
            if (length != sizeof(ULONG))
                return NDIS_STATUS_INVALID_LENGTH;
            break;
        case P2pGoInternalResetPolicy:
        case AdapterNloScanMode:
            // This miniport advertises neither P2P GO nor NLO.
            if (length != sizeof(ULONG))
                return NDIS_STATUS_INVALID_LENGTH;
            break;
        default:
            InterlockedExchange(&adapter->unsupportedConfigTlv, (LONG)type);
            return NDIS_STATUS_NOT_SUPPORTED;
        }
        cursor += length;
        remaining -= length;
    }
    if (!hasBarMap)
        return NDIS_STATUS_INVALID_PARAMETER;
    RtlCopyMemory(adapter->mac, mac, sizeof(mac));
    header.Status = NDIS_STATUS_SUCCESS;
    RtlCopyMemory(request->DATA.METHOD_INFORMATION.InformationBuffer, &header,
                  sizeof(header));
    request->DATA.METHOD_INFORMATION.BytesRead = input;
    request->DATA.METHOD_INFORMATION.BytesWritten = sizeof(header);
    return NDIS_STATUS_SUCCESS;
}

static NDIS_STATUS NcmWdiProbeConnect(NcmAdapter *adapter, PNDIS_OID_REQUEST request)
{
    WDI_MESSAGE_HEADER header;
    NcmWdiStationTarget target;
    UCHAR rules[sizeof(((NcmQmiWireEvidence *)0)->postInitEvents[2])];
    ULONG rulesBytes = 0;
    KIRQL irql;
    PUCHAR buffer = request->DATA.METHOD_INFORMATION.InformationBuffer;
    UINT input = request->DATA.METHOD_INFORMATION.InputBufferLength;
    NDIS_STATUS status;
    int selection;

    request->DATA.METHOD_INFORMATION.BytesRead = 0;
    request->DATA.METHOD_INFORMATION.BytesWritten = 0;
    request->DATA.METHOD_INFORMATION.BytesNeeded = 0;
    if (!buffer || input < sizeof(header) || input > NcmWdiMaxCommandBytes) {
        NcmTraceWdi(NcmTraceConnectOid, (ULONG)NDIS_STATUS_INVALID_LENGTH, input);
        return NDIS_STATUS_INVALID_LENGTH;
    }
    if (request->DATA.METHOD_INFORMATION.OutputBufferLength < sizeof(header)) {
        NcmTraceWdi(NcmTraceConnectOid, (ULONG)NDIS_STATUS_BUFFER_TOO_SHORT, 0);
        request->DATA.METHOD_INFORMATION.BytesNeeded = sizeof(header);
        return NDIS_STATUS_BUFFER_TOO_SHORT;
    }
    RtlCopyMemory(&header, buffer, sizeof(header));
    if (header.PortId != 0) {
        NcmTraceWdi(NcmTraceConnectOid, (ULONG)NDIS_STATUS_INVALID_PARAMETER, header.PortId);
        return NDIS_STATUS_INVALID_PARAMETER;
    }
    // Close unpublishes the session under this lock. Consume a copy outside
    // the lock; the worker checks its own rules again before channel setup.
    KeAcquireSpinLock(&adapter->portLock, &irql);
    if (!adapter->portClosing && adapter->session && adapter->session->worker)
        rulesBytes = NcmIpcrWorkerCopyStationRules(adapter->session->worker, rules, sizeof(rules));
    KeReleaseSpinLock(&adapter->portLock, irql);
    selection = NcmWdiSelectPskCcmp(buffer + sizeof(header), input - sizeof(header),
                                    rulesBytes ? rules : NULL, rulesBytes, &target);
    if (selection) {
        NcmTraceWdi(NcmTraceConnectOid, (ULONG)NDIS_STATUS_NOT_SUPPORTED, (ULONG)selection);
        return NDIS_STATUS_NOT_SUPPORTED;
    }
    status = NcmWdiQueueStation(adapter, NcmStationConnect, &header, NULL, 0, FALSE, &target);
    NcmTraceWdi(NcmTraceConnectOid, status, target.frequency);
    RtlSecureZeroMemory(&target, sizeof(target));
    if (status != NDIS_STATUS_SUCCESS)
        return status;
    header.Status = NDIS_STATUS_SUCCESS;
    RtlCopyMemory(buffer, &header, sizeof(header));
    request->DATA.METHOD_INFORMATION.BytesRead = input;
    request->DATA.METHOD_INFORMATION.BytesWritten = sizeof(header);
    return NDIS_STATUS_SUCCESS;
}

static NDIS_STATUS NcmWdiDisconnectTask(NcmAdapter *adapter, PNDIS_OID_REQUEST request)
{
    WDI_MESSAGE_HEADER header;
    UCHAR bssid[6];
    PUCHAR buffer = request->DATA.METHOD_INFORMATION.InformationBuffer;
    ULONG input = request->DATA.METHOD_INFORMATION.InputBufferLength;
    NDIS_STATUS status;

    request->DATA.METHOD_INFORMATION.BytesRead = 0;
    request->DATA.METHOD_INFORMATION.BytesWritten = 0;
    request->DATA.METHOD_INFORMATION.BytesNeeded = 0;
    if (!buffer || input < sizeof(header))
        return NDIS_STATUS_INVALID_LENGTH;
    if (request->DATA.METHOD_INFORMATION.OutputBufferLength < sizeof(header)) {
        request->DATA.METHOD_INFORMATION.BytesNeeded = sizeof(header);
        return NDIS_STATUS_BUFFER_TOO_SHORT;
    }
    RtlCopyMemory(&header, buffer, sizeof(header));
    if (header.PortId != 0 || NcmWdiParseDisconnect(buffer + sizeof(header), input - sizeof(header), bssid))
        return NDIS_STATUS_INVALID_PARAMETER;
    status = NcmWdiQueueStation(adapter, NcmStationDisconnect, &header, bssid, 0, FALSE, NULL);
    RtlSecureZeroMemory(bssid, sizeof(bssid));
    if (status != NDIS_STATUS_SUCCESS)
        return status;
    header.Status = NDIS_STATUS_SUCCESS;
    RtlCopyMemory(buffer, &header, sizeof(header));
    request->DATA.METHOD_INFORMATION.BytesRead = input;
    request->DATA.METHOD_INFORMATION.BytesWritten = sizeof(header);
    return NDIS_STATUS_SUCCESS;
}

static NDIS_STATUS NcmWdiAbortTask(NcmAdapter *adapter, PNDIS_OID_REQUEST request)
{
    enum { CancelTlv = 0x2b, CancelBytes = 10 };
    WDI_MESSAGE_HEADER header;
    PUCHAR buffer = request->DATA.METHOD_INFORMATION.InformationBuffer;
    PUCHAR tlv;
    UINT input = request->DATA.METHOD_INFORMATION.InputBufferLength;
    ULONG oid, transaction;
    USHORT port;
    KIRQL irql;

    request->DATA.METHOD_INFORMATION.BytesRead = 0;
    request->DATA.METHOD_INFORMATION.BytesWritten = 0;
    request->DATA.METHOD_INFORMATION.BytesNeeded = 0;
    if (!buffer || input != sizeof(header) + 4 + CancelBytes)
        return NDIS_STATUS_INVALID_LENGTH;
    if (request->DATA.METHOD_INFORMATION.OutputBufferLength < sizeof(header)) {
        request->DATA.METHOD_INFORMATION.BytesNeeded = sizeof(header);
        return NDIS_STATUS_BUFFER_TOO_SHORT;
    }
    RtlCopyMemory(&header, buffer, sizeof(header));
    tlv = buffer + sizeof(header);
    if (tlv[0] != CancelTlv || tlv[1] || tlv[2] != CancelBytes || tlv[3])
        return NDIS_STATUS_INVALID_PARAMETER;
    RtlCopyMemory(&oid, tlv + 4, sizeof(oid));
    RtlCopyMemory(&transaction, tlv + 8, sizeof(transaction));
    RtlCopyMemory(&port, tlv + 12, sizeof(port));
    if (oid != OID_WDI_TASK_SCAN || header.PortId != port || port != 0)
        return NDIS_STATUS_NOT_SUPPORTED;
    KeAcquireSpinLock(&adapter->portLock, &irql);
    if (adapter->session && !adapter->portClosing && adapter->portTaskPending &&
        adapter->portTask == NcmStationScan &&
        adapter->portTaskHeader.TransactionId == transaction)
        NcmIpcrWorkerAbortScan(adapter->session->worker);
    KeReleaseSpinLock(&adapter->portLock, irql);

    header.Status = NDIS_STATUS_SUCCESS;
    RtlCopyMemory(buffer, &header, sizeof(header));
    request->DATA.METHOD_INFORMATION.BytesRead = input;
    request->DATA.METHOD_INFORMATION.BytesWritten = sizeof(header);
    return NDIS_STATUS_SUCCESS;
}

static NDIS_STATUS NcmWdiSetStationRxPolicy(NcmAdapter *adapter, PNDIS_OID_REQUEST request,
                                            BOOLEAN privacy)
{
    WDI_MESSAGE_HEADER header;
    PUCHAR buffer = request->DATA.METHOD_INFORMATION.InformationBuffer;
    ULONG input = request->DATA.METHOD_INFORMATION.InputBufferLength;
    uint32_t value;
    int parsed;

    request->DATA.METHOD_INFORMATION.BytesRead = 0;
    request->DATA.METHOD_INFORMATION.BytesWritten = 0;
    request->DATA.METHOD_INFORMATION.BytesNeeded = 0;
    if (!buffer || input < sizeof(header))
        return NDIS_STATUS_INVALID_LENGTH;
    if (request->DATA.METHOD_INFORMATION.OutputBufferLength < sizeof(header)) {
        request->DATA.METHOD_INFORMATION.BytesNeeded = sizeof(header);
        return NDIS_STATUS_BUFFER_TOO_SHORT;
    }
    RtlCopyMemory(&header, buffer, sizeof(header));
    if (header.PortId != 0)
        return NDIS_STATUS_INVALID_PARAMETER;
    parsed = privacy ? NcmWdiParseStationPrivacy(buffer + sizeof(header), input - sizeof(header), &value)
                     : NcmWdiParseStationFilter(buffer + sizeof(header), input - sizeof(header), &value);
    if (parsed) {
        NcmTraceWdi(NcmTraceStationRxPolicy, (ULONG)NDIS_STATUS_NOT_SUPPORTED,
                     !privacy && parsed > 0 ? value : input - sizeof(header));
        return NDIS_STATUS_NOT_SUPPORTED;
    }
    InterlockedExchange(privacy ? &adapter->stationEapolExempt : &adapter->stationRxFilter, (LONG)value);
    NcmTraceWdi(NcmTraceStationRxPolicy, NDIS_STATUS_SUCCESS, value);
    header.Status = NDIS_STATUS_SUCCESS;
    RtlCopyMemory(buffer, &header, sizeof(header));
    request->DATA.METHOD_INFORMATION.BytesRead = input;
    request->DATA.METHOD_INFORMATION.BytesWritten = sizeof(header);
    return NDIS_STATUS_SUCCESS;
}

static NDIS_STATUS NcmWdiSetMulticastList(NcmAdapter *adapter, PNDIS_OID_REQUEST request)
{
    WDI_MESSAGE_HEADER header;
    NcmWdiMulticastList list;
    KIRQL irql;
    PUCHAR buffer = request->DATA.METHOD_INFORMATION.InformationBuffer;
    ULONG input = request->DATA.METHOD_INFORMATION.InputBufferLength;

    request->DATA.METHOD_INFORMATION.BytesRead = 0;
    request->DATA.METHOD_INFORMATION.BytesWritten = 0;
    request->DATA.METHOD_INFORMATION.BytesNeeded = 0;
    if (!buffer || input < sizeof(header))
        return NDIS_STATUS_INVALID_LENGTH;
    if (request->DATA.METHOD_INFORMATION.OutputBufferLength < sizeof(header)) {
        request->DATA.METHOD_INFORMATION.BytesNeeded = sizeof(header);
        return NDIS_STATUS_BUFFER_TOO_SHORT;
    }
    RtlCopyMemory(&header, buffer, sizeof(header));
    if (header.PortId != 0)
        return NDIS_STATUS_INVALID_PARAMETER;
    if (NcmWdiParseMulticastList(buffer + sizeof(header), input - sizeof(header), &list))
        return NDIS_STATUS_INVALID_DATA;
    KeAcquireSpinLock(&adapter->portLock, &irql);
    if (adapter->portClosing || !adapter->portActive) {
        KeReleaseSpinLock(&adapter->portLock, irql);
        return NDIS_STATUS_INVALID_STATE;
    }
    adapter->stationMulticast = list;
    KeReleaseSpinLock(&adapter->portLock, irql);
    header.Status = NDIS_STATUS_SUCCESS;
    RtlCopyMemory(buffer, &header, sizeof(header));
    request->DATA.METHOD_INFORMATION.BytesRead = input;
    request->DATA.METHOD_INFORMATION.BytesWritten = sizeof(header);
    return NDIS_STATUS_SUCCESS;
}

static NDIS_STATUS NcmWdiGetStatistics(NcmAdapter *adapter, PNDIS_OID_REQUEST request)
{
    WDI_MESSAGE_HEADER header;
    NcmWdiMacStatistics statistics;
    UCHAR peer[6];
    KIRQL irql;
    BOOLEAN active;
    PUCHAR buffer = request->DATA.METHOD_INFORMATION.InformationBuffer;
    ULONG required, output = request->DATA.METHOD_INFORMATION.OutputBufferLength;

    request->DATA.METHOD_INFORMATION.BytesRead = 0;
    request->DATA.METHOD_INFORMATION.BytesWritten = 0;
    request->DATA.METHOD_INFORMATION.BytesNeeded = 0;
    if (!buffer || request->DATA.METHOD_INFORMATION.InputBufferLength != sizeof(header))
        return NDIS_STATUS_INVALID_LENGTH;
    RtlCopyMemory(&header, buffer, sizeof(header));
    if (header.PortId != 0)
        return NDIS_STATUS_INVALID_PARAMETER;
    KeAcquireSpinLock(&adapter->portLock, &irql);
    active = adapter->stationStatisticsActive && adapter->portActive && !adapter->portClosing;
    if (active) {
        statistics = adapter->stationStatistics;
        RtlCopyMemory(peer, adapter->stationStatisticsPeer, sizeof(peer));
    }
    KeReleaseSpinLock(&adapter->portLock, irql);
    required = sizeof(header) + (active ? NcmWdiMacStatisticsBytes : 0);
    if (output < required) {
        request->DATA.METHOD_INFORMATION.BytesNeeded = required;
        return NDIS_STATUS_BUFFER_TOO_SHORT;
    }
    if (active && NcmWdiBuildMacStatistics(buffer + sizeof(header), output - sizeof(header),
                                             peer, &statistics) < 0)
        return NDIS_STATUS_FAILURE;
    header.Status = NDIS_STATUS_SUCCESS;
    RtlCopyMemory(buffer, &header, sizeof(header));
    request->DATA.METHOD_INFORMATION.BytesRead = sizeof(header);
    request->DATA.METHOD_INFORMATION.BytesWritten = required;
    return NDIS_STATUS_SUCCESS;
}

static VOID NcmWdiCompleteCipherKeys(PVOID context, NTSTATUS status)
{
    NcmAdapter *adapter = context;
    PNDIS_OID_REQUEST request;
    KIRQL irql;
    NDIS_STATUS result;
    KeAcquireSpinLock(&adapter->portLock, &irql);
    request = adapter->stationKeyRequest;
    adapter->stationKeyRequest = NULL;
    if (adapter->portClosing)
        status = STATUS_CANCELLED;
    KeReleaseSpinLock(&adapter->portLock, irql);
    if (!request)
        return;
    result = status == STATUS_CANCELLED ? NDIS_STATUS_REQUEST_ABORTED : (NDIS_STATUS)status;
    if (status == STATUS_SUCCESS) {
        WDI_MESSAGE_HEADER header;
        PUCHAR buffer = request->DATA.METHOD_INFORMATION.InformationBuffer;
        RtlCopyMemory(&header, buffer, sizeof(header));
        header.Status = NDIS_STATUS_SUCCESS;
        RtlCopyMemory(buffer, &header, sizeof(header));
        request->DATA.METHOD_INFORMATION.BytesRead = request->DATA.METHOD_INFORMATION.InputBufferLength;
        request->DATA.METHOD_INFORMATION.BytesWritten = sizeof(header);
    }
    NdisMOidRequestComplete(adapter->handle, request, result);
}

static NDIS_STATUS NcmWdiSetCipherKeys(NcmAdapter *adapter, PNDIS_OID_REQUEST request, BOOLEAN remove)
{
    WDI_MESSAGE_HEADER header;
    NcmWdiCcmpKeys keys;
    const UCHAR *buffer = request->DATA.METHOD_INFORMATION.InformationBuffer;
    ULONG input = request->DATA.METHOD_INFORMATION.InputBufferLength;
    KIRQL irql;
    NTSTATUS status = STATUS_INVALID_DEVICE_STATE;
    int parsed;

    request->DATA.METHOD_INFORMATION.BytesRead = 0;
    request->DATA.METHOD_INFORMATION.BytesWritten = 0;
    request->DATA.METHOD_INFORMATION.BytesNeeded = 0;
    if (!buffer || input <= sizeof(header))
        return NDIS_STATUS_INVALID_LENGTH;
    if (request->DATA.METHOD_INFORMATION.OutputBufferLength < sizeof(header)) {
        request->DATA.METHOD_INFORMATION.BytesNeeded = sizeof(header);
        return NDIS_STATUS_BUFFER_TOO_SHORT;
    }
    RtlCopyMemory(&header, buffer, sizeof(header));
    if (header.PortId != 0)
        return NDIS_STATUS_INVALID_PARAMETER;
    parsed = remove ? NcmWdiParseCcmpKeyDeletion(buffer + sizeof(header), input - sizeof(header), &keys)
                    : NcmWdiParseCcmpKeys(buffer + sizeof(header), input - sizeof(header), &keys);
    if (parsed) {
        RtlSecureZeroMemory(&keys, sizeof(keys));
        NcmTraceWdi(NcmTraceStationKeyRequest, (ULONG)NDIS_STATUS_NOT_SUPPORTED, input - sizeof(header));
        return NDIS_STATUS_NOT_SUPPORTED;
    }
    KeAcquireSpinLock(&adapter->portLock, &irql);
    if (adapter->session && adapter->session->worker && adapter->portActive &&
        !adapter->portClosing && !adapter->stationKeyRequest) {
        adapter->stationKeyRequest = request;
        status = NcmIpcrWorkerQueueKeys(adapter->session->worker, &keys, NcmWdiCompleteCipherKeys, adapter);
        if (status != STATUS_SUCCESS)
            adapter->stationKeyRequest = NULL;
    }
    KeReleaseSpinLock(&adapter->portLock, irql);
    NcmTraceWdi(NcmTraceStationKeyRequest, (ULONG)status, keys.count);
    RtlSecureZeroMemory(&keys, sizeof(keys));
    return status == STATUS_SUCCESS ? NDIS_STATUS_PENDING : (NDIS_STATUS)status;
}

static MINIPORT_CANCEL_OID_REQUEST NcmCancelOidRequest;
static VOID NcmCancelOidRequest(NDIS_HANDLE context, PVOID requestId)
{
    NcmAdapter *adapter = context;
    KIRQL irql;
    KeAcquireSpinLock(&adapter->portLock, &irql);
    if (adapter->stationKeyRequest && adapter->stationKeyRequest->RequestId == requestId &&
        adapter->session && adapter->session->worker)
        NcmIpcrWorkerCancelKeys(adapter->session->worker);
    KeReleaseSpinLock(&adapter->portLock, irql);
}

static NDIS_STATUS NcmHandleOid(NcmAdapter *adapter, PNDIS_OID_REQUEST request)
{
    WDI_MESSAGE_HEADER header;
    UCHAR caps[NcmWdiCapsBytes];
    PUCHAR buffer;
    UINT input, output, *needed, *written, total;
    uint32_t payload;
    if (request->RequestType == NdisRequestMethod &&
        request->DATA.METHOD_INFORMATION.Oid == OID_WDI_SET_ADAPTER_CONFIGURATION)
        return NcmSetAdapterConfiguration(adapter, request);
    if (request->RequestType == NdisRequestMethod &&
        (request->DATA.METHOD_INFORMATION.Oid == OID_WDI_TASK_CREATE_PORT ||
         request->DATA.METHOD_INFORMATION.Oid == OID_WDI_TASK_DELETE_PORT))
        return NcmWdiStationTask(adapter, request,
            request->DATA.METHOD_INFORMATION.Oid == OID_WDI_TASK_CREATE_PORT);
    if (request->RequestType == NdisRequestMethod &&
        request->DATA.METHOD_INFORMATION.Oid == OID_WDI_TASK_SCAN)
        return NcmWdiScanTask(adapter, request);
    if (request->RequestType == NdisRequestMethod &&
        request->DATA.METHOD_INFORMATION.Oid == OID_WDI_TASK_DOT11_RESET)
        return NcmWdiResetTask(adapter, request);
    if (request->RequestType == NdisRequestMethod &&
        request->DATA.METHOD_INFORMATION.Oid == OID_WDI_TASK_CONNECT)
        return NcmWdiProbeConnect(adapter, request);
    if (request->RequestType == NdisRequestMethod &&
        request->DATA.METHOD_INFORMATION.Oid == OID_WDI_TASK_DISCONNECT)
        return NcmWdiDisconnectTask(adapter, request);
    if (request->RequestType == NdisRequestMethod &&
        (request->DATA.METHOD_INFORMATION.Oid == OID_WDI_SET_PRIVACY_EXEMPTION_LIST ||
         request->DATA.METHOD_INFORMATION.Oid == OID_WDI_SET_RECEIVE_PACKET_FILTER))
        return NcmWdiSetStationRxPolicy(adapter, request,
            request->DATA.METHOD_INFORMATION.Oid == OID_WDI_SET_PRIVACY_EXEMPTION_LIST);
    if (request->RequestType == NdisRequestMethod &&
        (request->DATA.METHOD_INFORMATION.Oid == OID_WDI_SET_ADD_CIPHER_KEYS ||
         request->DATA.METHOD_INFORMATION.Oid == OID_WDI_SET_DELETE_CIPHER_KEYS))
        return NcmWdiSetCipherKeys(adapter, request,
            request->DATA.METHOD_INFORMATION.Oid == OID_WDI_SET_DELETE_CIPHER_KEYS);
    if (request->RequestType == NdisRequestMethod &&
        request->DATA.METHOD_INFORMATION.Oid == OID_WDI_SET_MULTICAST_LIST)
        return NcmWdiSetMulticastList(adapter, request);
    if (request->RequestType == NdisRequestMethod &&
        request->DATA.METHOD_INFORMATION.Oid == OID_WDI_GET_STATISTICS)
        return NcmWdiGetStatistics(adapter, request);
    if (request->RequestType == NdisRequestMethod &&
        request->DATA.METHOD_INFORMATION.Oid == OID_WDI_ABORT_TASK)
        return NcmWdiAbortTask(adapter, request);
    if (request->RequestType == NdisRequestMethod &&
        request->DATA.METHOD_INFORMATION.Oid == OID_WDI_GET_ADAPTER_CAPABILITIES) {
        buffer = request->DATA.METHOD_INFORMATION.InformationBuffer;
        input = request->DATA.METHOD_INFORMATION.InputBufferLength;
        output = request->DATA.METHOD_INFORMATION.OutputBufferLength;
        needed = &request->DATA.METHOD_INFORMATION.BytesNeeded;
        written = &request->DATA.METHOD_INFORMATION.BytesWritten;
        request->DATA.METHOD_INFORMATION.BytesRead = 0;
    } else if (request->RequestType == NdisRequestQueryInformation &&
               request->DATA.QUERY_INFORMATION.Oid == OID_WDI_GET_ADAPTER_CAPABILITIES) {
        buffer = request->DATA.QUERY_INFORMATION.InformationBuffer;
        input = output = request->DATA.QUERY_INFORMATION.InformationBufferLength;
        needed = &request->DATA.QUERY_INFORMATION.BytesNeeded;
        written = &request->DATA.QUERY_INFORMATION.BytesWritten;
    } else {
        return NDIS_STATUS_NOT_SUPPORTED;
    }
    *written = *needed = 0;
    if (NcmWdiBuildAdapterCapabilities(caps, sizeof(caps), &payload, adapter->mac))
        return NDIS_STATUS_FAILURE;
    total = (ULONG)sizeof(header) + payload;
    if (!buffer || input < sizeof(header) || output < total) {
        *needed = total;
        return NDIS_STATUS_BUFFER_TOO_SHORT;
    }
    RtlCopyMemory(&header, buffer, sizeof(header));
    if (header.PortId != WDI_PORT_ID_ADAPTER)
        return NDIS_STATUS_INVALID_PARAMETER;
    header.Status = NDIS_STATUS_SUCCESS;
    RtlCopyMemory(buffer, &header, sizeof(header));
    RtlCopyMemory(buffer + sizeof(header), caps, payload);
    *written = total;
    if (request->RequestType == NdisRequestMethod)
        request->DATA.METHOD_INFORMATION.BytesRead = sizeof(header);
    return NDIS_STATUS_SUCCESS;
}

NDIS_STATUS
NcmOid(NDIS_HANDLE context, PNDIS_OID_REQUEST request)
{
    NcmAdapter *adapter = context;
    NDIS_OID oid = 0;
    NDIS_STATUS status = NcmHandleOid(adapter, request);
    switch (request->RequestType) {
    case NdisRequestMethod:
        oid = request->DATA.METHOD_INFORMATION.Oid;
        break;
    case NdisRequestQueryInformation:
    case NdisRequestQueryStatistics:
        oid = request->DATA.QUERY_INFORMATION.Oid;
        break;
    case NdisRequestSetInformation:
        oid = request->DATA.SET_INFORMATION.Oid;
        break;
    default:
        break;
    }
    if (oid == OID_WDI_GET_ADAPTER_CAPABILITIES) {
        InterlockedExchange(&adapter->capabilitiesStatus, (LONG)status);
        InterlockedIncrement(&adapter->capabilitiesCalls);
    } else if (oid == OID_WDI_SET_ADAPTER_CONFIGURATION) {
        InterlockedExchange(&adapter->adapterConfigStatus, (LONG)status);
    } else if (oid == OID_WDI_TASK_DOT11_RESET) {
        InterlockedExchange(&adapter->resetRequestType, (LONG)request->RequestType);
        InterlockedExchange(&adapter->resetOidStatus, (LONG)status);
        InterlockedIncrement(&adapter->resetOidCalls);
    }
    if (oid == OID_WDI_TASK_SCAN)
        NcmTraceWdi(NcmTraceScanOid, status, request->RequestType);
    if (oid == OID_WDI_ABORT_TASK)
        NcmTraceWdi(NcmTraceScanAbort, status, request->RequestType);
    if (request->RequestType == NdisRequestMethod && oid != OID_WDI_TASK_SCAN &&
        (oid & 0xff000000u) == 0xe4000000u)
        NcmTraceWdi(NcmTraceStationOid, (ULONG)status, oid);
    if (oid && status == NDIS_STATUS_NOT_SUPPORTED) {
        InterlockedCompareExchange(&adapter->firstUnsupportedOid, (LONG)oid, 0);
    }
    return status;
}

static MINIPORT_WDI_TAL_TXRX_INITIALIZE NcmInitializeDataPath;

static VOID NcmSignalStationTx(PVOID context)
{
    NcmAdapter *adapter = context;
    KeSetEvent(&adapter->stationTxReady, IO_NO_INCREMENT, FALSE);
}

static NDIS_STATUS NcmInitializeDataPath(NDIS_HANDLE context, NDIS_HANDLE path,
                                        PNDIS_WDI_DATA_API api, PTAL_TXRX_HANDLE tal,
                                        PNDIS_MINIPORT_WDI_DATA_HANDLERS handlers,
                                        UINT32 *extraSpace)
{
    NcmAdapter *adapter = context;
    NDIS_STATUS status = NcmTalInitialize(adapter->handle, path, api, tal,
                                          handlers, extraSpace, &adapter->talStartCalls);
    if (status == NDIS_STATUS_SUCCESS) {
        NcmTal *data = *tal;
        KIRQL irql;
        data->owner = adapter;
        data->stationTxReady = NcmSignalStationTx;
        KeAcquireSpinLock(&adapter->portLock, &irql);
        adapter->tal = data;
        KeReleaseSpinLock(&adapter->portLock, irql);
    }
    InterlockedExchange(&adapter->talApiRevision, api ? api->Header.Revision : 0);
    InterlockedExchange(&adapter->talInitStatus, (LONG)status);
    return status;
}

static VOID NcmDeinitializeDataPath(TAL_TXRX_HANDLE handle)
{
    NcmTal *tal = handle;
    NcmAdapter *adapter;
    KIRQL irql;
    if (!tal)
        return;
    adapter = tal->owner;
    KeAcquireSpinLock(&adapter->portLock, &irql);
    if (adapter->tal == tal)
        adapter->tal = NULL;
    KeReleaseSpinLock(&adapter->portLock, irql);
    NcmTalMarkRemoved(tal);
    NcmTalDeinitialize(tal);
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
    if (NcmTraceHandle)
        (void)EtwUnregister(NcmTraceHandle);
}

NTSTATUS
DriverEntry(PDRIVER_OBJECT driver, PUNICODE_STRING path)
{
    NDIS_MINIPORT_DRIVER_CHARACTERISTICS miniport = {0};
    NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS wdi = {0};
    NTSTATUS status;
    owner = driver;

    miniport.Header.Type = NDIS_OBJECT_TYPE_MINIPORT_DRIVER_CHARACTERISTICS;
    miniport.Header.Revision = NDIS_MINIPORT_DRIVER_CHARACTERISTICS_REVISION_3;
    miniport.Header.Size = NDIS_SIZEOF_MINIPORT_DRIVER_CHARACTERISTICS_REVISION_3;
    miniport.MajorNdisVersion = 6;
    miniport.MinorNdisVersion = 80;
    miniport.MajorDriverVersion = 1;
    miniport.OidRequestHandler = NcmOid;
    miniport.CancelOidRequestHandler = NcmCancelOidRequest;
    miniport.UnloadHandler = NcmUnload;
    miniport.DevicePnPEventNotifyHandler = NcmPnp;
    miniport.ShutdownHandlerEx = NcmSystemShutdown;

    wdi.Header.Type = NDIS_OBJECT_TYPE_MINIPORT_WDI_CHARACTERISTICS;
    wdi.Header.Revision = NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS_REVISION_1;
    wdi.Header.Size = NDIS_SIZEOF_MINIPORT_WDI_CHARACTERISTICS_REVISION_1;
    wdi.WdiVersion = WDI_VERSION_1_0_21; /* capabilities schema matches wdicaps.c */
    wdi.AllocateAdapterHandler = NcmAllocate;
    wdi.FreeAdapterHandler = NcmFree;
    wdi.OpenAdapterHandler = NcmOpen;
    wdi.CloseAdapterHandler = NcmClose;
    wdi.TalTxRxInitializeHandler = NcmInitializeDataPath;
    wdi.TalTxRxDeinitializeHandler = NcmDeinitializeDataPath;
    wdi.HangDiagnoseHandler = NcmHangDiagnose;
    if (!NT_SUCCESS(EtwRegister(&NcmTraceProvider, NULL, NULL, &NcmTraceHandle)))
        NcmTraceHandle = 0;
    status = NdisMRegisterWdiMiniportDriver(driver, path, NULL, &miniport, &wdi,
                                            &driverHandle);
    if (!NT_SUCCESS(status) && NcmTraceHandle)
        (void)EtwUnregister(NcmTraceHandle);
    return status;
}
