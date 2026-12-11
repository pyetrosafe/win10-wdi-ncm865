#include "pci.h"
#include <initguid.h>
#include <wdmguid.h>

_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmQueryResetTypes(NDIS_HANDLE adapter, PULONG supported)
{
    PDEVICE_OBJECT lower = NULL;
    DEVICE_RESET_INTERFACE_STANDARD reset = {0};
    KEVENT event;
    IO_STATUS_BLOCK io = {0};
    PIO_STACK_LOCATION stack;
    PIRP irp;
    NTSTATUS status;

    *supported = 0;
    NdisMGetDeviceProperty(adapter, NULL, NULL, &lower, NULL, NULL);
    if (!lower)
        return STATUS_NO_SUCH_DEVICE;
    KeInitializeEvent(&event, NotificationEvent, FALSE);
    irp = IoBuildSynchronousFsdRequest(IRP_MJ_PNP, lower, NULL, 0, NULL, &event, &io);
    if (!irp)
        return STATUS_INSUFFICIENT_RESOURCES;
    irp->IoStatus.Status = STATUS_NOT_SUPPORTED;
    stack = IoGetNextIrpStackLocation(irp);
    stack->MinorFunction = IRP_MN_QUERY_INTERFACE;
    stack->Parameters.QueryInterface.InterfaceType = &GUID_DEVICE_RESET_INTERFACE_STANDARD;
    stack->Parameters.QueryInterface.Size = sizeof(reset);
    stack->Parameters.QueryInterface.Version = DEVICE_RESET_INTERFACE_VERSION;
    stack->Parameters.QueryInterface.Interface = (PINTERFACE)&reset;
    stack->Parameters.QueryInterface.InterfaceSpecificData = NULL;
    status = IoCallDriver(lower, irp);
    if (status == STATUS_PENDING) {
        KeWaitForSingleObject(&event, Executive, KernelMode, FALSE, NULL);
        status = io.Status;
    }
    if (NT_SUCCESS(status)) {
        *supported = reset.SupportedResetTypes;
        reset.InterfaceDereference(reset.Context);
    }
    return status;
}

_IRQL_requires_(PASSIVE_LEVEL)
NDIS_STATUS NcmReadPciConfig(NDIS_HANDLE adapter, PCI_COMMON_CONFIG *config)
{
    ULONG bytesRead;

    RtlZeroMemory(config, sizeof(*config));
    bytesRead = NdisMGetBusData(adapter, PCI_WHICHSPACE_CONFIG, 0,
                                config, sizeof(*config));
    if (bytesRead < PCI_COMMON_HDR_LENGTH)
        return NDIS_STATUS_ADAPTER_NOT_FOUND;
    return NDIS_STATUS_SUCCESS;
}

NDIS_STATUS
NcmDecodeBar0(const PCI_COMMON_CONFIG *config, PULONGLONG busAddress)
{
    ULONG bar;
    ULONGLONG address;

    *busAddress = 0;
    if ((config->HeaderType & 0x7f) != PCI_DEVICE_TYPE ||
        config->VendorID != 0x17cb || config->DeviceID != 0x1107 ||
        config->u.type0.SubVendorID != 0x105b ||
        config->u.type0.SubSystemID != 0xe0f7) {
        return NDIS_STATUS_ADAPTER_NOT_FOUND;
    }

    bar = config->u.type0.BaseAddresses[0];
    if (bar & PCI_ADDRESS_IO_SPACE) {
        return NDIS_STATUS_NOT_SUPPORTED;
    }

    address = bar & PCI_ADDRESS_MEMORY_ADDRESS_MASK;
    switch (bar & PCI_ADDRESS_MEMORY_TYPE_MASK) {
    case PCI_TYPE_32BIT:
        break;
    case PCI_TYPE_64BIT:
        address |= (ULONGLONG)config->u.type0.BaseAddresses[1] << 32;
        break;
    default:
        return NDIS_STATUS_NOT_SUPPORTED;
    }

    if (!address) {
        return NDIS_STATUS_RESOURCE_CONFLICT;
    }
    *busAddress = address;
    return NDIS_STATUS_SUCCESS;
}

_IRQL_requires_(PASSIVE_LEVEL)
NDIS_STATUS
NcmReadBar0(NDIS_HANDLE adapter, PULONGLONG busAddress)
{
    PCI_COMMON_CONFIG config;
    ULONG bytesRead;

    *busAddress = 0;
    bytesRead = NdisMGetBusData(adapter, PCI_WHICHSPACE_CONFIG, 0,
                                &config, PCI_COMMON_HDR_LENGTH);
    if (bytesRead != PCI_COMMON_HDR_LENGTH) {
        return NDIS_STATUS_ADAPTER_NOT_FOUND;
    }
    return NcmDecodeBar0(&config, busAddress);
}

static BOOLEAN
NcmIsMemoryResource(const CM_PARTIAL_RESOURCE_DESCRIPTOR *resource)
{
    return resource->Type == CmResourceTypeMemory ||
           resource->Type == CmResourceTypeMemoryLarge;
}

_IRQL_requires_(PASSIVE_LEVEL)
NDIS_STATUS
NcmLocateBar0(NDIS_HANDLE adapter, PPHYSICAL_ADDRESS start, PULONGLONG length)
{
    PCM_RESOURCE_LIST raw = NULL, translated = NULL;
    ULONGLONG barAddress;
    ULONG i;
    NDIS_STATUS status;

    start->QuadPart = 0;
    *length = 0;
    status = NcmReadBar0(adapter, &barAddress);
    if (status != NDIS_STATUS_SUCCESS) {
        return status;
    }

    NdisMGetDeviceProperty(adapter, NULL, NULL, NULL, &raw, &translated);
    // A PCI function has one full resource descriptor for its parent bus.
    if (!raw || !translated || raw->Count != 1 || translated->Count != 1) {
        return NDIS_STATUS_RESOURCE_CONFLICT;
    }

    {
        PCM_PARTIAL_RESOURCE_LIST bus = &raw->List[0].PartialResourceList;
        PCM_PARTIAL_RESOURCE_LIST cpu = &translated->List[0].PartialResourceList;
        if (bus->Count != cpu->Count) {
            return NDIS_STATUS_RESOURCE_CONFLICT;
        }
        for (i = 0; i < bus->Count; ++i) {
            ULONGLONG busStart, cpuStart, busLength, cpuLength;
            PCM_PARTIAL_RESOURCE_DESCRIPTOR entry = &bus->PartialDescriptors[i];
            if (!NcmIsMemoryResource(entry)) {
                continue;
            }
            busLength = RtlCmDecodeMemIoResource(entry, &busStart);
            if (busStart != barAddress || !busLength) {
                continue;
            }
            entry = &cpu->PartialDescriptors[i];
            if (!NcmIsMemoryResource(entry)) {
                return NDIS_STATUS_RESOURCE_CONFLICT;
            }
            cpuLength = RtlCmDecodeMemIoResource(entry, &cpuStart);
            if (cpuLength != busLength || cpuStart + (cpuLength - 1) < cpuStart) {
                return NDIS_STATUS_RESOURCE_CONFLICT;
            }
            start->QuadPart = cpuStart;
            *length = cpuLength;
            return NDIS_STATUS_SUCCESS;
        }
    }
    return NDIS_STATUS_RESOURCE_CONFLICT;
}
