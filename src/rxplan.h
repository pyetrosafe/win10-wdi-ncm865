#ifndef NCM_RX_PLAN_H
#define NCM_RX_PLAN_H

#include "dpplan.h"

typedef struct {
    uint64_t deviceAddress;
    uint32_t cookie;
    uint32_t bytes;
} NcmRxRecord;

enum { NcmRxRefillEntries = 512, NcmRxBufferCount = 256, NcmRxRefillWords = 2 };

typedef struct {
    uint16_t queued[NcmRxRefillEntries];
    uint8_t consumed[NcmRxBufferCount];
    uint32_t head;
    uint32_t tail;
} NcmRxRefill;

void NcmRxRefillInit(NcmRxRefill *refill);
int NcmRxRefillObserve(NcmRxRefill *refill, uint32_t tailWords);
int NcmRxRefillRepost(NcmRxRefill *refill, uint32_t slot,
                      const NcmRxRecord *record, NcmDpLinkAddress *entry);

/* Prepare host-owned descriptors only. No ring pointer is published. */
int NcmRxPrepare(NcmDpLinkAddress *ring, uint32_t ringEntries,
                 NcmRxRecord *records, uint64_t *spt, uint32_t count,
                 uint64_t buffersDevice, uint32_t bufferBytes,
                 uint32_t pptIndex, uint32_t returnManager);

/* Resolve a ring address against the host-owned table. A converted address is
 * an optional identity check and is never dereferenced. */
int NcmRxFindRecord(const NcmRxRecord *records, uint32_t count,
                     const NcmDpLinkAddress *address, uint64_t convertedAddress);

/* Recognize a routed, single-buffer MSDU from a REO destination descriptor. */
int NcmRxDescribeReo(const uint32_t descriptor[NcmReoDestinationWords],
                      const NcmRxRecord *records, uint32_t count, uint32_t *bytes);
int NcmRxReoBuffer(const uint32_t descriptor[NcmReoDestinationWords],
                    const NcmRxRecord *records, uint32_t count);

typedef struct {
    const uint8_t *payload;
    uint32_t bytes;
    uint32_t format;
} NcmRxMsdu;

int NcmRxReadMsdu(const uint8_t *buffer, uint32_t capacity, uint32_t reoBytes,
                   NcmRxMsdu *out);
int NcmRxIsEapol(const NcmRxMsdu *msdu);
/* Copy an unencrypted WPA2 station EAPOL frame into host-owned 802.11 format.
 * Source and destination must match the associated AP and STA. Returns zero
 * if the frame is unsupported, truncated or exceeds output capacity. */
uint32_t NcmRxCopyStationEapol(uint8_t *out, uint32_t capacity,
                               const NcmRxMsdu *msdu, const uint8_t station[6],
                               const uint8_t bssid[6]);

enum { NcmRxCcmpTrafficClasses = 17 };
typedef struct {
    uint64_t packetNumber;
    uint32_t keyIndex;
    uint32_t trafficClass;
    uint32_t group;
} NcmRxCcmpPacket;

/* Parse a successfully decrypted single MSDU and restore its native header. */
uint32_t NcmRxCopyStationCcmp(uint8_t *out, uint32_t capacity, const uint8_t *buffer,
                              uint32_t bufferBytes, uint32_t reoBytes, const uint8_t station[6],
                              const uint8_t bssid[6], NcmRxCcmpPacket *packet);

#endif
