#pragma once
#pragma warning(push)
#pragma warning(disable:4324) // WDK network structures have explicit alignment.
#pragma warning(disable:4201) // WDK network structures use anonymous unions.
#include <ndis.h>
#pragma warning(pop)

// Bus-relative address for matching the raw PnP resource. Never map this
// address directly; the CPU address must come from the translated resource.
_IRQL_requires_(PASSIVE_LEVEL)
NDIS_STATUS
NcmReadBar0(NDIS_HANDLE adapter, PULONGLONG busAddress);

NDIS_STATUS
NcmDecodeBar0(const PCI_COMMON_CONFIG *config, PULONGLONG busAddress);

// Returns a translated resource, not a mapped pointer. Call at adapter open
// while NDIS owns the device resources; do not cache it across PnP stop.
_IRQL_requires_(PASSIVE_LEVEL)
NDIS_STATUS
NcmLocateBar0(NDIS_HANDLE adapter, PPHYSICAL_ADDRESS start, PULONGLONG length);

_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmQueryResetTypes(NDIS_HANDLE adapter, PULONG supported);

// Reads the full common PCI configuration header (identity, revision, BAR0).
_IRQL_requires_(PASSIVE_LEVEL)
NDIS_STATUS NcmReadPciConfig(NDIS_HANDLE adapter, PCI_COMMON_CONFIG *config);
