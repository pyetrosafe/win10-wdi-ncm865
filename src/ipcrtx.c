#include "ipcrtx.h"

int NcmIpcrTxInit(NcmIpcrTx *tx, uint32_t count)
{
    if (!tx || count < 2) return -1;
    tx->count = count;
    tx->next = tx->oldest = tx->pending = 0;
    return 0;
}

int NcmIpcrTxReserve(NcmIpcrTx *tx, uint32_t *slot)
{
    if (!tx || !slot || tx->count < 2 || tx->next >= tx->count ||
        tx->oldest >= tx->count || tx->pending >= tx->count - 1)
        return -1;
    *slot = tx->next;
    tx->next = (tx->next + 1) % tx->count;
    ++tx->pending;
    return 0;
}

int NcmIpcrTxComplete(NcmIpcrTx *tx, uint32_t slot)
{
    if (!tx || tx->count < 2 || tx->next >= tx->count ||
        tx->oldest >= tx->count || !tx->pending ||
        tx->pending >= tx->count || slot != tx->oldest)
        return -1;
    tx->oldest = (tx->oldest + 1) % tx->count;
    --tx->pending;
    return 0;
}

int NcmIpcrTxReset(NcmIpcrTx *tx, int resetConfirmed)
{
    if (!tx || tx->count < 2 || resetConfirmed != 1) return -1;
    tx->next = tx->oldest = tx->pending = 0;
    return 0;
}

int NcmIpcrQmiBufferAvailable(const uint8_t *slots, uint32_t used,
                              uint32_t buffer)
{
    uint32_t i;
    if (!slots || buffer >= 255) return 0;
    for (i = 0; i < used; ++i)
        if (slots[i] == buffer + 1) return 0;
    return 1;
}

int NcmIpcrQmiComplete(uint8_t *slots, uint32_t count, uint32_t slot,
                       int reported)
{
    if (!slots || slot >= count || reported != 1 || !slots[slot])
        return -1;
    slots[slot] = 0;
    return 0;
}

int NcmIpcrTxSnapshotValid(const uint8_t *outstanding, const uint8_t *buffers,
                           uint32_t count, uint32_t next, uint32_t bufferCount)
{
    uint32_t i, j;
    if (!outstanding || !buffers || count < 2 || next >= count ||
        !bufferCount || bufferCount > 255)
        return 0;
    for (i = 0; i < count; ++i) {
        if (outstanding[i] > 1 || buffers[i] > bufferCount ||
            (i >= next && (outstanding[i] || buffers[i])) ||
            (buffers[i] && !outstanding[i]))
            return 0;
        if (buffers[i])
            for (j = 0; j < i; ++j)
                if (buffers[j] == buffers[i]) return 0;
    }
    return 1;
}

int NcmIpcrCompletionValid(int isTx, int outstanding, uint32_t code,
                           uint32_t length, uint32_t maxLength)
{
    if ((isTx != 0 && isTx != 1) || outstanding != 1) return 0;
    if (isTx) return code == 2 || code == 4;
    return code == 2 && length <= maxLength;
}

int NcmIpcrTxObserve(uint8_t *outstanding, uint8_t *buffers,
                     uint32_t count, uint32_t slot)
{
    if (!outstanding || !buffers || slot >= count || outstanding[slot] != 1)
        return -1;
    buffers[slot] = 0;
    outstanding[slot] = 0;
    return 0;
}

int NcmIpcrRxEventReady(uint32_t consumed, uint32_t produced)
{
    return consumed < produced;
}

int NcmIpcrEventInit(NcmIpcrEventRing *ring, uint32_t count)
{
    if (!ring || count < 2) return -1;
    ring->count = count;
    ring->consumer = 0;
    ring->write = count - 1;
    return 0;
}

int NcmIpcrEventAdvance(NcmIpcrEventRing *ring, uint32_t reportedConsumer)
{
    uint32_t expectedWrite;
    if (!ring || ring->count < 2 || ring->consumer >= ring->count ||
        ring->write >= ring->count || reportedConsumer >= ring->count)
        return -1;
    expectedWrite = ring->consumer ? ring->consumer - 1 : ring->count - 1;
    if (ring->write != expectedWrite || ring->consumer == reportedConsumer)
        return -1;
    ring->consumer = (ring->consumer + 1) % ring->count;
    ring->write = (ring->write + 1) % ring->count;
    return 0;
}

int NcmIpcrEventIndex(uint64_t base, uint32_t count, uint32_t elementBytes,
                      uint64_t address, uint32_t *index)
{
    uint64_t offset, bytes;
    if (!index || count < 2 || !elementBytes || address < base)
        return -1;
    bytes = (uint64_t)count * elementBytes;
    offset = address - base;
    if (offset >= bytes || offset % elementBytes)
        return -1;
    *index = (uint32_t)(offset / elementBytes);
    return 0;
}
