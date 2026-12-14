#include "mgmttxstate.h"

void NcmMgmtTxInitialize(NcmMgmtTxState *state)
{
    uint32_t i;
    if (!state) return;
    for (i = 0; i < NcmMgmtTxSlots; ++i) {
        state->slots[i].state = 0;
        state->slots[i].descriptor = 0;
    }
    state->nextDescriptor = 1;
}
int NcmMgmtTxReserve(NcmMgmtTxState *state, uint32_t *slot, uint32_t *descriptor)
{
    uint32_t i, token;
    if (!state || !slot || !descriptor) return -1;
    /* Do not reuse descriptor IDs after wrap: an old completion could then
     * release a different buffer. Reset/reinitialize before wrap instead. */
    if (!state->nextDescriptor) return -1;
    for (i = 0; i < NcmMgmtTxSlots; ++i)
        if (!state->slots[i].state) break;
    if (i == NcmMgmtTxSlots) return -1;
    token = state->nextDescriptor++;
    state->slots[i].descriptor = token;
    state->slots[i].state = 1;
    *slot = i; *descriptor = token;
    return 0;
}
int NcmMgmtTxPublish(NcmMgmtTxState *state, uint32_t slot, uint32_t descriptor)
{
    if (!state || slot >= NcmMgmtTxSlots || !descriptor ||
        state->slots[slot].state != 1 || state->slots[slot].descriptor != descriptor)
        return -1;
    state->slots[slot].state = 2;
    return 0;
}
int NcmMgmtTxCancelUnpublished(NcmMgmtTxState *state, uint32_t slot, uint32_t descriptor)
{
    if (!state || slot >= NcmMgmtTxSlots || !descriptor ||
        state->slots[slot].state != 1 || state->slots[slot].descriptor != descriptor)
        return -1;
    state->slots[slot].state = 0;
    return 0;
}
int NcmMgmtTxComplete(NcmMgmtTxState *state, uint32_t descriptor, uint32_t *slot)
{
    uint32_t i;
    if (!state || !descriptor || !slot) return -1;
    for (i = 0; i < NcmMgmtTxSlots; ++i) {
        if (state->slots[i].state == 2 && state->slots[i].descriptor == descriptor) {
            state->slots[i].state = 0;
            *slot = i;
            return 0;
        }
    }
    return -1;
}
int NcmMgmtTxReset(NcmMgmtTxState *state, int resetConfirmed)
{
    uint32_t i;
    /* Only the explicit Boolean confirmation releases published slots.
     * In particular, a negative error status is not confirmation. */
    if (!state || resetConfirmed != 1) return -1;
    for (i = 0; i < NcmMgmtTxSlots; ++i)
        state->slots[i].state = 0;
    /* IDs remain monotonic across reset while this owner exists. */
    return 0;
}
