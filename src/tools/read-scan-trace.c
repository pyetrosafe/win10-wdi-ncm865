#define UNICODE
#define _UNICODE
#include <windows.h>
#include <evntrace.h>
#include <evntcons.h>
#include <objbase.h>
#include <stdio.h>
#include <wchar.h>
#include <wlanapi.h>

static const GUID NcmProvider =
    {0xa12f8651, 0xa479, 0x4c98, {0x81, 0x7c, 0x19, 0x8a, 0x65, 0x54, 0x32, 0x11}};
static const GUID AutoConfigProvider =
    {0x9580d7dd, 0x0379, 0x4658, {0x98, 0x70, 0xd5, 0xbe, 0x7d, 0x52, 0xd6, 0xde}};
static const GUID NativeWifiProvider =
    {0x0bd3506a, 0x9030, 0x4f76, {0x9b, 0x88, 0x3e, 0x8f, 0xe1, 0xf7, 0xcf, 0xb6}};
static const GUID NdisProvider =
    {0xcdead503, 0x17f5, 0x4a3e, {0xb7, 0xae, 0xdf, 0x8c, 0xc2, 0x90, 0x2e, 0xb9}};
static const GUID WdiWppProvider =
    {0x21ba7b61, 0x05f8, 0x41f1, {0x90, 0x48, 0xc0, 0x94, 0x93, 0xdc, 0xfe, 0x38}};
// The message GUID identifies the scan trace format in the Windows 10 WdiWiFi PDB.
static const GUID WdiScanMessage =
    {0xd5aa8c1b, 0x7090, 0x3a2e, {0xd1, 0x7f, 0x3a, 0xbe, 0xbb, 0x22, 0x4d, 0x8f}};
static const GUID WdiConnectMessage =
    {0x19d5fc0b, 0xfd9e, 0x3153, {0x03, 0x76, 0x49, 0xb9, 0x6c, 0x78, 0xe7, 0x62}};

typedef struct {
    GUID interfaceId;
    BOOL connect;
} TraceTarget;

static void OnWdiScanMessage(USHORT id)
{
    const char *message;
    switch (id) {
    case 35: message = "child-started"; break;
    case 36: message = "child-already-cancelled"; break;
    case 41: message = "task-start-failed"; break;
    case 71: message = "queue-child"; break;
    case 77: message = "child-completed"; break;
    case 81: message = "oid-timed-out"; break;
    case 95: message = "cancel-child"; break;
    default: return;
    }
    printf("wdi-scan %s event=%u\n", message, id);
    fflush(stdout);
}

static void OnWdiConnectMessage(USHORT id)
{
    const char *message;
    switch (id) {
    case 131: message = "task-completed"; break;
    case 150: message = "candidate-selection-failed"; break;
    case 151: message = "no-candidates"; break;
    case 152: message = "potential-candidates"; break;
    case 154: message = "scan-required"; break;
    case 162: message = "attempts-exhausted"; break;
    case 164: message = "candidate-update-failed"; break;
    case 170: message = "usable-candidates"; break;
    case 174: message = "no-usable-candidates"; break;
    case 191: message = "scan-start-failed"; break;
    case 273: message = "task-parameters-failed"; break;
    case 274: case 275: case 283: message = "task-tlv-failed"; break;
    case 286: case 287: message = "task-init-failed"; break;
    case 291: message = "task-start-failed"; break;
    case 331: message = "task-async-failed"; break;
    default: return;
    }
    printf("wdi-connect %s event=%u\n", message, id);
    fflush(stdout);
}

