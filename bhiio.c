#include "bhiio.h"

enum {
    BhiWindowBytes = 0x40,   // Highest BHI offset used is +0x2c (4 bytes).
    MapBytes = 0x1000
};

static NTSTATUS DeviceRead(void *context, ULONG offset, ULONG *value)
{
    NcmBhiDevice *device = context;
    if (!device->window || offset + sizeof(ULONG) > BhiWindowBytes)
        return STATUS_INVALID_PARAMETER;
    *value = READ_REGISTER_ULONG((PULONG)(device->window + offset));
    return STATUS_SUCCESS;
}

static NTSTATUS DeviceWrite(void *context, ULONG offset, ULONG value)
{
    NcmBhiDevice *device = context;
    if (!device->window || offset + sizeof(ULONG) > BhiWindowBytes)
        return STATUS_INVALID_PARAMETER;
    WRITE_REGISTER_ULONG((PULONG)(device->window + offset), value);
    KeMemoryBarrier();
    return STATUS_SUCCESS;
}

static ULONGLONG DeviceTimeMs(void *context)
{
    NcmBhiDevice *device = context;
    ULONG64 stamp;
    UNREFERENCED_PARAMETER(device);
    KeQueryInterruptTimePrecise(&stamp);
    // 100 ns units to milliseconds.
    return stamp / 10000;
}

static ULONGLONG DeviceSequence(void *context)
{
    NcmBhiDevice *device = context;
    ULONG64 stamp;
    UNREFERENCED_PARAMETER(device);
    // Qualcomm derives the 30-bit doorbell token from the interrupt time.
    KeQueryInterruptTimePrecise(&stamp);
    return stamp;
}

static VOID DeviceWaitMs(void *context, ULONG ms)
{
    NcmBhiDevice *device = context;
    LARGE_INTEGER timeout;
    if (!device->stopFlag || !*device->stopFlag) {
        timeout.QuadPart = -(LONGLONG)(ms * 10000);
        KeDelayExecutionThread(KernelMode, FALSE, &timeout);
    }
}

static BOOLEAN DeviceStopping(void *context)
{
    NcmBhiDevice *device = context;
    return device->stopFlag && *device->stopFlag ? TRUE : FALSE;
}

_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmBhiDeviceOpen(NDIS_HANDLE adapter, volatile LONG *stopFlag,
                          NcmBhiDevice *device)
{
    NcmBootState state;
    PHYSICAL_ADDRESS mapAddress;
    ULONGLONG length;
    NTSTATUS status;

    RtlZeroMemory(device, sizeof(*device));
    device->adapter = adapter;
    device->stopFlag = stopFlag;

    status = NcmReadBootState(adapter, &state);
    if (status != NDIS_STATUS_SUCCESS)
        return status;
    if (!state.bhiOffset || (state.bhiOffset & 3))
        return NDIS_STATUS_DEVICE_FAILED;
    status = NcmLocateBar0(adapter, &device->base, &length);
    if (status != NDIS_STATUS_SUCCESS)
        return status;
    device->length = length;
    device->bhiOffset = state.bhiOffset;

    // Map the page that contains the BHI window; keep the register offset.
    mapAddress = device->base;
    mapAddress.QuadPart += state.bhiOffset & ~(ULONGLONG)(MapBytes - 1);
    if (state.bhiOffset + BhiWindowBytes > MapBytes)
        return NDIS_STATUS_RESOURCE_CONFLICT;
    device->window = MmMapIoSpaceEx(mapAddress, MapBytes,
                                    PAGE_READWRITE | PAGE_NOCACHE);
    if (!device->window)
        return NDIS_STATUS_RESOURCES;
    device->window += state.bhiOffset & (MapBytes - 1);
    return STATUS_SUCCESS;
}

_IRQL_requires_(PASSIVE_LEVEL)
VOID NcmBhiDeviceClose(NcmBhiDevice *device)
{
    if (device->window) {
        MmUnmapIoSpace(device->window - (device->bhiOffset & (MapBytes - 1)),
                       MapBytes);
        device->window = NULL;
    }
}

VOID NcmBhiDeviceFillIo(NcmBhiDevice *device, NcmBhiIo *io)
{
    RtlZeroMemory(io, sizeof(*io));
    io->context = device;
    io->read = DeviceRead;
    io->write = DeviceWrite;
    io->timeMs = DeviceTimeMs;
    io->waitMs = DeviceWaitMs;
    io->stopping = DeviceStopping;
    io->sequence = DeviceSequence;
}

NTSTATUS NcmBhiDevicePeek(NcmBhiDevice *device, ULONG offset, ULONG *value)
{
    if (!device->window || offset + sizeof(ULONG) > BhiWindowBytes)
        return STATUS_INVALID_PARAMETER;
    *value = READ_REGISTER_ULONG((PULONG)(device->window + offset));
    return STATUS_SUCCESS;
}
