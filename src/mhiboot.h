#pragma once
#include "wdiconnect.h"
#include "pci.h"
#include "mhictx.h"
#include "dpplan.h"
#include <ntstatus.h>

typedef struct NcmBootResources NcmBootResources;
typedef enum {
    NcmTraceScanOid = 1,
    NcmTraceScanRejected,
    NcmTraceScanPublished,
    NcmTraceScanFirmware,
    NcmTraceScanResult,
    NcmTraceScanIndicated,
    NcmTraceScanAbort,
    NcmTraceReoReceive,
    NcmTraceReoEapol,
    NcmTraceScanChannel,
    NcmTraceConnectOid,
    NcmTraceConnectComplete,
    NcmTraceVdevStartResponse,
    NcmTraceVdevStartTimeout,
    NcmTraceAuthExchange,
    NcmTraceAssocExchange,
    NcmTraceMgmtCompletion,
    NcmTraceWdiEapol,
    NcmTraceStationCleanup,
    NcmTraceHttPeerEvent,
    NcmTracePeerDeleteTimeout,
    NcmTraceHttPeerConfirmed,
    NcmTraceStationTxRelease,
    NcmTraceStationTxResult,
    NcmTraceStationTxCursors,
    NcmTraceStationTxBank,
    NcmTraceStationTxPrepare,
    NcmTraceTalReceivePrepare,
    NcmTraceTalReceiveIndicate,
    NcmTraceTalSend,
    NcmTraceTalPeerStart,
    NcmTraceTalPeerStop,
    NcmTraceStationLinkClosed,
    NcmTraceStationOid,
    NcmTraceStationRxPolicy,
    NcmTraceTalTxDescriptors,
    NcmTraceTalTxCallbacks,
    NcmTraceStationKey,
    NcmTraceStationKeyRequest,
    NcmTraceStationAuthorize,
    NcmTraceStationPeerLost,
    NcmTraceStationTxCompleted,
    NcmTraceStationTxStats,
    NcmTraceScanVht80,
    NcmTraceScanVht80Restriction,
    NcmTraceStationHt20Sgi,
    NcmTraceScanRegDomain,
    NcmTraceScanVht80Policy,
    NcmTraceScan11dProbe,
    NcmTraceScan11dStop,
    NcmTraceScan11dLast,
    NcmTraceScanRegionalReply,
    NcmTraceScanRegionalCountry,
    NcmTraceScanRegionalVht80,
    NcmTraceStationTxService,
    NcmTraceStationRxSubmit,
    NcmTraceStationRxRefill,
    NcmTraceStationVhtAmpdu,
    NcmTraceStationVhtSgi80,
    NcmTraceStationTxQueueAge,
    NcmTraceStationVhtMcs,
    NcmTraceStationRxValidate,
    NcmTraceStationRxDiscard,
    NcmTraceStationRxRing,
    NcmTraceStationRxIndication,
    NcmTraceStationRxRetry,
    NcmTraceStationTxDrain
} NcmWdiTraceEvent;

// Scalar diagnostics only. Never pass an SSID, MAC, or packet buffer.
VOID NcmTraceWdi(NcmWdiTraceEvent event, ULONG status, ULONG detail);
VOID NcmBootResourcesWlfwFailure(const NcmBootResources *resources,
                                ULONG *region, ULONG *reason);

// Creates a private owner and maps the MHI window; no DMA is published. The
// caller must serialize access and keep the adapter and removal flag valid
// until destruction.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmBootResourcesCreate(NDIS_HANDLE adapter, volatile LONG *removed,
                                NcmBootResources **resources);

// Only when the host owns all allocations (before publication or after a
// confirmed reset), and after all users have exited. This does not reset.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmBootResourcesReleaseHostOwned(NcmBootResources **resources);

// Stop and release a resource owner after its service worker has exited and
// the caller has excluded concurrent access. Pass exactly 1 only after joining
// the worker; this parameter does not perform synchronization. On failure the
// owner is retained and *resources remains unchanged.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmBootResourcesShutdown(NcmBootResources **resources, int workerStopped);

// BAR0-relative MHI register offsets live in mhictx.h. Confirmed against
// qcwlan64.sys:
//   0x20CD60 (MHIInit) reads BAR0+0x28 (BHIOFF) and BAR0+0x2c (BHIEOFF).
//   0x20BB24 (MHIReadyStateTransition) reads BAR0+0x38 and BAR0+0x48.
//   0x20BD54 writes BAR0+0x38: reset in bit 1, MHI state in bits [15:8].
//   0x217F3C (MHISetPCIESOCGlobalReset) pulses BAR0+0x3008 bit 0.
enum {
    NcmMhiSocResetRegister = 0x3008
};

