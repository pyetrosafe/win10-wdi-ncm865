#include "bootimage.h"
#include <bcrypt.h>

// Pin the images from the matching OEM packages and the upstream NCM865
// firmware directory. The device still authenticates the image at boot.
static const struct {
    ULONG length;
    UCHAR sha256[32];
} NcmKnownBootImages[] = {
    { 0x5cd040, { // MSI 3.1.0.1430
        0x78,0x4c,0x07,0xfc,0x99,0x81,0x33,0xf1,0x14,0x83,0x61,0x73,0xd7,0xb4,0x30,0x0f,
        0xe1,0x89,0x8e,0x22,0xea,0x34,0x70,0x74,0xc2,0x33,0x87,0xec,0x0b,0x24,0xfe,0x27
    } },
    { 0x5d1040, { // Microsoft Update Catalog 3.1.0.1647
        0xe6,0x7a,0x2a,0x3c,0xfb,0x14,0x42,0xc8,0x97,0xe1,0xbb,0x96,0xf4,0x82,0x50,0x88,
        0x80,0xcc,0xe5,0xc7,0xf5,0xe9,0x82,0xe9,0x78,0x85,0xc6,0xf1,0x24,0xfb,0x21,0x79
    } },
    { 0x5b9040, { // Microsoft Update Catalog 3.0.0.909
        0x59,0x77,0x17,0xf0,0x75,0xa5,0x25,0x9e,0x53,0x99,0x7c,0xb8,0xa9,0x45,0x26,0xa3,
        0x73,0xdc,0x8d,0x99,0xb1,0xc8,0xce,0xad,0x8a,0x83,0x82,0x43,0x38,0xa8,0x5f,0x7a
    } },
    { 0x5d4040, { // linux-firmware: ath12k/WCN7850/hw2.0/ncm865/amss.bin
        0xff,0xbc,0xcc,0xbd,0xfb,0x19,0x40,0x2b,0x73,0x41,0x32,0x54,0x4d,0x30,0xc4,0xc6,
        0xdd,0x94,0x0e,0x71,0xfe,0x6c,0x53,0x0a,0xc1,0x1e,0x9c,0x6f,0x49,0x4b,0x34,0x77
    } }
};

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
    UCHAR digest[sizeof(NcmKnownBootImages[0].sha256)];
    ULONG imageBytes = 0;
    ULONG index;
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
    for (index = 0; index < RTL_NUMBER_OF(NcmKnownBootImages); ++index) {
        if (info.EndOfFile.QuadPart == NcmKnownBootImages[index].length) {
            imageBytes = NcmKnownBootImages[index].length;
            break;
        }
    }
    if (!imageBytes) {
        status = STATUS_INVALID_IMAGE_FORMAT;
        goto done;
    }
    bytes = ExAllocatePool2(POOL_FLAG_PAGED, imageBytes, 'ImcN');
    if (!bytes) {
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto done;
    }
    status = ZwReadFile(file, NULL, NULL, NULL, &io, bytes, imageBytes, NULL, NULL);
    if (!NT_SUCCESS(status))
        goto done;
    if (io.Information != imageBytes) {
        status = STATUS_END_OF_FILE;
        goto done;
    }
    status = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, NULL, 0, bytes, imageBytes,
                         digest, sizeof(digest));
    if (NT_SUCCESS(status) &&
        RtlCompareMemory(digest, NcmKnownBootImages[index].sha256, sizeof(digest)) != sizeof(digest))
        status = STATUS_IMAGE_CHECKSUM_MISMATCH;
    if (NT_SUCCESS(status)) {
        *image = bytes;
        *length = imageBytes;
        bytes = NULL;
    }
done:
    ZwClose(file);
    if (bytes)
        NcmReleaseBootImage(bytes);
    return status;
}
