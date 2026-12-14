#ifndef NCM_IPCR_TX_H
#define NCM_IPCR_TX_H
#include <stdint.h>

/* Serialized host-side ledger only. The caller must publish descriptors and
 * ring the doorbell separately, with appropriate DMA barriers. Completion
 * events must already be validated against device ring addresses and codes.
 * Init is only for fresh storage; use Reset after confirmed hardware reset.
 * A stale completion for a reused slot cannot be distinguished by this ledger. */
typedef struct {
    uint32_t count, next, oldest, pending;
} NcmIpcrTx;

int NcmIpcrTxInit(NcmIpcrTx *tx, uint32_t count);
int NcmIpcrTxReserve(NcmIpcrTx *tx, uint32_t *slot);
int NcmIpcrTxComplete(NcmIpcrTx *tx, uint32_t slot);
int NcmIpcrTxReset(NcmIpcrTx *tx, int resetConfirmed);
/* One-shot non-wrapping descriptor map: zero means no QMI buffer. */
int NcmIpcrQmiBufferAvailable(const uint8_t *slots, uint32_t used,
                              uint32_t buffer);
/* Only an event inside the device-reported range can release a buffer. */
int NcmIpcrQmiComplete(uint8_t *slots, uint32_t count, uint32_t slot,
                       int reported);
int NcmIpcrTxSnapshotValid(const uint8_t *outstanding, const uint8_t *buffers,
                           uint32_t count, uint32_t next, uint32_t bufferCount);
/* Return nonzero only for a recognized completion of an outstanding TRE. */
int NcmIpcrCompletionValid(int isTx, int outstanding, uint32_t code,
                           uint32_t length, uint32_t maxLength);
/* For a validated, reported TX completion. Does not free DMA or recycle TREs. */
int NcmIpcrTxObserve(uint8_t *outstanding, uint8_t *buffers,
                     uint32_t count, uint32_t slot);
/* RX buffers may only be consumed when RP reports the event. */
int NcmIpcrRxEventReady(uint32_t consumed, uint32_t produced);

/* Event recycling arithmetic only. Caller validates DMA visibility, processes
 * the event before advancing, publishes the new WP with a barrier and rings
 * the device doorbell. Caller must ensure the producer cannot lap consumer;
 * index equality alone cannot detect a full ring. This does not itself
 * release or publish DMA memory. */
typedef struct { uint32_t count, consumer, write; } NcmIpcrEventRing;
int NcmIpcrEventInit(NcmIpcrEventRing *ring, uint32_t count);
int NcmIpcrEventAdvance(NcmIpcrEventRing *ring, uint32_t reportedConsumer);
int NcmIpcrEventIndex(uint64_t base, uint32_t count, uint32_t elementBytes,
                      uint64_t address, uint32_t *index);
#endif