static void OnWindowsEvent(const EVENT_RECORD *event, const TraceTarget *target)
{
    const GUID *provider = &event->EventHeader.ProviderId;
    const BYTE *data = event->UserData;
    USHORT id = event->EventHeader.EventDescriptor.Id;
    ULONG pointerBytes = event->EventHeader.Flags & EVENT_HEADER_FLAG_32_BIT_HEADER ? 4 : 8;
    ULONG guidOffset = 0, statusOffset = 0;
    ULONG status, oid = 0;
    GUID interfaceId;

    if (IsEqualGUID(provider, &AutoConfigProvider) && (id == 20022 || id == 20023)) {
        if (id == 20023)
            statusOffset = sizeof(GUID);
    } else if (IsEqualGUID(provider, &NativeWifiProvider) && id == 10002) {
        guidOffset = pointerBytes;
        statusOffset = guidOffset + sizeof(GUID);
    } else if (IsEqualGUID(provider, &NdisProvider) && id == 10101) {
        statusOffset = sizeof(GUID) + sizeof(ULONG) + sizeof(ULONGLONG) +
                       pointerBytes + sizeof(ULONG);
        if (event->UserDataLength != statusOffset + 2 * sizeof(ULONG))
            return;
        CopyMemory(&oid, data + statusOffset + sizeof(ULONG), sizeof(oid));
        if (oid != 0xe4400004 && (!target->connect || (oid & 0xff000000u) != 0xe4000000u))
            return;
    } else {
        return;
    }
    if (event->UserDataLength < guidOffset + sizeof(GUID) ||
        (statusOffset && event->UserDataLength < statusOffset + sizeof(status)))
        return;
    CopyMemory(&interfaceId, data + guidOffset, sizeof(interfaceId));
    if (!IsEqualGUID(&interfaceId, &target->interfaceId))
        return;
    if (!statusOffset) {
        printf("windows-scan-start event=%u\n", id);
    } else {
        CopyMemory(&status, data + statusOffset, sizeof(status));
        if (oid && target->connect)
            printf("windows-oid oid=0x%08lx status=0x%08lx\n", oid, status);
        else
            printf("windows-scan event=%u status=0x%08lx\n", id, status);
    }
    fflush(stdout);
}

static VOID WINAPI OnEvent(PEVENT_RECORD event)
{
    static const char *const names[] = {
        "unknown", "scan-oid", "scan-rejected", "scan-published",
        "scan-firmware", "scan-result", "scan-indicated", "scan-abort", "reo-receive", "reo-eapol",
        "scan-channel", "connect-oid", "connect-complete", "vdev-start-response", "vdev-start-timeout",
        "auth-exchange", "assoc-exchange", "mgmt-tx-completion", "wdi-eapol", "station-cleanup",
        "htt-peer-event", "peer-delete-timeout", "htt-peer-confirmed", "station-tx-release",
        "station-tx-result", "station-tx-cursors", "station-tx-bank", "station-tx-prepare",
        "tal-receive-prepare", "tal-receive-indicate", "tal-send", "tal-peer-start", "tal-peer-stop",
        "station-link-closed", "station-oid", "station-rx-policy", "tal-tx-descriptors", "tal-tx-callbacks",
        "station-key", "station-key-request", "station-authorize", "station-peer-lost", "station-tx-completed",
        "station-tx-stats", "scan-vht80", "scan-vht80-restriction", "station-ht20-sgi",
        "scan-reg-domain", "scan-vht80-policy", "scan-11d-probe", "scan-11d-stop", "scan-11d-last",
        "scan-region-reply", "scan-region-country", "scan-region-vht80", "station-tx-service",
        "station-rx-submit", "station-rx-refill", "station-vht-ampdu", "station-vht-sgi80",
        "station-tx-queue-age", "station-vht-mcs", "station-rx-validate",
        "station-rx-discard", "station-rx-ring", "station-rx-indication", "station-rx-retry",
        "station-tx-drain"
    };
    ULONG values[2];
    USHORT id = event->EventHeader.EventDescriptor.Id;
    if ((event->EventHeader.Flags & EVENT_HEADER_FLAG_TRACE_MESSAGE) &&
        IsEqualGUID(&event->EventHeader.ProviderId, &WdiScanMessage)) {
        OnWdiScanMessage(id);
        return;
    }
    if ((event->EventHeader.Flags & EVENT_HEADER_FLAG_TRACE_MESSAGE) &&
        IsEqualGUID(&event->EventHeader.ProviderId, &WdiConnectMessage)) {
        OnWdiConnectMessage(id);
        return;
    }
    if (!IsEqualGUID(&event->EventHeader.ProviderId, &NcmProvider)) {
        if (event->UserContext && event->UserData)
            OnWindowsEvent(event, event->UserContext);
        return;
    }
    if (event->EventHeader.EventDescriptor.Version != 1 ||
        event->UserDataLength != sizeof(values) || !event->UserData)
        return;
    CopyMemory(values, event->UserData, sizeof(values));
    printf("%s status=0x%08lx detail=0x%08lx\n",
           id < ARRAYSIZE(names) ? names[id] : names[0], values[0], values[1]);
    fflush(stdout);
}

static DWORD WINAPI ConsumeTrace(PVOID context)
{
    return ProcessTrace(context, 1, NULL, NULL);
}

