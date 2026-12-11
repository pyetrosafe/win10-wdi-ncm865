#include "bootimage.h"
#include <bcrypt.h>

// This port implements the transfer layout of the 3.1.0.1430 package.
static const UCHAR expectedSha256[32] = {
    0x78,0x4c,0x07,0xfc,0x99,0x81,0x33,0xf1,0x14,0x83,0x61,0x73,0xd7,0xb4,0x30,0x0f,
    0xe1,0x89,0x8e,0x22,0xea,0x34,0x70,0x74,0xc2,0x33,0x87,0xec,0x0b,0x24,0xfe,0x27
};
enum { ImageBytes = 0x5cd040 };

VOID NcmReleaseBootImage(PVOID image)
{
    ExFreePoolWithTag(image, 'ImcN');
}

_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmLoadBootImage(PDRIVER_OBJECT driver, PVOID *image, PULONG length)
{
    UNICODE_STRING name = RTL_CONSTANT_STRING(L"wlanfw20.mbn");
    OBJECT_ATTRIBUTES attrs;
    IO_STATUS_BLOCK io;
    FILE_STANDARD_INFORMATION info;
    HANDLE directory, file;
    PUCHAR bytes = NULL;
    UCHAR digest[sizeof(expectedSha256)];
    NTSTATUS status;

    *image = NULL;
    *length = 0;
    status = IoGetDriverDirectory(driver, DriverDirectoryImage, 0, &directory);
    if (!NT_SUCCESS(status))
        return status;
    InitializeObjectAttributes(&attrs, &name, OBJ_KERNEL_HANDLE | OBJ_CASE_INSENSITIVE,
                               directory, NULL);
    status = ZwOpenFile(&file, FILE_READ_DATA | FILE_READ_ATTRIBUTES | SYNCHRONIZE,
                        &attrs, &io, FILE_SHARE_READ,
                        FILE_NON_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT);
    ZwClose(directory);
    if (!NT_SUCCESS(status))
        return status;

    status = ZwQueryInformationFile(file, &io, &info, sizeof(info), FileStandardInformation);
    if (!NT_SUCCESS(status))
        goto done;
    if (info.EndOfFile.QuadPart != ImageBytes) {
        status = STATUS_INVALID_IMAGE_FORMAT;
        goto done;
    }
    bytes = ExAllocatePool2(POOL_FLAG_PAGED, ImageBytes, 'ImcN');
    if (!bytes) {
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto done;
    }
    status = ZwReadFile(file, NULL, NULL, NULL, &io, bytes, ImageBytes, NULL, NULL);
    if (!NT_SUCCESS(status))
        goto done;
    if (io.Information != ImageBytes) {
        status = STATUS_END_OF_FILE;
        goto done;
    }
    status = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, NULL, 0, bytes, ImageBytes,
                        digest, sizeof(digest));
    if (NT_SUCCESS(status) && RtlCompareMemory(digest, expectedSha256, sizeof(digest)) != sizeof(digest))
        status = STATUS_IMAGE_CHECKSUM_MISMATCH;
    if (NT_SUCCESS(status)) {
        *image = bytes;
        *length = ImageBytes;
        bytes = NULL;
    }
done:
    ZwClose(file);
    if (bytes)
        NcmReleaseBootImage(bytes);
    return status;
}
