#include "dpplan.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    NcmDpRingLocation p;
    NcmDpRingSpec spec;
    NcmReoDestinationStorage reo;
    NcmDpArenaPlan arena = {0x100003, 0x1000, 0};
    uint32_t offset = 0;
    uint64_t address = 0;
    NcmDpLinkAddress link;
    NcmDpLinkAddress idle[64];
    static NcmDpLinkAddress fullIdle[32768];
    uint32_t written = 0;
    assert(NcmDpBuildIdleEntries(idle, 64, 0x200000, 63 * 128, 0, 1,
                                 &written) == 0);
    assert(written == 63 && idle[0].addressLow == 0x200000);
    assert(idle[0].addressInfo == (((0x4000 + 63) << 3) << 12 | 0x100));
    assert(idle[62].addressLow == 0x201f00);
    assert(idle[63].addressLow == 0 && idle[63].addressInfo == 0);
    assert(NcmDpBuildIdleEntries(idle, 64, 0x200000, 62 * 128, 0, 1,
                                 &written) != 0);
    assert(NcmDpBuildIdleEntries(idle, 63, 0x200000, 8192, 0, 1,
                                 &written) != 0);
    assert(NcmDpBuildIdleEntries(fullIdle, 32768, 0x400000, 32767 * 128,
                                 0, 1, &written) == 0);
    assert(written == 32767 && fullIdle[32766].addressLow == 0x7fff00);
    assert(fullIdle[32767].addressLow == 0);
    assert(NcmDpEncodeLinkAddress(&link, UINT64_C(0x12abcdef80),
                                  0x12345, 1) == 0);
    assert(link.addressLow == 0xabcdef80 && link.addressInfo == 0x12345112);
    assert(NcmDpEncodeLinkAddress(&link, 0x123, 1, 1) != 0);
    assert(NcmDpEncodeLinkAddress(&link, UINT64_C(1) << 40, 1, 1) != 0);
    assert(NcmDpEncodeLinkAddress(&link, 0x1000, 0x100000, 1) != 0);
    assert(NcmDpEncodeLinkAddress(&link, 0x1000, 1, 16) != 0);
    assert(NcmDpReserve(&arena, 0x100, 64, &offset, &address) == 0);
    assert(offset == 61 && address == 0x100040 && arena.used == 0x13d);
    assert(NcmDpReserve(&arena, 4, 4, &offset, &address) == 0);
    assert(offset == 0x13d && address == 0x100140);
    assert(NcmDpReserve(&arena, 0x1000, 8, &offset, &address) != 0);
    assert(arena.used == 0x141);
    assert(NcmDpReserve(&arena, 4, 3, &offset, &address) != 0);
    arena.deviceBase = (UINT64_C(1) << 40) - 4;
    arena.bytes = 16;
    arena.used = 0;
    assert(NcmDpReserve(&arena, 8, 4, &offset, &address) != 0);
    assert(arena.used == 0);
    assert(NcmDpLocateRing(&p, NcmDpWbmIdle, 0) == 0);
    assert(p.r0 == 0x00a34d3c && p.r2 == 0x00a370b8 && p.ringId == 120);
    assert(NcmDpLocateRing(&p, NcmDpTclData, 2) == 0);
    assert(p.r0 == 0x00a449f0 && p.r2 == 0x00a46010 && p.completionRing == 4);
    assert(NcmDpLocateRing(&p, NcmDpTxCompletion, 1) == 0);
    assert(p.r0 == 0x00a34ef8 && p.r2 == 0x00a370d8 && p.ringId == 130);
    assert(NcmDpLocateRing(&p, NcmDpReoCommand, 0) == 0);
    assert(p.r0 == 0x00a3828c && p.r2 == 0x00a3b020 && p.ringId == 20);
    assert(NcmDpLocateRing(&p, NcmDpReoDestination, 1) == 0);
    assert(p.r0 == 0x00a3855c && p.r2 == 0x00a3b050 && p.ringId == 2);
    assert(!NcmDpLocateReoStorage(0, &reo));
    assert(!reo.extraArena && reo.ringOffset == 0x212000 && reo.producerOffset == 0x223010);
    assert(!NcmDpLocateReoStorage(1, &reo));
    assert(!reo.extraArena && reo.ringOffset == 0x234000 && reo.producerOffset == 0x223020);
    assert(!NcmDpLocateReoStorage(7, &reo));
    assert(reo.extraArena && reo.ringOffset == 0x50000 && reo.producerOffset == 0x60014);
    assert(NcmDpLocateReoStorage(8, &reo) != 0);
    assert(NcmDpLocateRing(&p, NcmDpTclData, 3) != 0);
    assert(NcmDpLocateRing(&p, NcmDpReoCommand, 1) != 0);
    assert(NcmDpCommonRingSpec(&spec, NcmDpTxCompletion, 2) == 0);
    assert(spec.entries == 32768 && spec.ringBytes == 1048576 &&
           spec.location.completionRing == 4);
    assert(NcmDpCommonRingSpec(&spec, NcmDpReoStatus, 0) == 0);
    assert(spec.entries == 2048 && spec.entryBytes == 112 &&
           spec.ringBytes == 229376);
    assert(NcmDpCommonRingSpec(&spec, NcmDpReoCommand, 0) == 0);
    assert(spec.entries == 128 && spec.entryBytes == 48);
    assert(NcmDpCommonRingSpec(&spec, NcmDpWbmIdle, 0) != 0);
    {
        uint32_t tx[NcmDpTxWords], source, reason, peer;
        uint64_t token = UINT64_C(0x4E434D0000000042);
        uint32_t reply[NcmDpTxWords] = {0x42, 0x4e434d00, 1u << 30, 0, 0, 0, 0, 7};
        assert(!NcmDpBuildStationTx(tx, 0x900000, 0x42, 36, 1, 6, 0, 0x4567, 0xabcd));
        assert(tx[0] == 0x900000 && tx[1] == 0x42500 && tx[2] == 24);
        assert(NcmHttTclMetadataV2Option == 0x00020405);
        assert(tx[3] == 0x08010000 && tx[4] == 36 && tx[5] == 1 && tx[6] == 0x00d04567 && !tx[7]);
        assert(NcmDpBuildStationTx(tx, 0x900001, 0x42, 36, 1, 6, 0, 0x4567, 0xabcd));
        assert(NcmDpBuildStationTx(tx, 0x900000, 0, 36, 1, 6, 0, 0x4567, 0xabcd));
        assert(NcmDpBuildStationTx(tx, UINT64_C(0xffffffff80), 1, 129, 1, 6, 0, 0x4567, 0xabcd));
        assert(NcmDpBuildStationTx(tx, 0x900000, 1, 36, 1, 7, 0, 0x4567, 0xabcd));
        assert(!NcmDpBuildStationTx(tx, 0x900000, 1, NcmDpStationTxMaxBytes, 1, 0, 7, 0x4567, 0xabcd));
        assert(tx[5] == 0x71);
        assert(NcmDpBuildStationTx(tx, 0x900000, 1, NcmDpStationTxMaxBytes + 1, 1, 0, 0, 0x4567, 0xabcd));
        assert(NcmDpBuildStationTx(tx, 0x900000, 1, 36, 1, 0, 16, 0x4567, 0xabcd));
        {
            uint32_t ext[NcmDpStationTxExtBytes / 4];
            assert(!NcmDpBuildStationTxExt(tx, 0x900080, 0x43, 1, 0, 0, 0x4567, 0xabcd));
            assert(tx[0] == 0x900080 && tx[1] == 0x43500 && tx[2] == 2);
            assert(tx[3] == 0x08050000 && tx[4] == (104 | (1u << 21)) && tx[5] == 1 && tx[6] == 0x00d04567);
            assert(!NcmDpBuildStationTxExtData(ext, 0x900000, 131));
            assert(ext[6] == 0x900000 && ext[7] == (131u << 16 | 0x3900u));
            assert(ext[18] == 0x80000100u && ext[25] == 0);
            assert(NcmDpBuildStationTxExtData(ext, 0, 131));
            assert(NcmDpBuildStationTxExtData(ext, 0x900000, 2305));
            assert(!NcmDpBuildStationTxExt(tx, 0x900080, 0x43, 2, 0, 0, 0x4567, 0xabcd));
            assert(tx[3] == 0x10050000);
            assert(NcmDpBuildStationTxExt(tx, 0x900001, 0x43, 1, 0, 0, 0x4567, 0xabcd));
        }
        assert(!NcmDpReadStationTxCompletion(reply, 0x42, token, &source, &reason, &peer));
        assert(!source && !reason && peer == 7);
        reply[0] ^= 1;
        assert(NcmDpReadStationTxCompletion(reply, 0x42, token, &source, &reason, &peer));
        reply[2] = (0x42u << 18) | (1u << 13);
        assert(!NcmDpReadStationTxCompletion(reply, 0x42, token, &source, &reason, &peer));
        assert(!source && reason == 1 && peer == 7);
        assert(NcmDpReadStationTxCompletion(reply, 0x43, token, &source, &reason, &peer));
        reply[2] |= 1u << 31;
        assert(NcmDpReadStationTxCompletion(reply, 0x42, token, &source, &reason, &peer));
    }
    assert(NcmDpStationTxDistance(1016, 8, 2) == 2);
    {
        uint32_t reply[NcmDpTxWords] = {103, 0, 1u << 30};
        assert(NcmDpStationTxBatchIndex(reply, 510, 100, 4) == 3);
        assert(NcmDpStationTxBatchIndex(reply, 510, 100, 3) < 0);
        assert(NcmDpStationTxBatchIndex(reply, 510, 104, 4) < 0);
        reply[2] = 1u << 18;
        assert(NcmDpStationTxBatchIndex(reply, 510, 100, 4) == 2);
        reply[2] = 110u << 18;
        assert(NcmDpStationTxBatchIndex(reply, 510, 100, NcmDpStationTxSlots) == 111);
        reply[2] = 111u << 18;
        assert(NcmDpStationTxBatchIndex(reply, 510, 100, NcmDpStationTxSlots) < 0);
        reply[2] = 511u << 18;
        assert(NcmDpStationTxBatchIndex(reply, 510, 100, 4) == 1);
        reply[2] = 0;
        assert(NcmDpStationTxBatchIndex(reply, 510, 100, 4) < 0);
        reply[2] = 512u << 18;
        assert(NcmDpStationTxBatchIndex(reply, 510, 100, 4) < 0);
    }
    assert(NcmDpStationTxDistance(1016, 8, 1) < 0);
    assert(NcmDpStationTxDistance(1016, 312, NcmDpStationTxSlots) == 40);
    assert(NcmDpStationTxDistance(1016, 376, NcmDpStationTxSlots) == 48);
    assert(NcmDpStationTxDistance(1016, 440, NcmDpStationTxSlots) == 56);
    assert(NcmDpStationTxDistance(1016, 496, NcmDpStationTxSlots) == 63);
    assert(NcmDpStationTxDistance(1016, 496, 62) < 0);
    assert(NcmDpStationTxDistance(1016, 1016, NcmDpStationTxSlots) == 0);
    assert(NcmDpStationTxDistance(8, 7, NcmDpStationTxSlots) < 0);
    assert(NcmDpStationTxDistance(1024, 0, NcmDpStationTxSlots) < 0);
    assert(NcmDpStationTxDistance(1016, 632, NcmDpStationTxSlots) == 80);
    assert(NcmDpStationTxDistance(1016, 888, NcmDpStationTxSlots) == 112);
    assert(NcmDpStationTxDistance(1016, 896, NcmDpStationTxSlots) < 0);
    assert(NcmDpStationTxDistance(504, 512, NcmDpStationTxSlots) == 1);
    puts("DP address plan tests passed");
    return 0;
}