// BHI window offsets relative to BAR0+BHIOFF. From qcwlan64.sys
// MHIDownloadSBL (0x20FB30): STATUS 0x2c, IMG_ADDR_LOW 0x08,
// IMG_ADDR_HIGH 0x0c, IMG_SIZE 0x10, TXDB (doorbell) 0x18, EXECENV 0x28.
enum {
    NcmBhiImageLow = 0x08,
    NcmBhiImageHigh = 0x0c,
    NcmBhiImageBytes = 0x10,
    NcmBhiDoorbell = 0x18,
    NcmBhiExecEnv = 0x28,
    NcmBhiStatus = 0x2c
};

// qcwlan64.sys keeps a single base for the BHI and BHIe domains: every BHIe
// register is addressed from BAR0+BHIOFF. MHIDownloadFW (0x20F900) programs
// the vector address low/high, the vector size and the vector doorbell at
// +0x150/+0x154/+0x158/+0x160. BHIInit (0x20F3E4) clears the BHIe receive
// vector block at +0x184 before it queues the download work item.
//
// MHIDownloadFW details confirmed by disassembly:
//   rdi  = ctx->0xb8 + 48 * (entries - 1)   -> last descriptor of the table
//   0x154 <- descriptor[last].+0x24          (address high)
//   0x150 <- descriptor[last].+0x20          (address low)
//   0x158 <- (ctx->0xc8 << 4)                (vector byte size)
//   0x160 <- (doorbell & 0xC0000000) | (InterruptTime & 0x3FFFFFFF)
// The vector itself is built by BHIInit (0x14020F745..0x14020F7A7) as
// 16 bytes per segment: { u64 dma_address, u64 bytes }, which is the same
// layout as the Linux kernel struct bhi_vec_entry.
//
// The BHIe window sits at BAR0+BHIEOFF, and BAR0+0x2c carries BHIEOFF
// (0x224 on this endpoint), not a hardware version. With BHI at BAR0+0x100
// the BHIe base is therefore BHI+0x124, which maps the canonical MHI
// register file (drivers/bus/mhi/host/common.h) onto this endpoint:
//   BHIe+0x2c TXVECADDR_LOW  -> BHI+0x150   (what qcwlan64.sys writes)
//   BHIe+0x30 TXVECADDR_HIGH -> BHI+0x154
//   BHIe+0x34 TXVECSIZE      -> BHI+0x158
//   BHIe+0x3c TXVECDB        -> BHI+0x160   (the doorbell)
//   BHIe+0x44 TXVECSTATUS    -> BHI+0x168   (the completion status!)
//   BHIe+0x60 RXVECADDR_LOW  -> BHI+0x184   (the block BHIInit clears)
//   BHIe+0x78 RXVECSTATUS    -> BHI+0x19c
// The status field is bits [31:30] and the sequence number is bits [29:0],
// exactly like the doorbell token.
enum {
    NcmBhieVectorAddressLow = 0x150,
    NcmBhieVectorAddressHigh = 0x154,
    NcmBhieVectorBytes = 0x158,
    NcmBhieVectorDoorbell = 0x160,
    NcmBhieVectorStatus = 0x168,
    NcmBhieSocId = 0x124,
    NcmBhieRxVectorStatus = 0x19c,
    NcmBhieRxVectorAddressLow = 0x184,
    NcmBhieRxVectorAddressHigh = 0x188,
    NcmBhieRxVectorSize = 0x18c,
    NcmBhieRxVectorDoorbell = 0x194,
    NcmBhieClearFirst = 0x184,
    NcmBhieClearCount = 8
};

enum {
    NcmProbeBar0Words = 24,
    NcmProbeBhiWords = 15,
    NcmProbeBhieWords = 20,
    NcmProbeMhiCoreWords = 16,
    NcmProbeMhiWords = 33,
    NcmProbeScenarios = 8,
    NcmProbeScenarioWords = 32,
    // Twenty-four entries: status, reset status, buffers released, BHI offset,
    // BHIe offset, window consistency, MHI ctrl, MHI status, exec env, the
    // reset wait time, the profile that requested the run, the scenario
    // counters, the vector address and size, the initial register snapshot
    // and the final BHIe register readback.
    NcmProbeFinalWords = 24
};

// Scenario flags. Each scenario performs a complete power-on plus SBL
// download before it tries the BHIe firmware vector, so a failed scenario
// never inherits the state of the previous one.
enum {
    NcmScenarioMhiNone = 0,      // no MHI state write after the SBL
    NcmScenarioMhiState1 = 1,    // MHICTRL state 1 (START)
    NcmScenarioMhiState2 = 2,    // MHICTRL state 2 (STARTED), the Qualcomm path
    NcmScenarioMhiState3 = 3,    // MHICTRL state 3 (STOP)
    NcmScenarioMhiMask = 0x3,
    NcmScenarioClearOnly = 0x10, // power-on without the SoC global reset
    NcmScenarioSlowSettle = 0x20 // wait 2 s instead of 300 ms for the SBL
};

