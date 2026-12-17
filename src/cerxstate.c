#include "cerxstate.h"

int NcmCeRxAdopt(NcmCeRxState *state, uint32_t entries, uint32_t consumed)
{
    uint32_t i, producer = NcmCeRxPosted;
    if (!state || entries <= NcmCeRxPosted || entries > NcmCeRxMaxEntries ||
        consumed > NcmCeRxPosted)
        return -1;
    for (i = 0; i < entries; ++i)
        state->bufferMap[i] = i < NcmCeRxPosted ? (uint8_t)i : 0xff;
    for (i = 0; i < consumed; ++i) {
        state->bufferMap[producer] = (uint8_t)i;
        producer = (producer + 1) % entries;
    }
    state->consumer = consumed;
    state->producer = producer;
    state->entries = entries;
    return 0;
}

static int NcmCeRxValid(const NcmCeRxState *state)
{
    return state && state->entries > NcmCeRxPosted && state->entries <= NcmCeRxMaxEntries &&
           state->consumer < state->entries && state->producer < state->entries &&
           (state->producer + state->entries - state->consumer) % state->entries == NcmCeRxPosted;
}

int NcmCeRxPeek(const NcmCeRxState *state, uint32_t head,
                uint32_t *bufferIndex)
{
    uint32_t pending;
    if (!bufferIndex || !NcmCeRxValid(state) || head >= state->entries * 4 || (head & 3))
        return -1;
    pending = (head / 4 + state->entries - state->consumer) % state->entries;
    if (pending > NcmCeRxPosted)
        return -1;
    if (!pending)
        return 0;
    if (state->bufferMap[state->consumer] >= NcmCeRxPosted)
        return -1;
    *bufferIndex = state->bufferMap[state->consumer];
    return 1;
}

int NcmCeRxCompletionLength(uint32_t statusWord, uint32_t *bytes)
{
    uint32_t length = statusWord >> 16;
    if (!bytes || length < 8 || length > 2048)
        return -1;
    *bytes = length;
    return 0;
}

int NcmCeRxAdvance(NcmCeRxState *state, uint32_t bufferIndex,
                   uint32_t *descriptorSlot)
{
    if (!descriptorSlot || !NcmCeRxValid(state) || bufferIndex >= NcmCeRxPosted ||
        state->bufferMap[state->consumer] != bufferIndex)
        return -1;
    *descriptorSlot = state->producer;
    state->bufferMap[state->producer] = (uint8_t)bufferIndex;
    state->consumer = (state->consumer + 1) % state->entries;
    state->producer = (state->producer + 1) % state->entries;
    return 0;
}
