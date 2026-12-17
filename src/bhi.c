#include "bhi.h"
#include "firmware.h"

enum {
    BhiImageLow = 0x08, BhiImageHigh = 0x0c, BhiImageBytes = 0x10,
    BhiDoorbell = 0x18, BhiEnvironment = 0x28, BhiStatus = 0x2c,
    BhiSequenceMask = 0x3fffffff, BhiTimeoutMs = 15500
};

static NTSTATUS Read(const NcmBhiIo *io, ULONG offset, ULONG *value)
{
    NTSTATUS status;
    if (io->stopping(io->context))
        return STATUS_CANCELLED;
    status = io->read(io->context, offset, value);
    if (status == STATUS_SUCCESS && *value == MAXULONG)
        return STATUS_DEVICE_NOT_CONNECTED;
    return status;
}

static NTSTATUS Write(const NcmBhiIo *io, ULONG offset, ULONG value)
{
    if (io->stopping(io->context))
        return STATUS_CANCELLED;
    return io->write(io->context, offset, value);
}

NTSTATUS NcmBhiTransferSbl(const PCI_COMMON_CONFIG *pci, const NcmBootDma *dma,
                           const NcmBhiIo *io, NcmBhiOwnership *ownership)
{
    ULONG value, sequence, imageBytes;
    ULONGLONG address, start;
    ULONGLONG timeout;
    NTSTATUS status;
    if (!pci || !dma || !ownership || !io || !io->read || !io->write ||
        !io->timeMs || !io->waitMs || !io->stopping)
        return STATUS_INVALID_PARAMETER;
    if (*ownership != NcmBhiHostOwned)
        return STATUS_INVALID_DEVICE_STATE;
    imageBytes = io->imageBytes ? io->imageBytes : NcmSblBytes;
    if (imageBytes != NcmSblBytes && imageBytes != NcmSegmentBytes)
        return STATUS_INVALID_PARAMETER;
    if ((pci->HeaderType & 0x7f) != 0 || pci->VendorID != 0x17cb ||
        pci->DeviceID != 0x1107 || pci->RevisionID != 1 ||
        pci->u.type0.SubVendorID != 0x105b || pci->u.type0.SubSystemID != 0xe0f7)
        return STATUS_NOT_SUPPORTED;
    status = Read(io, BhiEnvironment, &value);
    if (status != STATUS_SUCCESS)
        return status;
    if (value != 0) // PBL
        return STATUS_INVALID_DEVICE_STATE;
    address = NcmBootDmaSblAddress(dma);

    // qcwlan64.sys, MHIDownloadSBL RVAs 20FBD0..20FC49.
    status = Write(io, BhiStatus, 0);
    if (status == STATUS_SUCCESS)
        status = Write(io, BhiImageHigh, (ULONG)(address >> 32));
    if (status == STATUS_SUCCESS)
        status = Write(io, BhiImageLow, (ULONG)address);
    if (status == STATUS_SUCCESS)
        status = Write(io, BhiImageBytes, imageBytes);
    if (status == STATUS_SUCCESS)
        status = Read(io, BhiDoorbell, &value);
    if (status != STATUS_SUCCESS)
        return status;
    sequence = (ULONG)(io->sequence ? io->sequence(io->context)
                                    : io->timeMs(io->context)) & BhiSequenceMask;
    // Use a fresh, nonzero token even with a coarse simulated clock.
    if (!sequence || sequence == (value & BhiSequenceMask))
        sequence = ((value & BhiSequenceMask) % BhiSequenceMask) + 1;
    if (io->stopping(io->context))
        return STATUS_CANCELLED;
    *ownership = NcmBhiPublished;
    status = io->write(io->context, BhiDoorbell, sequence);
    if (status != STATUS_SUCCESS)
        return status;

    // RVAs 20FCC1..20FD27: only 0 is pending; only 2 is success.
    timeout = io->timeoutMs ? io->timeoutMs : BhiTimeoutMs;
    start = io->timeMs(io->context);
    for (;;) {
        status = Read(io, BhiStatus, &value);
        if (status != STATUS_SUCCESS)
            return status;
        if (io->stopping(io->context))
            return STATUS_CANCELLED;
        switch (value >> 30) {
        case 2:
            *ownership = NcmBhiSblComplete;
            return STATUS_SUCCESS;
        case 0:
            break;
        default:
            return STATUS_IO_DEVICE_ERROR;
        }
        if (io->timeMs(io->context) - start >= timeout)
            return STATUS_IO_TIMEOUT;
        io->waitMs(io->context, 1);
    }
}