enum {
    NcmAttemptStatus = 0,
    NcmAttemptOwnership,
    NcmAttemptBhiStatusBefore,
    NcmAttemptBhiStatusAfter,
    NcmAttemptDoorbellBefore,
    NcmAttemptDoorbellAfter,
    NcmAttemptExecEnvBefore,
    NcmAttemptExecEnvAfter,
    NcmAttemptCtrlBefore,
    NcmAttemptCtrlAfter,
    NcmAttemptMhiStatusBefore,
    NcmAttemptMhiStatusAfter,
    NcmAttemptAddressLow,
    NcmAttemptAddressHigh,
    NcmAttemptExtra,
    NcmAttemptSizeReadback,
    NcmAttemptMhiState,
    NcmAttemptReadyWait,
    NcmAttemptPollLast,
    NcmAttemptPollCount,
    NcmAttemptVectorEntry0Addr,
    NcmAttemptVectorEntry0Length,
    NcmAttemptImageWord,
    NcmAttemptFlags,
    NcmAttemptTxVecStatus,
    NcmAttemptTxVecDb,
    NcmAttemptSeqMatch,
    NcmAttemptExecEnvEnd,
    NcmAttemptMhiStatusEnd,
    NcmAttemptCtrlEnd,
    NcmAttemptRxVecStatus,
    NcmAttemptBhieSocId
};

enum {
    NcmAttemptFlagSbl = 0x1,
    NcmAttemptFlagBhie = 0x2,
    NcmAttemptFlagExecEnvSbl = 0x4,
    NcmAttemptFlagMhiReady = 0x8,
    NcmAttemptFlagExecEnvFw = 0x10
};

// Evidence of the READY to M0 transition. The order is the one the Linux
// kernel uses in mhi_ready_state_transition and the one
// qcwlan64.sys MHIReadyStateTransition (0x14020bb24) uses: wait for READY,
// program the MMIO registers, ring the event rings and only then request
// the M0 state. Writing M0 without the MMIO programming puts the endpoint
// into the system error state (MHISTATUS state field 0xFF).
enum {
    NcmMhiProbeStatus = 0,
    NcmMhiProbeFlags,
    NcmMhiProbeVersion,
    NcmMhiProbeConfigBefore,
    NcmMhiProbeConfigAfter,
    NcmMhiProbeChanDbOffset,
    NcmMhiProbeEventDbOffset,
    NcmMhiProbeRegLength,
    NcmMhiProbeCcAbapLow,
    NcmMhiProbeCcAbapHigh,
    NcmMhiProbeCrCbapLow,
    NcmMhiProbeCrCbapHigh,
    NcmMhiProbeEcAbapLow,
    NcmMhiProbeEcAbapHigh,
    NcmMhiProbeCtrlBaseLow,
    NcmMhiProbeCtrlBaseHigh,
    NcmMhiProbeCtrlLimitLow,
    NcmMhiProbeCtrlLimitHigh,
    NcmMhiProbeDataBaseLow,
    NcmMhiProbeDataBaseHigh,
    NcmMhiProbeDataLimitLow,
    NcmMhiProbeDataLimitHigh,
    NcmMhiProbeCtrlBefore,
    NcmMhiProbeCtrlAfter,
    NcmMhiProbeStatusBefore,
    NcmMhiProbeStatusAfter,
    NcmMhiProbeExecEnvBefore,
    NcmMhiProbeExecEnvAfter,
    NcmMhiProbeStateAfter,
    NcmMhiProbePollCount,
    NcmMhiProbeWaitMs,
    NcmMhiProbeDbLow,
    NcmMhiProbeDbHigh,
    NcmMhiProbeFieldCount
};

C_ASSERT(NcmMhiProbeFieldCount == NcmProbeMhiWords);

enum {
    NcmMhiProbeFlagReady = 0x1,   // the endpoint reported READY
    NcmMhiProbeFlagContexts = 0x2,// the contexts were allocated and published
    NcmMhiProbeFlagM0 = 0x4,      // the endpoint accepted the M0 state
    NcmMhiProbeFlagSysErr = 0x8   // the endpoint entered the system error state
};

enum {
    NcmCommandStatus = 0,
    NcmCommandFlags,
    NcmCommandDoorbellLow,
    NcmCommandDoorbellHigh,
    NcmCommandEventsSeen,
    NcmCommandEventPointerLow,
    NcmCommandEventPointerHigh,
    NcmCommandEventDword0,
    NcmCommandEventDword1,
    NcmCommandMhiStatus,
    NcmCommandWords
};

