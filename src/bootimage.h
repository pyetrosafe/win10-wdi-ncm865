#pragma once
#include <ntddk.h>

_IRQL_requires_(PASSIVE_LEVEL)
NTSTATUS NcmLoadBootImage(PDRIVER_OBJECT driver, PVOID *image, PULONG length);
VOID NcmReleaseBootImage(PVOID image);
