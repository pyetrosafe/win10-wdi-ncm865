#include "ceplan.h"

enum {
    NcmCeSrcBase = 0x01b80000,
    NcmCeDstBase = 0x01b81000,
    NcmCeStride = 0x2000,
    NcmCeStatusOffset = 0x58,
    NcmCePointerOffset = 0x400
};

int NcmCePlanRing(NcmCeRingPlan *plan, NcmCeRingKind kind, uint32_t ce,
                  uint32_t entries, uint64_t ringDma, uint64_t remoteDma)
{
    uint32_t entryDwords, ringId, bank, offset, size;

    if (!plan || ce >= 12 || !entries || (entries & (entries - 1)) ||
        (ringDma & 7) || (remoteDma & 3) ||
        ringDma >= (UINT64_C(1) << 40) || remoteDma >= (UINT64_C(1) << 40))
        return -1;

    switch (kind) {
    case NcmCeSource:
        bank = NcmCeSrcBase + ce * NcmCeStride;
        offset = 0;
        entryDwords = 4;
        ringId = 64 + ce;
        break;
    case NcmCeReceiveBuffer:
        bank = NcmCeDstBase + ce * NcmCeStride;
        offset = 0;
        entryDwords = 2;
        ringId = 81 + ce;
        break;
    case NcmCeReceiveStatus:
        bank = NcmCeDstBase + ce * NcmCeStride;
        offset = NcmCeStatusOffset;
        entryDwords = 4;
        ringId = 100 + ce;
        break;
    default:
        return -1;
    }
    if (entries > 0xffffu / entryDwords)
        return -1;
    size = entries * entryDwords;
    plan->bank = bank;
    plan->r0 = bank + offset;
    plan->r2 = bank + NcmCePointerOffset +
               (kind == NcmCeReceiveStatus ? 8 : 0);
    plan->ringId = ringId;
    plan->entryDwords = entryDwords;
    plan->ringDwords = size;
    plan->baseLow = (uint32_t)ringDma;
    plan->baseHighSize = (uint32_t)(ringDma >> 32) | (size << 8);
    plan->remotePointerLow = (uint32_t)remoteDma;
    plan->remotePointerHigh = (uint32_t)(remoteDma >> 32);
    plan->idRegister = entryDwords |
        (kind == NcmCeReceiveStatus ? ringId << 8 : 0);
    plan->miscRegister = kind == NcmCeReceiveStatus ? 0x40 : 0x42;
    return 0;
}

int NcmCeEncodeReceive(uint32_t descriptor[2], uint64_t bufferDma)
{
    if (!descriptor || (bufferDma & 3) || bufferDma >= (UINT64_C(1) << 40))
        return -1;
    descriptor[0] = (uint32_t)bufferDma;
    descriptor[1] = (uint32_t)(bufferDma >> 32);
    return 0;
}