enum {
    NcmIpcrStatus = 0,
    NcmIpcrTxStartStatus,
    NcmIpcrTxStartCode,
    NcmIpcrRxStartStatus,
    NcmIpcrRxStartCode,
    NcmIpcrTxEvents,
    NcmIpcrRxFrames,
    NcmIpcrRxFirstBytes,
    NcmIpcrRxFirstWord,
    NcmIpcrHelloReceived,
    NcmIpcrWlfwFound,
    NcmIpcrWlfwInstance,
    NcmIpcrWlfwNode,
    NcmIpcrWlfwPort,
    NcmIpcrMhiStatus,
    NcmIpcrEventsSeen,
    NcmIpcrLastDword0,
    NcmIpcrLastDword1,
    NcmIpcrTxRingProgress,
    NcmIpcrRxRingProgress,
    NcmIpcrTxState,
    NcmIpcrRxState,
    NcmIpcrTxStartRpLow,
    NcmIpcrTxStartRpHigh,
    NcmIpcrRxStartRpLow,
    NcmIpcrRxStartRpHigh,
    NcmIpcrTxFinalRpLow,
    NcmIpcrTxFinalRpHigh,
    NcmIpcrRxFinalRpLow,
    NcmIpcrRxFinalRpHigh,
    NcmIpcrTxBeforeRpLow,
    NcmIpcrTxBeforeRpHigh,
    NcmIpcrRxBeforeRpLow,
    NcmIpcrRxBeforeRpHigh,
    NcmIpcrDataEventRpLow,
    NcmIpcrDataEventRpHigh,
    NcmIpcrUnreportedEvents,
    NcmIpcrQmiSent,
    NcmIpcrQmiReceived,
    NcmIpcrQmiResult,
    NcmIpcrQmiError,
    NcmIpcrMemSegments,
    NcmIpcrMemFirstSize,
    NcmIpcrMemFirstType,
    NcmIpcrMemSecondSize,
    NcmIpcrMemSecondType,
    NcmIpcrMemTotal,
    NcmIpcrMemAllocStatus,
    NcmIpcrMemReady,
    NcmIpcrTargetBoardId,
    NcmIpcrTargetChipId,
    NcmIpcrTargetSocId,
    NcmIpcrMemAddr0Low,
    NcmIpcrMemAddr0High,
    NcmIpcrMemAddr1Low,
    NcmIpcrMemAddr1High,
    NcmIpcrMemPrepareStatus,
    NcmIpcrMemFreeStatus,
    NcmIpcrCommonPhysicalLow,
    NcmIpcrCommonPhysicalHigh,
    NcmIpcrCommonAddressMatch,
    // The handshake continues after the memory exchange: the board data and
    // the regulatory database are downloaded in chunks and the address of
    // the M3 firmware is published. These fields keep the state of that
    // part of the exchange.
    NcmIpcrQmiStep,          // handshake step that was reached
    NcmIpcrQmiMax,           // number of requests that were sent
    NcmIpcrBdfChunks,        // board-data requests that were sent
    NcmIpcrBdfType,          // kind of the file in the last request
    NcmIpcrBdfFileId,        // file id used in the board-data requests
    NcmIpcrBdfBytes,         // bytes of the current file that were sent
    NcmIpcrBdfTlvBytes,      // payload size of the last board-data request
    NcmIpcrM3Status,         // status of the M3 buffer preparation
    NcmIpcrM3AddressLow,
    NcmIpcrM3AddressHigh,
    NcmIpcrM3Size,
    NcmIpcrFileStatus,       // status of loading the auxiliary files
    NcmIpcrFwReady,          // the firmware reported that it is ready
    // The WLAN start sequence that follows the firmware ready indication.
    // The stage tells how far the sequence got and the result and error
    // codes are the ones the firmware returned for each request.
    NcmIpcrWlanStage,        // 0 = none, 1 = ini, 2 = configuration, 3 = mode
    NcmIpcrWlanIniResult,
    NcmIpcrWlanIniError,
    NcmIpcrWlanCfgResult,
    NcmIpcrWlanCfgError,
    NcmIpcrWlanCfgBytes,     // payload size of the configuration request
    NcmIpcrWlanModeResult,
    NcmIpcrWlanModeError,
    NcmIpcrWlanModeValue,    // mode that was requested
    NcmIpcrQmiTraceCount,    // number of exchanges in the trace
    NcmIpcrQmiTraceBase,     // index of the first trace entry
    NcmIpcrWords
};

// One trace entry per request: the handshake step, the message id, the
// result code and the error code the firmware returned. The trace is the
// only way to tell which request of a long exchange was rejected.
enum {
    NcmQmiTraceEntryWords = 4,
    NcmQmiTraceEntries = 64,
    NcmQmiTraceWords = NcmQmiTraceEntryWords * NcmQmiTraceEntries
};

// Raw bytes of the WLFW REQUEST_MEM indication and of the RESPOND_MEM reply
// the host sent. Both are kept so the wire format can be verified byte by
// byte without a debugger attached to the endpoint.
enum {
    // The last QRTR frames received from the firmware. They show the exact
    // message the endpoint sent before it stopped, which is the only way to
    // tell a rejected request from a firmware that crashed on its own.
    NcmQmiFrameSlots = 4,
    NcmQmiFrameBytes = 256
};

