#ifndef NCM_CE_RX_STATE_H
#define NCM_CE_RX_STATE_H
#include <stdint.h>

enum { NcmCeRxPosted = 30, NcmCeRxMaxEntries = 512 };

/* Host bookkeeping for CE source/status rings with 30 buffers.
 * Keep this state alive for the entire lifetime of the programmed rings.
 * The caller serializes access and owns all descriptor writes and barriers.
 */
typedef struct {
    uint32_t consumer;
    uint32_t producer;
    uint32_t entries;
    uint8_t bufferMap[NcmCeRxMaxEntries];
} NcmCeRxState;

/* Adopt the initial linear ring after 'consumed' status entries. The caller
 * must repost buffers [0, consumed) at slots 30, 31, ... before publishing
 * the producer returned in state. */
int NcmCeRxAdopt(NcmCeRxState *state, uint32_t entries, uint32_t consumed);

/* Read the next completed buffer without modifying the state. head is the
 * hardware status head in dwords. Returns 1 for available, 0 for empty,
 * and -1 for invalid input, invalid bookkeeping, or a head beyond the 30
 * outstanding descriptors. An error requires stopping ring processing; it
 * does not establish that DMA has stopped. */
int NcmCeRxPeek(const NcmCeRxState *state, uint32_t head,
                uint32_t *bufferIndex);

/* Decode the completion length before exposing a buffer view. Errors do not
 * return ownership of the buffer or establish that DMA has stopped. */
int NcmCeRxCompletionLength(uint32_t statusWord, uint32_t *bytes);

/* Return one consumed buffer to the source ring. The caller must clear the
 * old status, publish the returned consumer, write the descriptor at the
 * returned slot, issue a memory barrier, then publish the new producer. */
int NcmCeRxAdvance(NcmCeRxState *state, uint32_t bufferIndex,
                   uint32_t *descriptorSlot);
#endif
