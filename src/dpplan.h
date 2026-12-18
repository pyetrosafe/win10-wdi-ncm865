#ifndef NCM_DP_PLAN_H
#define NCM_DP_PLAN_H

#include <stdint.h>

/* Address inventory only. No DMA allocation or register writes are done. */
typedef enum {
    NcmDpWbmIdle,
    NcmDpSwRelease,
    NcmDpTclData,
    NcmDpTxCompletion,
    NcmDpReoReinject,
    NcmDpRxRelease,
    NcmDpReoException,
    NcmDpReoCommand,
    NcmDpReoStatus,
    NcmDpReoDestination
} NcmDpRingType;

typedef struct {
    uint32_t r0;
    uint32_t r2;
    uint32_t ringId;
    uint32_t isDestination;
    uint32_t completionRing;
} NcmDpRingLocation;

int NcmDpLocateRing(NcmDpRingLocation *out, NcmDpRingType type, uint32_t index);

typedef struct {
    NcmDpRingLocation location;
    uint32_t entries;
    uint32_t entryBytes;
    uint32_t ringBytes;
} NcmDpRingSpec;

/* Common SRNG geometry from Linux v6.12 for WCN7850, not hardware setup. */
int NcmDpCommonRingSpec(NcmDpRingSpec *out, NcmDpRingType type, uint32_t index);

enum { NcmReoDestinationRings = 8, NcmReoDestinationWords = 8 };

typedef struct {
    uint32_t ringOffset;
    uint32_t producerOffset;
    int extraArena;
} NcmReoDestinationStorage;

int NcmDpLocateReoStorage(uint32_t index, NcmReoDestinationStorage *storage);

/* Pure arena arithmetic: does not allocate, map, or publish device memory. */
typedef struct {
    uint64_t deviceBase;
    uint32_t bytes;
    uint32_t used;
} NcmDpArenaPlan;

int NcmDpReserve(NcmDpArenaPlan *arena, uint32_t bytes, uint32_t alignment,
                 uint32_t *offset, uint64_t *deviceAddress);

typedef struct {
    uint32_t addressLow;
    uint32_t addressInfo;
} NcmDpLinkAddress;

/* Encode one WBM idle link address; this does not publish the entry. */
int NcmDpEncodeLinkAddress(NcmDpLinkAddress *out, uint64_t address,
                           uint32_t cookie, uint32_t returnManager);

/* Construct a single-bank idle ring with one slot left empty. */
int NcmDpBuildIdleEntries(NcmDpLinkAddress *entries, uint32_t ringEntries,
                          uint64_t bankAddress, uint32_t bankBytes,
                          uint32_t bankId, uint32_t returnManager,
                          uint32_t *entriesWritten);

enum { NcmDpTxWords = 8, NcmDpTxReturnManager = 5, NcmDpStationTxBanks = 7,
       NcmDpStationTxMaxBytes = 2304, NcmDpStationTxExtBytes = 104 };
enum { NcmHttTclMetadataV2Option = (2u << 16) | (4u << 8) | 5u };
/* Reserve one entry so equal producer and consumer cursors mean empty. */
enum { NcmDpStationTxRingEntries = 64, NcmDpStationTxSlots = NcmDpStationTxRingEntries - 1 };
typedef struct {
    const uint8_t *frame;
    uint32_t bytes;
    uint32_t exemption;
    int32_t status;
} NcmDpStationTxFrame;

/* Returns the number of complete entries published between two ring cursors. */
int NcmDpStationTxDistance(uint32_t previous, uint32_t current, uint32_t limit);

/* Optional one-shot polling budget in 100 ns units, before the first completion. */
uint32_t NcmDpStationTxPollBudget(uint32_t remaining, uint64_t elapsed);

int NcmDpBuildStationTx(uint32_t out[NcmDpTxWords], uint64_t address, uint32_t cookie,
                         uint32_t bytes, uint32_t pdev, uint32_t bank, uint32_t tid,
                         uint16_t astIndex, uint16_t astHash);
int NcmDpBuildStationTxExt(uint32_t out[NcmDpTxWords], uint64_t address,
                           uint32_t cookie, uint32_t pdev, uint32_t bank,
                           uint32_t tid, uint16_t astIndex, uint16_t astHash);
int NcmDpBuildStationTxExtData(uint32_t out[NcmDpStationTxExtBytes / 4],
                               uint64_t frameAddress, uint32_t frameBytes);
enum { NcmDpStationTxCookieCount = 511 };
/* Locate a candidate in a batch of consecutive cookies and SPT tokens. */
int NcmDpStationTxBatchIndex(const uint32_t in[NcmDpTxWords], uint32_t firstCookie,
                             uint64_t firstToken, uint32_t count);
/* Resolve a WBM return against the host's cookie and opaque SPT value. */
int NcmDpReadStationTxCompletion(const uint32_t in[NcmDpTxWords], uint32_t cookie,
                                  uint64_t token, uint32_t *source, uint32_t *reason,
                                  uint32_t *peer);

#endif
