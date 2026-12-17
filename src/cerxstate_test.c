#include "cerxstate.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    NcmCeRxState state;
    uint32_t start, i, buffer, slot, head;
    assert(NcmCeRxAdopt(&state, 32, 31) != 0);
    for (start = 0; start <= 30; ++start) {
        assert(NcmCeRxAdopt(&state, 32, start) == 0);
        assert(state.consumer == start && state.producer == (30 + start) % 32);
        assert(NcmCeRxPeek(&state, state.consumer * 4, &buffer) == 0);
        assert(NcmCeRxPeek(&state, 128, &buffer) < 0);
        assert(NcmCeRxPeek(&state, 3, &buffer) < 0);
        head = ((state.consumer + 31) % 32) * 4;
        assert(NcmCeRxPeek(&state, head, &buffer) < 0);
        head = ((state.consumer + 30) % 32) * 4;
        assert(NcmCeRxPeek(&state, head, &buffer) == 1);
        for (i = 0; i < 1000; ++i) {
            head = ((state.consumer + 1) % 32) * 4;
            assert(NcmCeRxPeek(&state, head, &buffer) == 1);
            assert(buffer == (start + i) % 30);
            assert(NcmCeRxAdvance(&state, (buffer + 1) % 30, &slot) < 0);
            assert(NcmCeRxAdvance(&state, buffer, &slot) == 0);
            assert(slot == (30 + start + i) % 32);
        }
    }
    assert(NcmCeRxAdopt(&state, 512, 9) == 0);
    assert(state.consumer == 9 && state.producer == 39);
    assert(NcmCeRxPeek(&state, 40 * 4, &buffer) < 0);
    for (i = 0; i < 2048; ++i) {
        head = ((state.consumer + 1) % 512) * 4;
        assert(NcmCeRxPeek(&state, head, &buffer) == 1);
        assert(buffer == (9 + i) % 30);
        assert(NcmCeRxAdvance(&state, buffer, &slot) == 0);
        assert(slot == (39 + i) % 512);
    }
    assert(NcmCeRxAdopt(&state, 513, 0) != 0);
    assert(NcmCeRxAdopt(&state, 32, 0) == 0);
    state.producer = 29;
    assert(NcmCeRxPeek(&state, 4, &buffer) < 0);
    assert(NcmCeRxAdvance(&state, 0, &slot) < 0);
    buffer = 0xdeadbeef;
    assert(NcmCeRxCompletionLength(7u << 16, &buffer) < 0);
    assert(buffer == 0xdeadbeef);
    assert(!NcmCeRxCompletionLength((8u << 16) | 0xffff, &buffer) && buffer == 8);
    assert(!NcmCeRxCompletionLength(2048u << 16, &buffer) && buffer == 2048);
    assert(NcmCeRxCompletionLength(2049u << 16, &buffer) < 0);
    assert(NcmCeRxCompletionLength(8u << 16, 0) < 0);
    puts("CE persistent receive ring bookkeeping tests passed");
    return 0;
}
