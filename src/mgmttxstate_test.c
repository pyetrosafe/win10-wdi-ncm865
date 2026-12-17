#include "mgmttxstate.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
int main(void)
{
    NcmMgmtTxState s;
    uint32_t slots[8], ids[8], slot, id, i;
    NcmMgmtTxInitialize(&s);
    for (i = 0; i < 8; ++i) {
        assert(!NcmMgmtTxReserve(&s, &slots[i], &ids[i]));
        assert(!NcmMgmtTxPublish(&s, slots[i], ids[i]));
    }
    assert(NcmMgmtTxReserve(&s, &slot, &id) != 0);
    assert(NcmMgmtTxCancelUnpublished(&s, slots[0], ids[0]) != 0);
    assert(NcmMgmtTxReset(&s, 0) != 0);
    assert(NcmMgmtTxReset(&s, -1) != 0);
    assert(NcmMgmtTxReset(&s, 2) != 0);
    assert(NcmMgmtTxReserve(&s, &slot, &id) != 0);
    assert(NcmMgmtTxComplete(&s, ids[0], &slot) == 0 && slot == slots[0]);
    assert(NcmMgmtTxComplete(&s, ids[0], &slot) != 0);
    assert(!NcmMgmtTxReserve(&s, &slot, &id) && id != ids[0]);
    assert(NcmMgmtTxComplete(&s, id, &slot) != 0); /* not published */
    assert(!NcmMgmtTxCancelUnpublished(&s, slot, id));
    assert(!NcmMgmtTxReset(&s, 1));
    s.nextDescriptor = UINT32_MAX;
    assert(!NcmMgmtTxReserve(&s, &slot, &id) && id == UINT32_MAX);
    assert(NcmMgmtTxReserve(&s, &slot, &id) != 0);
    puts("Management TX DMA ownership state tests passed");
    return 0;
}
