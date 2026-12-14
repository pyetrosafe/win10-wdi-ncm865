#include "../mhi.h"
#include "../bootimage.h"
#include "../bootdma.h"
#include "../bhiio.h"
#include "../mhiboot.h"
#include "../rddmassert.h"
#include "../tal.h"
#include "../wdicaps.h"
#include "bssindication.h"
#include <dot11wdi.h>

// Close-time evidence: scalars only, safe to persist without redaction.
typedef struct {
    ULONG workerStatus;
    ULONG joinStatus;
    ULONG releaseStatus;
    NcmIpcrWorkerStats stats;
} NCM865_CLOSE_METRICS;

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
} NCM865_OPEN_METRICS;

// One persistent WDI open session. The worker holds its own rundown
// acquisition (released by its completion callback), so NcmPnp waits for the
// running service before NcmFree may destroy the adapter. On surprise removal
// the worker exits by itself and the session memory is intentionally leaked
// (small, scalars plus evidence buffers) instead of freeing objects the
// exiting worker may still reference.
typedef struct NcmOpenSession {
    NcmBootResources *boot;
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
    volatile LONG probePending;
    volatile LONG firstUnsupportedOid;
    volatile LONG capabilitiesCalls;
    volatile LONG capabilitiesStatus;
    volatile LONG talInitStatus;
    volatile LONG talApiRevision;
    volatile LONG talStartCalls;
    NcmOpenSession *volatile session;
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
                                                 &adapter->stopRequested, dump, rddm, wire);
        dump->final[NcmProbeFinalResetStatus] = (ULONG)STATUS_DEVICE_NOT_READY;
        if (status == STATUS_SUCCESS)
            status = NcmBootResourcesProbeWmi(resources, &adapter->stopRequested,
                                               dump, wire);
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
                                         sink, NULL, NULL, &worker);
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
                                              session->dump, rddm, session->wire);
        metrics->mhiStatus = session->dump->mhi[NcmMhiProbeStatus];
        metrics->commandStatus = session->dump->command[NcmCommandStatus];
        metrics->ipcrStatus = session->dump->ipcr[NcmIpcrStatus];
        metrics->qmiStep = session->dump->ipcr[NcmIpcrQmiStep];
        metrics->qmiReceived = session->dump->ipcr[NcmIpcrQmiReceived];
        metrics->rddmStatus = rddm->status;
        metrics->qmiSent = session->dump->ipcr[NcmIpcrQmiSent];
        metrics->memReady = session->dump->ipcr[NcmIpcrMemReady];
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
                                            session->dump, session->wire);
    }
    if (status == STATUS_SUCCESS) {
        metrics->stage = 5; // Worker startup
        // Port 0 is the only NDIS port this miniport exposes and WDI port 0
        // is the station port created by NDIS. Set before the worker can run.
        session->sink->adapter = adapter->handle;
        session->sink->ndisPort = 0;
        session->sink->wdiPort = 0;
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
    if (InterlockedCompareExchangePointer(&adapter->session, session, NULL)) {
        metrics->discardStatus = (ULONG)NcmSessionDiscard(session);
        *openStatus = NDIS_STATUS_FAILURE;
        return FALSE;
    }
    *openStatus = NDIS_STATUS_SUCCESS;
    return TRUE;
}

