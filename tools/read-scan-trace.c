#define UNICODE
#define _UNICODE
#include <windows.h>
#include <evntrace.h>
#include <evntcons.h>
#include <stdio.h>

static const GUID NcmProvider =
    {0xa12f8651, 0xa479, 0x4c98, {0x81, 0x7c, 0x19, 0x8a, 0x65, 0x54, 0x32, 0x11}};

static VOID WINAPI OnEvent(PEVENT_RECORD event)
{
    static const char *const names[] = {
        "unknown", "scan-oid", "scan-rejected", "scan-published",
        "scan-firmware", "scan-result", "scan-indicated", "scan-abort"
    };
    ULONG values[2];
    USHORT id = event->EventHeader.EventDescriptor.Id;
    if (!IsEqualGUID(&event->EventHeader.ProviderId, &NcmProvider) ||
        event->EventHeader.EventDescriptor.Version != 1 ||
        event->UserDataLength != sizeof(values) || !event->UserData)
        return;
    CopyMemory(values, event->UserData, sizeof(values));
    printf("%s status=0x%08lx detail=0x%08lx\n",
           id < ARRAYSIZE(names) ? names[id] : names[0], values[0], values[1]);
}

int wmain(int argc, wchar_t **argv)
{
    EVENT_TRACE_LOGFILEW log = {0};
    TRACEHANDLE trace;
    ULONG status;
    if (argc != 2) {
        fputs("usage: read-scan-trace trace.etl\n", stderr);
        return 2;
    }
    log.LogFileName = argv[1];
    log.ProcessTraceMode = PROCESS_TRACE_MODE_EVENT_RECORD;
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
