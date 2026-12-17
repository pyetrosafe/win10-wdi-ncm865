#include "ipcrtx.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    NcmIpcrTx tx = {0};
    uint32_t slot;
    uint32_t i, reported;
    NcmIpcrEventRing ring = {0};
    uint8_t map[3] = {0, 1, 2};
    uint8_t pending[4] = {1, 1, 0, 0};
    uint8_t buffers[4] = {0, 1, 0, 0};
    assert(NcmIpcrCompletionValid(1, 1, 2, 0, 0));
    assert(NcmIpcrCompletionValid(1, 1, 4, 0, 0));
    assert(!NcmIpcrCompletionValid(1, 0, 2, 0, 0));
    assert(!NcmIpcrCompletionValid(1, 1, 3, 0, 0));
    assert(NcmIpcrCompletionValid(0, 1, 2, 2048, 2048));
    assert(!NcmIpcrCompletionValid(0, 1, 2, 2049, 2048));
    assert(!NcmIpcrCompletionValid(0, 1, 4, 1, 2048));
    assert(!NcmIpcrCompletionValid(2, 1, 2, 0, 0));
    assert(NcmIpcrTxSnapshotValid(pending, buffers, 4, 2, 2));
    buffers[2] = 1;
    pending[2] = 1;
    assert(!NcmIpcrTxSnapshotValid(pending, buffers, 4, 3, 2));
    buffers[2] = 0;
    pending[2] = 0;
    pending[1] = 0;
    assert(!NcmIpcrTxSnapshotValid(pending, buffers, 4, 2, 2));
    pending[1] = 1;
    assert(!NcmIpcrTxSnapshotValid(pending, buffers, 4, 1, 2));
    assert(NcmIpcrTxObserve(pending, buffers, 4, 4) < 0);
    assert(!NcmIpcrTxObserve(pending, buffers, 4, 1));
    assert(!pending[1] && !buffers[1]);
    assert(NcmIpcrTxObserve(pending, buffers, 4, 1) < 0);
    assert(!NcmIpcrTxObserve(pending, buffers, 4, 0)); /* control packet */
    assert(!NcmIpcrEventIndex(0x1000, 4, 16, 0x1030, &slot) && slot == 3);
    assert(NcmIpcrEventIndex(0x1000, 4, 16, 0x1040, &slot) < 0);
    assert(NcmIpcrEventIndex(0x1000, 4, 16, 0x1001, &slot) < 0);
    assert(NcmIpcrEventIndex(0x1000, 4, 16, 0xff0, &slot) < 0);
    assert(NcmIpcrEventIndex(0x1000, 4, 16, 0x1000, 0) < 0);
    assert(NcmIpcrEventInit(&ring, 1) < 0);
    assert(!NcmIpcrEventInit(&ring, 4));
    assert(NcmIpcrEventAdvance(&ring, 0) < 0);
    assert(NcmIpcrEventAdvance(&ring, 4) < 0);
    assert(!NcmIpcrEventAdvance(&ring, 3) && ring.consumer == 1 && ring.write == 0);
    assert(!NcmIpcrEventAdvance(&ring, 3));
    assert(!NcmIpcrEventAdvance(&ring, 3));
    assert(NcmIpcrEventAdvance(&ring, 3) < 0);
    assert(!NcmIpcrEventAdvance(&ring, 1) && ring.consumer == 0 && ring.write == 3);
    assert(!NcmIpcrEventAdvance(&ring, 1) && ring.consumer == 1 && ring.write == 0);
    ring.write = 2;
    assert(NcmIpcrEventAdvance(&ring, 2) < 0 && ring.consumer == 1);
    assert(!NcmIpcrRxEventReady(0, 0));
    assert(!NcmIpcrRxEventReady(3, 3));
    assert(!NcmIpcrRxEventReady(4, 3));
    assert(NcmIpcrRxEventReady(2, 3));
    assert(!NcmIpcrQmiBufferAvailable(map, 3, 0));
    assert(!NcmIpcrQmiBufferAvailable(map, 3, 1));
    assert(NcmIpcrQmiComplete(map, 3, 1, 0) < 0);
    assert(!NcmIpcrQmiBufferAvailable(map, 3, 0));
    assert(NcmIpcrQmiComplete(map, 3, 3, 1) < 0);
    assert(!NcmIpcrQmiComplete(map, 3, 1, 1));
    assert(NcmIpcrQmiComplete(map, 3, 1, 1) < 0);
    assert(NcmIpcrQmiBufferAvailable(map, 3, 0));
    assert(!NcmIpcrQmiBufferAvailable(0, 0, 0));
    assert(NcmIpcrTxInit(&tx, 1) < 0);
    assert(!NcmIpcrTxInit(&tx, 4));
    assert(!NcmIpcrTxReserve(&tx, &slot) && slot == 0);
    assert(!NcmIpcrTxReserve(&tx, &slot) && slot == 1);
    assert(!NcmIpcrTxReserve(&tx, &slot) && slot == 2);
    assert(NcmIpcrTxReserve(&tx, &slot) < 0);
    assert(NcmIpcrTxComplete(&tx, 1) < 0 && tx.pending == 3);
    assert(NcmIpcrTxReset(&tx, 0) < 0 && tx.pending == 3);
    assert(!NcmIpcrTxComplete(&tx, 0));
    assert(NcmIpcrTxComplete(&tx, 0) < 0);
    assert(!NcmIpcrTxReserve(&tx, &slot) && slot == 3);
    assert(!NcmIpcrTxComplete(&tx, 1));
    assert(!NcmIpcrTxReserve(&tx, &slot) && slot == 0);
    assert(!NcmIpcrTxComplete(&tx, 2));
    assert(!NcmIpcrTxComplete(&tx, 3));
    assert(!NcmIpcrTxComplete(&tx, 0));
    assert(NcmIpcrTxComplete(&tx, 0) < 0);
    assert(!NcmIpcrTxReserve(&tx, &slot));
    assert(!NcmIpcrTxReset(&tx, 1) && !tx.pending);
    /* Exercise repeated event and TX wraps without equating the model with
     * hardware behavior or permitting a producer to overrun the consumer. */
    assert(!NcmIpcrEventInit(&ring, 8));
    assert(!NcmIpcrTxInit(&tx, 8));
    for (i = 0; i < 1000; ++i) {
        reported = (ring.consumer + 1) % ring.count;
        assert(!NcmIpcrTxReserve(&tx, &slot));
        assert(!NcmIpcrTxComplete(&tx, slot));
        assert(!NcmIpcrEventAdvance(&ring, reported));
        assert(ring.write == (ring.consumer + ring.count - 1) % ring.count);
    }
    assert(!tx.pending && ring.consumer == 0 && ring.write == 7);
    puts("IPCR TX ledger tests passed");
    return 0;
}
