#include "cerxstate.h"

int NcmCeRxAdopt(NcmCeRxState *state, uint32_t consumed)
{
    uint32_t i, producer = 30;
    if (!state || consumed > 30)
        return -1;
    for (i = 0; i < 32; ++i)
        state->bufferMap[i] = i < 30 ? (uint8_t)i : 0xff;
    for (i = 0; i < consumed; ++i) {
        state->bufferMap[producer] = (uint8_t)i;
        producer = (producer + 1) % 32;
    }
    state->consumer = consumed;
    state->producer = producer;
    return 0;
}

int NcmCeRxPeek(const NcmCeRxState *state, uint32_t head,
                uint32_t *bufferIndex)
{
    uint32_t pending;
    if (!state || !bufferIndex || state->consumer >= 32 ||
        state->producer >= 32 || head >= 128 || (head & 3) ||
        (state->producer + 32 - state->consumer) % 32 != 30)
        return -1;
    pending = (head / 4 + 32 - state->consumer) % 32;
    if (pending > 30)
        return -1;
    if (!pending)
        return 0;
    if (state->bufferMap[state->consumer] >= 30)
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
    if (!state || !descriptorSlot || state->consumer >= 32 ||
        state->producer >= 32 || bufferIndex >= 30 ||
        (state->producer + 32 - state->consumer) % 32 != 30 ||
        state->bufferMap[state->consumer] != bufferIndex)
        return -1;
    *descriptorSlot = state->producer;
    state->bufferMap[state->producer] = (uint8_t)bufferIndex;
    state->consumer = (state->consumer + 1) % 32;
    state->producer = (state->producer + 1) % 32;
    return 0;
}
