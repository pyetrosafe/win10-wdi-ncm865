#include "wlfwfile.h"
#include <bcrypt.h>

// The regulatory database is the upstream board-2.bin bus=pci entry; board
// data and M3 remain pinned to the OEM package for this diagnostic.
// qcwlan64.sys picks them up from the driver directory and the firmware
// authenticates none of them, so a wrong board data file would be accepted
// by the endpoint and break the radio calibration.
static const struct {
    const WCHAR *name;
    ULONG length;
    UCHAR sha256[32];
} NcmWlfwFiles[NcmWlfwFileCount] = {
    { L"regdb.bin", 24310, {
        0xad,0xa3,0xf3,0x1b,0x2e,0x57,0xaf,0x3e,0x7a,0x9a,0xfd,0x3e,0xab,0x7b,0x26,0xa8,
        0x06,0x7a,0x01,0x32,0xcb,0xad,0x32,0x12,0xe0,0x2b,0xb3,0xf1,0xf2,0x18,0xc4,0x59
    } },
    { L"bdwlan_wcn785x_2p0_ncm865.elf", 88780, {
        0xb8,0xde,0x30,0x66,0x25,0x7a,0xfb,0x7d,0xf4,0x90,0x5c,0x46,0x49,0xa8,0xb9,0xae,
        0x62,0xcd,0x54,0x39,0xf2,0x5f,0xf9,0x1c,0xed,0xf2,0x4a,0x38,0xb7,0xa2,0x68,0xd0
    } },
    { L"phy_ucode20.elf", 299660, {
        0xff,0x40,0xc5,0x75,0x56,0xc2,0xfa,0xc5,0x52,0xac,0x19,0x2c,0x6e,0x2a,0xd5,0x96,
        0x89,0xfd,0x8f,0x50,0xc9,0xf9,0xbc,0xc9,0x97,0xd1,0x36,0x23,0xc2,0xbc,0xee,0x86
    } }
};

NTSTATUS NcmLoadWlfwFile(PDRIVER_OBJECT driver, ULONG which,
                         NcmFirmwareFile *file)
{
    UNICODE_STRING name;
    OBJECT_ATTRIBUTES attrs;
    IO_STATUS_BLOCK io;
    FILE_STANDARD_INFORMATION info;
    HANDLE directory, handle;
    PUCHAR bytes = NULL;
    UCHAR digest[sizeof(NcmWlfwFiles[0].sha256)];
    NTSTATUS status;

    if (!file || which >= RTL_NUMBER_OF(NcmWlfwFiles))
        return STATUS_INVALID_PARAMETER;
    file->bytes = NULL;
    file->length = 0;

    RtlInitUnicodeString(&name, NcmWlfwFiles[which].name);
    status = IoGetDriverDirectory(driver, DriverDirectoryImage, 0, &directory);
    if (!NT_SUCCESS(status))
        return status;
    InitializeObjectAttributes(&attrs, &name, OBJ_KERNEL_HANDLE | OBJ_CASE_INSENSITIVE,
                               directory, NULL);
    status = ZwOpenFile(&handle, FILE_READ_DATA | FILE_READ_ATTRIBUTES | SYNCHRONIZE,
                        &attrs, &io, FILE_SHARE_READ,
                        FILE_NON_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT);
    ZwClose(directory);
    if (!NT_SUCCESS(status))
        return status;

    status = ZwQueryInformationFile(handle, &io, &info, sizeof(info),
                                    FileStandardInformation);
    if (!NT_SUCCESS(status))
        goto done;
    if (info.EndOfFile.QuadPart != (LONGLONG)NcmWlfwFiles[which].length) {
        status = STATUS_INVALID_IMAGE_FORMAT;
        goto done;
    }
    bytes = ExAllocatePool2(POOL_FLAG_PAGED, NcmWlfwFiles[which].length, 'fWlN');
    if (!bytes) {
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto done;
    }
    status = ZwReadFile(handle, NULL, NULL, NULL, &io, bytes,
                        NcmWlfwFiles[which].length, NULL, NULL);
    if (!NT_SUCCESS(status))
        goto done;
    if (io.Information != (ULONG)NcmWlfwFiles[which].length) {
        status = STATUS_END_OF_FILE;
        goto done;
    }
    status = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, NULL, 0, bytes,
                         NcmWlfwFiles[which].length, digest, sizeof(digest));
    if (!NT_SUCCESS(status))
        goto done;
    if (RtlCompareMemory(digest, NcmWlfwFiles[which].sha256, sizeof(digest)) !=
        sizeof(digest)) {
        status = STATUS_IMAGE_CHECKSUM_MISMATCH;
        goto done;
    }
    file->bytes = bytes;
    file->length = NcmWlfwFiles[which].length;
    bytes = NULL;
done:
    ZwClose(handle);
    if (bytes)
        ExFreePoolWithTag(bytes, 'fWlN');
    return status;
}

VOID NcmReleaseWlfwFile(NcmFirmwareFile *file)
{
    if (!file)
        return;
    if (file->bytes)
        ExFreePoolWithTag(file->bytes, 'fWlN');
    file->bytes = NULL;
    file->length = 0;
}
