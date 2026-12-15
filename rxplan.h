#ifndef NCM_RX_PLAN_H
#define NCM_RX_PLAN_H

#include "dpplan.h"

typedef struct {
    uint64_t deviceAddress;
    uint32_t cookie;
    uint32_t bytes;
} NcmRxRecord;

/* Prepare host-owned descriptors only. No ring pointer is published. */
int NcmRxPrepare(NcmDpLinkAddress *ring, uint32_t ringEntries,
                 NcmRxRecord *records, uint64_t *spt, uint32_t count,
                 uint64_t buffersDevice, uint32_t bufferBytes,
                 uint32_t pptIndex, uint32_t returnManager);

/* Resolve a ring address against the host-owned table. A converted address is
 * an optional identity check and is never dereferenced. */
int NcmRxFindRecord(const NcmRxRecord *records, uint32_t count,
                     const NcmDpLinkAddress *address, uint64_t convertedAddress);

#endif