static DWORD ConnectSavedProfile(HANDLE wlan, const GUID *target, const WCHAR *requested)
{
    WLAN_PROFILE_INFO_LIST *profiles = NULL;
    WLAN_CONNECTION_PARAMETERS parameters = {0};
    DWORD i, status = WlanGetProfileList(wlan, target, NULL, &profiles);
    if (status != ERROR_SUCCESS)
        return status;

    for (i = 0; i < profiles->dwNumberOfItems; ++i) {
        const WCHAR *name = profiles->ProfileInfo[i].strProfileName;
        if (wcscmp(name, requested) == 0) {
            parameters.strProfile = name;
            break;
        }
        if (!parameters.strProfile && CompareStringOrdinal(name, -1, requested, -1, TRUE) == CSTR_EQUAL)
            parameters.strProfile = name;
    }
    if (parameters.strProfile) {
        parameters.wlanConnectionMode = wlan_connection_mode_profile;
        parameters.dot11BssType = dot11_BSS_type_infrastructure;
        status = WlanConnect(wlan, target, &parameters, NULL);
    } else {
        status = ERROR_NOT_FOUND;
    }
    WlanFreeMemory(profiles);
    return status;
}

static int RunWithHostTrace(GUID *target, BOOL wpp, const WCHAR *profile)
{
    struct {
        EVENT_TRACE_PROPERTIES properties;
        WCHAR name[48];
    } config = {0};
    EVENT_TRACE_LOGFILEW log = {0};
    TraceTarget filter = {*target, profile != NULL};
    TRACEHANDLE session = 0, trace = INVALID_PROCESSTRACE_HANDLE;
    HANDLE reader = NULL, wlan = NULL;
    ULONG status, wlanVersion;
    int result = 1;

    swprintf_s(config.name, ARRAYSIZE(config.name), L"Ncm865HostScan-%lu",
               GetCurrentProcessId());
    config.properties.Wnode.BufferSize = sizeof(config);
    config.properties.Wnode.Flags = WNODE_FLAG_TRACED_GUID;
    config.properties.Wnode.ClientContext = 1;
    config.properties.LogFileMode = EVENT_TRACE_REAL_TIME_MODE;
    config.properties.LoggerNameOffset = sizeof(config.properties);
    status = StartTraceW(&session, config.name, &config.properties);
    if (status != ERROR_SUCCESS) {
        fprintf(stderr, "StartTrace: %lu\n", status);
        return 1;
    }
    status = EnableTraceEx2(session, &AutoConfigProvider, EVENT_CONTROL_CODE_ENABLE_PROVIDER,
                            TRACE_LEVEL_INFORMATION, 0x24, 0, 0, NULL);
    if (status == ERROR_SUCCESS)
        status = EnableTraceEx2(session, &NativeWifiProvider, EVENT_CONTROL_CODE_ENABLE_PROVIDER,
                                TRACE_LEVEL_INFORMATION, 0x22, 0, 0, NULL);
    if (status == ERROR_SUCCESS)
        status = EnableTraceEx2(session, &NdisProvider, EVENT_CONTROL_CODE_ENABLE_PROVIDER,
                                TRACE_LEVEL_VERBOSE, 1, 0, 0, NULL);
    if (status == ERROR_SUCCESS)
        status = EnableTraceEx2(session, &NcmProvider, EVENT_CONTROL_CODE_ENABLE_PROVIDER,
                                TRACE_LEVEL_INFORMATION, 1, 0, 0, NULL);
    if (status == ERROR_SUCCESS && wpp)
        status = EnableTraceEx2(session, &WdiWppProvider, EVENT_CONTROL_CODE_ENABLE_PROVIDER,
                                TRACE_LEVEL_VERBOSE, 0xffffffff, 0, 0, NULL);
    if (status != ERROR_SUCCESS) {
        fprintf(stderr, "EnableTraceEx2: %lu\n", status);
        goto finish;
    }
    log.LoggerName = config.name;
    log.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD;
    log.EventRecordCallback = OnEvent;
    log.Context = &filter;
    trace = OpenTraceW(&log);
    if (trace == INVALID_PROCESSTRACE_HANDLE)
        goto finish;
    reader = CreateThread(NULL, 0, ConsumeTrace, &trace, 0, NULL);
    if (!reader)
        goto finish;
    status = WlanOpenHandle(2, NULL, &wlanVersion, &wlan);
    if (status == ERROR_SUCCESS) {
        status = profile ? ConnectSavedProfile(wlan, target, profile)
                         : WlanScan(wlan, target, NULL, NULL, NULL);
    }
    printf("%s result=%lu\n", profile ? "WlanConnect" : "WlanScan", status);
    if (status == ERROR_SUCCESS) {
        Sleep(12000);
        result = 0;
    }

 finish:
    if (wlan)
        WlanCloseHandle(wlan, NULL);
    status = ControlTraceW(session, config.name, &config.properties, EVENT_TRACE_CONTROL_STOP);
    if (status != ERROR_SUCCESS && reader)
        (void)CloseTrace(trace);
    if (reader) {
        WaitForSingleObject(reader, INFINITE);
        CloseHandle(reader);
    }
    if (trace != INVALID_PROCESSTRACE_HANDLE && (status == ERROR_SUCCESS || !reader))
        CloseTrace(trace);
    return result;
}