typedef struct {
    ULONG requestBytes;
    ULONG requestChecksum;
    ULONG replyBytes;
    ULONG replyChecksum;
    UCHAR request[128];
    UCHAR reply[128];
    ULONG frameCount;
    ULONG frameLength[NcmQmiFrameSlots];
    UCHAR frame[NcmQmiFrameSlots][NcmQmiFrameBytes];
    // The head of the last board-data request. The chunk itself is far too
    // large to keep, but its TLV header and the first bytes of the file are
    // enough to verify the wire format.
    ULONG bdfBytes;
    ULONG bdfChecksum;
    UCHAR bdf[256];
    // The WLAN configuration request. It carries the copy engine layout and
    // the service map of the endpoint, so the exact bytes are worth keeping.
    ULONG wlanCfgBytes;
    ULONG wlanCfgChecksum;
    UCHAR wlanCfg[512];
    // First 32 QRTR v1 headers, including confirm_rx, without truncating
    // earlier frames as the four full-frame slots wrap.
    ULONG qrtrHeaderCount;
    UCHAR qrtrHeaders[32][32];
    // Diagnostic-only PCI window snapshot: CE0/CE1 source/destination
    // register banks, before programming any CE ring.
    ULONG ceSnapshotStatus;
    ULONG ceWindowBefore;
    ULONG ceWindowSelected;
    ULONG ceWindowAfter;
    ULONG ceRegisters[4][8];
    ULONG ce0ProbeStatus;
    ULONG ce0RingAddressLow;
    ULONG ce0PointerAddressLow;
    ULONG ce0Readback[8];
    ULONG ce1ProbeStatus;
    ULONG ce1StatusHead;
    ULONG ce1BufferTail;
    ULONG ce1StatusWords[4];
    ULONG ce1FirstBufferBytes;
    UCHAR ce1FirstBuffer[256];
    ULONG ce1Registers[16];
    ULONG htcConnectStatus;
    ULONG htcConnectTxTail;
    ULONG htcConnectStatusHead;
    ULONG htcConnectResponseBytes;
    UCHAR htcConnectResponse[256];
    ULONG wmiConnectStatus;
    ULONG wmiConnectTxTail;
    ULONG wmiConnectStatusHead;
    ULONG wmiConnectResponseBytes;
    UCHAR wmiConnectResponse[256];
    ULONG htcStartStatus;
    ULONG htcStartTxTail;
    ULONG htcStartStatusHead;
    ULONG htcFirstEventBytes;
    UCHAR htcFirstEvent[512];
    ULONG wmiEventCount;
    ULONG wmiEventLengths[8];
    UCHAR wmiEvents[8][2048];
    ULONG ce3ProbeStatus;
    ULONG ce3RingAddressLow;
    ULONG ce3PointerAddressLow;
    ULONG ce3Readback[8];
    ULONG dpSnapshotStatus;
    ULONG dpWindowBefore;
    ULONG dpWindowSelected;
    ULONG dpWindowAfter;
    ULONG dpRegisters[10][4];
    ULONG tclProbeStatus;
    ULONG tclRingAddressLow;
    ULONG tclPointerAddressLow;
    ULONG tclReadback[8];
    ULONG wbmProbeStatus;
    ULONG wbmRingAddressLow;
    ULONG wbmPointerAddressLow;
    ULONG wbmReadback[8];
    ULONG reoCmdProbeStatus;
    ULONG reoCmdRingAddressLow;
    ULONG reoCmdPointerAddressLow;
    ULONG reoCmdReadback[8];
    ULONG wbmDstProbeStatus;
    ULONG wbmDstRingAddressLow;
    ULONG wbmDstPointerAddressLow;
    ULONG wbmDstReadback[8];
    ULONG wmiEchoStatus;
    ULONG wmiEchoTxTail;
    ULONG wmiEchoRxHead;
    ULONG wmiEchoBytes;
    UCHAR wmiEchoFrame[256];
    ULONG dpArenaStatus;
    ULONG dpArenaDeviceLow;
    ULONG dpArenaDeviceHigh;
    ULONG dpArenaBytes;
    ULONG idleProbeStatus;
    ULONG idleRingAddressLow;
    ULONG idleBankAddressLow;
    ULONG idleEntries;
    ULONG idleReadback[8];
    ULONG reoStatusProbeStatus;
    ULONG reoStatusRingAddressLow;
    ULONG reoStatusPointerAddressLow;
    ULONG reoStatusReadback[8];
    ULONG commonRingStatus[15];
    ULONG commonRingReadback[15][6];
    ULONG targetDeviceMemoryTlvBytes;
    UCHAR targetDeviceMemoryTlv[64];
    ULONG cmemProbeStatus;
    ULONG cmemSptAddressLow;
    ULONG cmemPagesWritten;
    ULONG cmemFirstBefore;
    ULONG cmemLastBefore;
    ULONG cmemFirstAfter;
    ULONG cmemLastAfter;
    ULONG cmemMismatchCount;
    ULONG cmemReoConfigBefore;
    ULONG cmemWbmConfigBefore;
    ULONG cmemReoBaseBefore;
    ULONG cmemWbmBaseBefore;
    ULONG cmemSample[4];
    ULONG cmemReoConfigDisabled;
    ULONG cookieConfigStatus;
    ULONG cookieConfigReadback[6];
    ULONG dpExtraStatus;
    ULONG dpExtraDeviceLow;
    ULONG dpExtraBytes;
    ULONG rxPrepareStatus;
    ULONG rxRingDeviceLow;
    ULONG rxBuffersDeviceLow;
    ULONG rxPreparedCount;
    ULONG rxFirstDescriptor[2];
    ULONG rxLastDescriptor[2];
    ULONG wmiInitProbeStatus;
    ULONG wmiInitTxTail;
    ULONG wmiInitRxHead;
    ULONG wmiInitReceivedCount;
    ULONG wmiInitLastEventId;
    ULONG wmiInitFrameBytes;
    UCHAR wmiInitFrame[2048];
    ULONG postInitEventIds[8];
    ULONG httCeSetupStatus;
    ULONG httProbeStatus;
    ULONG httTxTail;
    ULONG httRxHead;
    ULONG httFrameBytes;
    UCHAR httFrame[256];
    ULONG httRxSetupStatus;
    ULONG httRxSetupTxTail;
    ULONG httRxProducer;
    ULONG httRxConsumer;
    ULONG wmiPostEchoStatus;
    ULONG wmiPostEchoTail;
    ULONG wmiPostEchoHead;
    ULONG wmiPostEchoBytes;
    UCHAR wmiPostEchoFrame[256];
    ULONG wmiCreditsAvailable;
    ULONG wmiCreditReports;
    ULONG wmiCreditParseErrors;
    ULONG vdevProbeStatus;
    ULONG vdevPdevId;
    ULONG vdevCreateTail;
    ULONG vdevDeleteTail;
    ULONG vdevLastEventId;
    ULONG vdevResponseBytes;
    UCHAR vdevResponse[128];
    ULONG postInitEventLengths[8];
    UCHAR postInitEvents[8][2048];
    ULONG scanProbeStatus;
    ULONG scanStarted;
    ULONG scanCompleted;
    ULONG scanReason;
    ULONG scanEvents;
    ULONG scanLastFrequency;
    ULONG scanListTail;
    ULONG scanStartTail;
    ULONG scanMgmtEvents;
    ULONG scanCapturedCount;
    ULONG scanFrameLengths[8];
    UCHAR scanFrames[8][512];
    ULONG preResetMhiStatus;
    ULONG preResetExecEnv;
    ULONG scanBuffersRecycled;
    ULONG scanFramesProcessed;
    ULONG httAuxStatus[3];
    ULONG httAuxTail[3];
    ULONG rxConsumerFinal;
    ULONG rxBuffersTouched;
    ULONG httObservedHead;
    ULONG httCapturedCount;
    ULONG httCapturedLengths[8];
    UCHAR httCapturedFrames[8][256];
    ULONG postEchoCapturedCount;
    ULONG postEchoLengths[4];
    UCHAR postEchoFrames[4][256];
    ULONG scanMgmtCapturedCount;
    ULONG scanMgmtLengths[4];
    UCHAR scanMgmtFrames[4][2048];
    ULONG ce2HoldStatus;
    ULONG ce2HoldMs;
    ULONG ce2HoldEvents;
    ULONG ce2HoldMgmtEvents;
    ULONG ce2HoldConsumer;
    ULONG ce2HoldProducer;
    ULONG ce2HoldEchoStatus;
    ULONG ce2HoldEchoTail;
    ULONG ce2HoldEchoReceived;
    ULONG vdevStartProbeStatus;
    ULONG vdevStartTxTail;
    ULONG vdevStartReceived;
    ULONG vdevStartFirmwareStatus;
    ULONG vdevStopProbeStatus;
    ULONG vdevStopTxTail;
    ULONG vdevStopReceived;
    ULONG vdevDeleteProbeStatus;
    ULONG vdevDeleteTxTail;
    ULONG vdevDeleteReceived;
    ULONG targetBeaconBytes;
    UCHAR targetBeacon[2048];
    ULONG peerCreateStatus;
    ULONG peerCreateTail;
    ULONG peerMapReceived;
    ULONG peerId;
    ULONG peerDeleteStatus;
    ULONG peerDeleteTail;
    ULONG peerDeleteReceived;
    ULONG rddmAssertFound;
    ULONG rddmAssertFunction;
    ULONG rddmAssertCaller;
    ULONG rddmAssertLine;
    ULONG privacyRedacted;
} NcmQmiWireEvidence;
C_ASSERT(FIELD_OFFSET(NcmQmiWireEvidence, privacyRedacted) == 59544);
C_ASSERT(sizeof(NcmQmiWireEvidence) == 59548);

