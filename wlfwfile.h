#pragma once
#include <ntddk.h>

// The WLFW handshake needs three files besides the firmware image itself:
// the regulatory database, the board data and the M3 (PHY) firmware. The OEM
// package installs all of them next to the driver, the same way
// qcwlan64.sys expects them.
enum {
    NcmWlfwRegdbFile = 0,
    NcmWlfwBoardFile,
    NcmWlfwM3File,
    NcmWlfwFileCount
};

typedef struct {
    PVOID bytes;
    ULONG length;
} NcmFirmwareFile;

// Loads one of the pinned auxiliary files from the driver directory. Only
// the blobs of the matching OEM package are accepted, so a wrong board data
// file can never reach the firmware.
_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmLoadWlfwFile(PDRIVER_OBJECT driver, ULONG which,
                         NcmFirmwareFile *file);

_IRQL_requires_(PASSIVE_LEVEL)
VOID NcmReleaseWlfwFile(NcmFirmwareFile *file);