static int QueryWpa2Connection(const GUID *interfaceId, const wchar_t *ssid)
{
    HANDLE wlan = NULL;
    DWORD version, bytes = 0, status;
    WLAN_CONNECTION_ATTRIBUTES *connection = NULL;
    const DOT11_SSID *network;
    wchar_t name[DOT11_SSID_MAX_LENGTH];
    int length;
    BOOL connected = FALSE;
    BOOL matches = FALSE;
    BOOL wpa2 = FALSE;
    status = WlanOpenHandle(2, NULL, &version, &wlan);
    if (status == ERROR_SUCCESS) {
        status = WlanQueryInterface(wlan, interfaceId, wlan_intf_opcode_current_connection,
                                    NULL, &bytes, (PVOID *)&connection, NULL);
    }
    if (status == ERROR_SUCCESS && bytes >= sizeof(*connection)) {
        connected = connection->isState == wlan_interface_state_connected;
        network = &connection->wlanAssociationAttributes.dot11Ssid;
        if (network->uSSIDLength && network->uSSIDLength <= DOT11_SSID_MAX_LENGTH) {
            length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                (const char *)network->ucSSID, (int)network->uSSIDLength, name, ARRAYSIZE(name));
            matches = length && CompareStringOrdinal(name, length, ssid, lstrlenW(ssid), TRUE) == CSTR_EQUAL;
        }
        wpa2 = connection->wlanSecurityAttributes.bSecurityEnabled &&
               connection->wlanSecurityAttributes.dot11AuthAlgorithm == DOT11_AUTH_ALGO_RSNA_PSK &&
               connection->wlanSecurityAttributes.dot11CipherAlgorithm == DOT11_CIPHER_ALGO_CCMP;
    }
    if (connection)
        WlanFreeMemory(connection);
    if (wlan)
        WlanCloseHandle(wlan, NULL);
    printf("wlan-connected=%d ssid-match=%d wpa2-ccmp=%d query-status=%lu\n",
           connected, matches, wpa2, status);
    return connected && matches && wpa2 ? 0 : 1;
}

int wmain(int argc, wchar_t **argv)
{
    EVENT_TRACE_LOGFILEW log = {0};
    TRACEHANDLE trace;
    ULONG status;
    TraceTarget target = {0};
    if (argc == 3 &&
        (wcscmp(argv[1], L"--host") == 0 || wcscmp(argv[1], L"--host-wpp") == 0) &&
        SUCCEEDED(CLSIDFromString(argv[2], &target.interfaceId)))
        return RunWithHostTrace(&target.interfaceId, wcscmp(argv[1], L"--host-wpp") == 0, NULL);
    if (argc == 4 && wcscmp(argv[1], L"--connect-wpp") == 0 &&
        SUCCEEDED(CLSIDFromString(argv[2], &target.interfaceId)))
        return RunWithHostTrace(&target.interfaceId, TRUE, argv[3]);
    if (argc == 4 && wcscmp(argv[1], L"--connected") == 0 &&
        SUCCEEDED(CLSIDFromString(argv[2], &target.interfaceId)))
        return QueryWpa2Connection(&target.interfaceId, argv[3]);
    if (argc == 4 && wcscmp(argv[1], L"--live") == 0 &&
        SUCCEEDED(CLSIDFromString(argv[3], &target.interfaceId))) {
        log.LoggerName = argv[2];
        log.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME;
        log.Context = &target;
    } else if (argc == 2) {
        log.LogFileName = argv[1];
    } else {
        fputs("usage: read-scan-trace trace.etl | --host {interface-guid} | "
              "--host-wpp {interface-guid} | --live logger {interface-guid} | "
              "--connect-wpp {interface-guid} profile | --connected {interface-guid} ssid\n", stderr);
        return 2;
    }
    log.ProcessTraceMode |= PROCESS_TRACE_MODE_EVENT_RECORD;
    log.EventRecordCallback = OnEvent;
    trace = OpenTraceW(&log);
    if (trace == INVALID_PROCESSTRACE_HANDLE) {
        fprintf(stderr, "OpenTrace: %lu\n", GetLastError());
        return 1;
    }
    status = ProcessTrace(&trace, 1, NULL, NULL);
    CloseTrace(trace);
    if (status != ERROR_SUCCESS) {
        fprintf(stderr, "ProcessTrace: %lu\n", status);
        return 1;
    }
    return 0;
}