// Full evidence dump of one boot probe on the real endpoint.
typedef struct {
    ULONG bar0[NcmProbeBar0Words];
    ULONG bhi[NcmProbeBhiWords];
    ULONG bhie[NcmProbeBhieWords];
    ULONG mhiCore[NcmProbeMhiCoreWords];
    ULONG attempts[NcmProbeScenarios][NcmProbeScenarioWords];
    ULONG final[NcmProbeFinalWords];
    ULONG mhi[NcmProbeMhiWords];
    ULONG command[NcmCommandWords];
    ULONG ipcr[NcmIpcrWords];
    ULONG qmiTrace[NcmQmiTraceWords];
} NcmProbeDump;

typedef struct NcmIpcrDiagnosticWorker NcmIpcrDiagnosticWorker;
// Invoked synchronously for a validated WMI beacon/probe response before its
// CE2 buffer is reposted. The callee must not retain the frame pointer. The
// caller owns the sink/context and keeps them alive through StopAndJoin.
typedef VOID (*NcmWmiBeaconSink)(PVOID context, const UCHAR *frame, ULONG bytes);
typedef struct NcmIpcrWorkerStats {
    ULONG revision;
    ULONG ce2Passes;
    ULONG ce2Completions;
    ULONG ce2Reposted;
    ULONG bssIndicated;
} NcmIpcrWorkerStats;
// Serialized PASSIVE_LEVEL caller must keep resources and all supplied
// buffers/flags alive until StopAndJoin returns. QMI-ready is not WDI-ready.
// On join failure the worker is retained and must not be freed by the caller.
// The optional completion callback runs on the worker thread as its final
// resource access, exactly once, before the thread terminates; it runs even
// when nobody joins, so it can release caller-held rundown protection.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmIpcrWorkerStart(NcmBootResources *resources, volatile LONG *stopFlag,
                            NcmProbeDump *dump, NcmQmiWireEvidence *wire,
                            NcmWmiBeaconSink beaconSink, PVOID sinkContext,
                            VOID (*completed)(PVOID), PVOID completedContext,
                            PKEVENT stationTxReady,
                            NcmIpcrDiagnosticWorker **result);
