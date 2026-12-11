#include "cerxstate.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    NcmCeRxState state;
    uint32_t start, i, buffer, slot, head;
    assert(NcmCeRxAdopt(&state, 31) != 0);
    for (start = 0; start <= 30; ++start) {
        assert(NcmCeRxAdopt(&state, start) == 0);
        assert(state.consumer == start && state.producer == (30 + start) % 32);
        assert(NcmCeRxPeek(&state, state.consumer * 4, &buffer) == 0);
        assert(NcmCeRxPeek(&state, 128, &buffer) < 0);
        assert(NcmCeRxPeek(&state, 3, &buffer) < 0);
        for (i = 0; i < 1000; ++i) {
            head = ((state.consumer + 1) % 32) * 4;
            assert(NcmCeRxPeek(&state, head, &buffer) == 1);
            assert(buffer == (start + i) % 30);
            assert(NcmCeRxAdvance(&state, (buffer + 1) % 30, &slot) < 0);
            assert(NcmCeRxAdvance(&state, buffer, &slot) == 0);
            assert(slot == (30 + start + i) % 32);
        }
    }
    puts("CE2 persistent ring bookkeeping tests passed");
    return 0;
}
