#ifndef NCM_TEST_NDIS_H
#define NCM_TEST_NDIS_H
#include <stdint.h>
#define _IRQL_requires_max_(x)
#define DISPATCH_LEVEL 2
typedef void *NDIS_HANDLE;
typedef uint32_t NDIS_PORT_NUMBER;
typedef uint32_t NDIS_STATUS;
typedef unsigned char UCHAR;
typedef uint32_t ULONG;
typedef struct { UCHAR Type, Revision; uint16_t Size; } NDIS_OBJECT_HEADER;
typedef struct {
    NDIS_OBJECT_HEADER Header;
    NDIS_HANDLE SourceHandle;
    NDIS_PORT_NUMBER PortNumber;
    NDIS_STATUS StatusCode;
    ULONG Flags;
    NDIS_HANDLE DestinationHandle;
    void *RequestId;
    void *StatusBuffer;
    ULONG StatusBufferSize;
} NDIS_STATUS_INDICATION;
#define NDIS_OBJECT_TYPE_STATUS_INDICATION 0xa9
#define NDIS_STATUS_INDICATION_REVISION_1 1
#define NDIS_SIZEOF_STATUS_INDICATION_REVISION_1 sizeof(NDIS_STATUS_INDICATION)
#define NDIS_STATUS_INVALID_PARAMETER 0xc000000dU
#define NDIS_STATUS_INVALID_DATA 0xc0010015U
#define NDIS_STATUS_SUCCESS 0U
void NdisMIndicateStatusEx(NDIS_HANDLE adapter, NDIS_STATUS_INDICATION *indication);
#endif