typedef VOID (*NcmWmiStationComplete)(PVOID context, NTSTATUS status);
typedef NDIS_STATUS (*NcmWmiStationSend)(PVOID context, const UCHAR *frame, ULONG bytes, ULONG exemption);
typedef VOID (*NcmWmiStationBatchSend)(PVOID context, NcmDpStationTxFrame *frames, ULONG count);
typedef enum { NcmStationTxCompleted, NcmStationRxReplay } NcmStationStatistic;
typedef struct {
    NDIS_STATUS (*start)(PVOID context, const UCHAR bssid[6], const NcmWdiAssocFrames *frames);
    NDIS_STATUS (*receive)(PVOID context, const UCHAR *frame, ULONG bytes);
    VOID (*flushReceive)(PVOID context);
    BOOLEAN (*receiveBeacons)(PVOID context);
    VOID (*serviceTx)(PVOID context, NcmWmiStationSend send, PVOID sendContext);
    BOOLEAN (*serviceTxBatch)(PVOID context, NcmWmiStationBatchSend send, PVOID sendContext);
    VOID (*authorize)(PVOID context);
    VOID (*record)(PVOID context, NcmStationStatistic statistic);
    NDIS_STATUS (*stop)(PVOID context);
    VOID (*disconnected)(PVOID context, const UCHAR bssid[6], ULONG reason);
} NcmWmiStationDatapath;
typedef enum {
    NcmStationCreate,
    NcmStationDelete,
    NcmStationScan,
    NcmStationConnect,
    NcmStationDisconnect,
    NcmStationReset
} NcmStationTask;

enum { NcmStationDisassociatedByHost = 7, NcmStationDisassociatedByReset = 60,
       NcmStationDisassociatedUnableToMaintain = 61 };
typedef struct {
    ULONG stage;
    ULONG dot11Status;
    ULONG aid;
    NTSTATUS exchangeStatus;
    NTSTATUS cleanupStatus;
} NcmStationAttempt;
// Accepts one station lifecycle command at a time. The callback runs once
// on the worker after success, failure, or cancellation during shutdown.
_IRQL_requires_max_(DISPATCH_LEVEL)
NTSTATUS NcmIpcrWorkerQueueStation(NcmIpcrDiagnosticWorker *worker,
                                  NcmStationTask task, const UCHAR *mac,
                                  ULONG scanTimeMs, const NcmWdiStationTarget *target,
                                  NcmStationAttempt *attempt,
                                  const NcmWmiStationDatapath *datapath,
                                  NcmWmiStationComplete complete, PVOID context);
_IRQL_requires_max_(DISPATCH_LEVEL)
VOID NcmIpcrWorkerAbortScan(NcmIpcrDiagnosticWorker *worker);
/* Caller holds the published worker alive across this synchronized copy. */
ULONG NcmIpcrWorkerCopyStationRules(NcmIpcrDiagnosticWorker *worker, UCHAR *buffer,
                                    ULONG capacity);
NTSTATUS NcmIpcrWorkerQueueKeys(NcmIpcrDiagnosticWorker *worker, const NcmWdiCcmpKeys *keys,
                               NcmWmiStationComplete complete, PVOID context);