// Synchronized WDI close: join the service worker, then release DMA only
// after a confirmed reset (or host-owned proof). Failure retains the
// device-owned allocations per the hardware rules.
static NTSTATUS NcmCloseSession(NcmAdapter *adapter)
{
    NcmOpenSession *session =
        InterlockedExchangePointer(&adapter->session, NULL);
    NTSTATUS status;
    if (!session)
        return STATUS_SUCCESS;
    {
        NCM865_CLOSE_METRICS closeMetrics;
        NTSTATUS workerStatus = STATUS_DEVICE_NOT_READY;
        NTSTATUS join = STATUS_SUCCESS, release;
        NcmIpcrWorkerStats stats = {0};
        if (session->worker)
            join = NcmIpcrWorkerStopAndJoin(&session->worker, &workerStatus, &stats);
        release = STATUS_DEVICE_NOT_READY;
        if (join == STATUS_SUCCESS) {
            release = NcmBootResourcesReleaseHostOwned(&session->boot);
            if (release != STATUS_SUCCESS)
                release = NcmBootResourcesShutdown(&session->boot, 1);
        }
        status = join == STATUS_SUCCESS ? release : join;
        RtlZeroMemory(&closeMetrics, sizeof(closeMetrics));
        closeMetrics.workerStatus = (ULONG)workerStatus;
        closeMetrics.joinStatus = (ULONG)join;
        closeMetrics.releaseStatus = (ULONG)release;
        closeMetrics.stats = stats;
        {
            PDEVICE_OBJECT pdo = NULL;
            HANDLE key;
            NdisMGetDeviceProperty(adapter->handle, &pdo, NULL, NULL, NULL, NULL);
            if (pdo && NT_SUCCESS(IoOpenDeviceRegistryKey(pdo, PLUGPLAY_REGKEY_DEVICE,
                                                          KEY_SET_VALUE, &key))) {
                UNICODE_STRING name = RTL_CONSTANT_STRING(L"Ncm865CloseMetrics");
                ZwSetValueKey(key, &name, 0, REG_BINARY,
                              &closeMetrics, sizeof(closeMetrics));
                {
                    UNICODE_STRING oidName = RTL_CONSTANT_STRING(L"Ncm865OidMetrics");
                    ULONG oidMetrics[] = {
                        3,
                        (ULONG)InterlockedCompareExchange(&adapter->capabilitiesCalls, 0, 0),
                        (ULONG)InterlockedCompareExchange(&adapter->capabilitiesStatus, 0, 0),
                        (ULONG)InterlockedCompareExchange(&adapter->firstUnsupportedOid, 0, 0),
                        (ULONG)InterlockedCompareExchange(&adapter->talInitStatus, 0, 0),
                        (ULONG)InterlockedCompareExchange(&adapter->talApiRevision, 0, 0),
                        (ULONG)InterlockedCompareExchange(&adapter->talStartCalls, 0, 0)
                    };
                    ZwSetValueKey(key, &oidName, 0, REG_BINARY, oidMetrics, sizeof(oidMetrics));
                }
                ZwClose(key);
            }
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
    adapter->handle = handle;
    adapter->talInitStatus = (LONG)STATUS_DEVICE_NOT_READY;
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
            state.majorVersion == 2 && state.executionEnvironment == 0 && pdo &&
            !InterlockedCompareExchange(&adapter->removed, 0, 0) &&
            !InterlockedCompareExchange(&adapter->stopRequested, 0, 0)) {
            NCM865_OPEN_METRICS metrics = {0};
            metrics.revision = 3;
            metrics.mhiStatus = metrics.commandStatus = metrics.ipcrStatus =
                metrics.rddmStatus = metrics.discardStatus = (ULONG)STATUS_DEVICE_NOT_READY;
            persistentOpened = NcmOpenStartSession(adapter, pdo, &status, &metrics);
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

NDIS_STATUS
NcmClose(NDIS_HANDLE context)
{
    NcmAdapter *adapter = context;
    NTSTATUS status;
    // Called at PASSIVE_LEVEL by the WDI close task. Join the service worker
    // (which stops it) and then reset/release with DMA retained on failure.
    if (KeGetCurrentIrql() != PASSIVE_LEVEL)
        return NDIS_STATUS_INVALID_STATE;
    status = NcmCloseSession(adapter);
    adapter->closeComplete(adapter->handle, status == STATUS_SUCCESS
        ? NDIS_STATUS_SUCCESS : (NT_SUCCESS(status) ? NDIS_STATUS_FAILURE : (NDIS_STATUS)status));
    return NDIS_STATUS_SUCCESS;
}

static NDIS_STATUS NcmHandleOid(NcmAdapter *adapter, PNDIS_OID_REQUEST request)
{
    WDI_MESSAGE_HEADER header;
    UCHAR caps[NcmWdiCapsBytes];
    PUCHAR buffer;
    UINT input, output, *needed, *written, total;
    uint32_t payload;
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
    } else if (oid && status == NDIS_STATUS_NOT_SUPPORTED) {
        InterlockedCompareExchange(&adapter->firstUnsupportedOid, (LONG)oid, 0);
    }
    return status;
}

static MINIPORT_WDI_TAL_TXRX_INITIALIZE NcmInitializeDataPath;

static NDIS_STATUS NcmInitializeDataPath(NDIS_HANDLE context, NDIS_HANDLE path,
                                        PNDIS_WDI_DATA_API api, PTAL_TXRX_HANDLE tal,
                                        PNDIS_MINIPORT_WDI_DATA_HANDLERS handlers,
                                        UINT32 *extraSpace)
{
    NcmAdapter *adapter = context;
    NDIS_STATUS status = NcmTalInitialize(adapter->handle, path, api, tal,
                                          handlers, extraSpace, &adapter->talStartCalls);
    InterlockedExchange(&adapter->talApiRevision, api ? api->Header.Revision : 0);
    InterlockedExchange(&adapter->talInitStatus, (LONG)status);
    return status;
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
    wdi.WdiVersion = WDI_VERSION_1_0_21; /* capabilities schema matches wdicaps.c */
    wdi.AllocateAdapterHandler = NcmAllocate;
    wdi.FreeAdapterHandler = NcmFree;
    wdi.OpenAdapterHandler = NcmOpen;
    wdi.CloseAdapterHandler = NcmClose;
    wdi.TalTxRxInitializeHandler = NcmInitializeDataPath;
    wdi.TalTxRxDeinitializeHandler = NcmTalDeinitialize;
    wdi.HangDiagnoseHandler = NcmHangDiagnose;
    return NdisMRegisterWdiMiniportDriver(driver, path, NULL, &miniport, &wdi,
                                          &driverHandle);
}
