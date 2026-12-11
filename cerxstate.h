#ifndef NCM_CE_RX_STATE_H
#define NCM_CE_RX_STATE_H
#include <stdint.h>

/* Host bookkeeping for the 32-slot CE2 source/status rings with 30 buffers.
 * Keep this state alive for the entire lifetime of the programmed rings.
 * The caller serializes access and owns all descriptor writes and barriers.
 */
typedef struct {
    uint32_t consumer;
    uint32_t producer;
    uint8_t bufferMap[32];
} NcmCeRxState;

/* Adopt the initial linear ring after 'consumed' status entries. The caller
 * must repost buffers [0, consumed) at slots 30, 31, 0, ... before publishing
 * the producer returned in state. */
int NcmCeRxAdopt(NcmCeRxState *state, uint32_t consumed);

/* Read the next completed buffer without modifying the state. head is the
 * hardware status head in dwords. Returns 1 for available, 0 for empty,
 * and -1 for invalid input or invalid bookkeeping. */
int NcmCeRxPeek(const NcmCeRxState *state, uint32_t head,
                uint32_t *bufferIndex);

/* Return one consumed buffer to the source ring. The caller must clear the
 * old status, publish the returned consumer, write the descriptor at the
 * returned slot, issue a memory barrier, then publish the new producer. */
int NcmCeRxAdvance(NcmCeRxState *state, uint32_t bufferIndex,
                   uint32_t *descriptorSlot);
#endif