VOID NcmIpcrWorkerCancelKeys(NcmIpcrDiagnosticWorker *worker);
// Nonblocking: STATUS_PENDING means running; STATUS_SUCCESS means *workerStatus
// is the completed thread's result. Caller serializes this with StopAndJoin.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmIpcrWorkerQuery(NcmIpcrDiagnosticWorker *worker,
                            NTSTATUS *workerStatus);
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmIpcrWorkerStopAndJoin(NcmIpcrDiagnosticWorker **owner,
                                  NTSTATUS *workerStatus,
                                  NcmIpcrWorkerStats *stats);
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmIpcrWorkerStopAndJoinTimed(NcmIpcrDiagnosticWorker **owner,
                                       NTSTATUS *workerStatus,
                                       NcmIpcrWorkerStats *stats, ULONG timeoutMs);
// The RDDM payload follows the order of its region table: the header
// (0x208 bytes), Q6-SFR (0x50), Q6-SRAM (0x400000), WLAON_DUMP (0x820) and
// then the three event trace buffers (ETB_SOC 0x4000, ETB_Q6 0x800,
// ETB_WCSS 0x8000). The trace buffers hold the firmware log that precedes
// the failure, so they are captured next to the crash context.
enum {
    NcmRddmHeaderBytes = 0x208,
    NcmRddmQ6SramOffset = 0x258,
    NcmRddmQ6WindowOffset = 0x2000,
    NcmRddmQ6WindowBytes = 0x10000,
    NcmRddmTraceOffset = 0x400258,
    NcmRddmTraceBytes = 0x820 + 0x4000 + 0x800 + 0x8000
};

typedef struct {
    ULONG status;
    ULONG environment;
    ULONG mhiStatus;
    ULONG rxStatus;
    ULONG token;
    ULONG bhiError;
    ULONG headerBytes;
    UCHAR header[8192];
    ULONG q6Bytes;
    UCHAR q6[NcmRddmQ6WindowBytes];
    ULONG traceBytes;
    UCHAR trace[NcmRddmTraceBytes];
} NcmRddmEvidence;

// Boot through QMI only; never indicates WDI readiness. Caller owns resources
// on every return and must serialize its lifetime, stop any worker, and use
// the appropriate ownership-aware release or confirmed-reset shutdown.
// Evidence buffers are initialized here and may contain sensitive raw data;
// the caller must redact before persistence and keep them alive during use.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmBootResourcesBringupQmi(NcmBootResources *resources,
                                    PDEVICE_OBJECT pdo, PDRIVER_OBJECT driver,
                                    volatile LONG *stopFlag, NcmProbeDump *dump,
                                    NcmRddmEvidence *rddm,
                                    NcmQmiWireEvidence *wire, BOOLEAN reserveWlfwArena);

// Diagnostic WMI/HTT setup, scan and vdev cycle; not a persistent WDI service.
// Caller must serialize all access and must not have an IPCR worker active.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmBootResourcesProbeWmi(NcmBootResources *resources,
                                  volatile LONG *stopFlag, NcmProbeDump *dump,
                                  NcmQmiWireEvidence *wire, BOOLEAN quickStartup);

enum {
    NcmProbeFinalStatus = 0,
    NcmProbeFinalResetStatus,
    NcmProbeFinalBuffersReleased,
    NcmProbeFinalBhiOffset,
    NcmProbeFinalBhieOffset,
    NcmProbeFinalWindowConsistency,
    NcmProbeFinalMhiCtrl,
    NcmProbeFinalMhiStatus,
    NcmProbeFinalExecEnv,
    NcmProbeFinalMhiResetWait,
    NcmProbeFinalProfile,
    NcmProbeFinalScenarios,
    NcmProbeFinalSblOk,
    NcmProbeFinalBhieOk,
    NcmProbeFinalVectorLow,
    NcmProbeFinalVectorHigh,
    NcmProbeFinalVectorBytes,
    NcmProbeFinalInitMhiCtrl,
    NcmProbeFinalInitMhiStatus,
    NcmProbeFinalInitExecEnv,
    NcmProbeFinalInitBhiStatus,
    NcmProbeFinalBhieVectorLow,
    NcmProbeFinalBhieVectorSize,
    NcmProbeFinalBhieStatus
};

// Runs the scripted boot sequence against the real endpoint: every scenario
// performs a Qualcomm power-on, downloads the SBL and then tries the BHIe
// firmware vector with a different post-SBL sequencing. Buffers stay owned
// by the host until a reset proves the endpoint stopped, so no ownership is
// invented.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmRunBootProbe(NDIS_HANDLE adapter, PDEVICE_OBJECT pdo,
                          PDRIVER_OBJECT driver, volatile LONG *stopFlag,
                          volatile LONG *removed,
                          NcmProbeDump *dump, NcmRddmEvidence *rddm,
                          NcmQmiWireEvidence *wire);
