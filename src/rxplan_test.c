#include "rxplan.h"
#include "httplan.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void TestRefill(void)
{
    NcmRxRefill refill;
    NcmRxRecord records[NcmRxBufferCount];
    NcmDpLinkAddress ring[NcmRxRefillEntries];
    uint64_t spt[512];
    uint32_t i;
    assert(!NcmRxPrepare(ring, NcmRxRefillEntries, records, spt, NcmRxBufferCount,
                         0x400000, 2048, 256, 6));
    NcmRxRefillInit(&refill);
    assert(NcmRxRefillObserve(&refill, 1) < 0);
    assert(NcmRxRefillObserve(&refill, 514) < 0 && refill.tail == 0);
    assert(NcmRxRefillRepost(&refill, 0, records, &ring[refill.head]) < 0);
    for (i = 0; i < 3 * NcmRxRefillEntries; ++i) {
        uint32_t slot = i % NcmRxBufferCount;
        uint32_t nextTail = (i + 1) % NcmRxRefillEntries;
        uint32_t head = refill.head;
        assert(!NcmRxRefillObserve(&refill, nextTail * NcmRxRefillWords));
        assert(!NcmRxRefillRepost(&refill, slot, &records[slot], &ring[head]));
        assert(NcmRxFindRecord(records, NcmRxBufferCount, &ring[head], spt[slot]) == (int)slot);
        assert(NcmRxRefillRepost(&refill, slot, &records[slot], &ring[refill.head]) < 0);
    }
    assert(refill.tail == 0 && refill.head == NcmRxBufferCount);
}

static void TestCcmpReceive(void)
{
    static const uint8_t sta[6] = {2, 0, 0, 0, 0, 1};
    static const uint8_t ap[6] = {2, 0, 0, 0, 0, 2};
    static const uint8_t source[6] = {2, 0, 0, 0, 0, 3};
    static const uint8_t snap[8] = {0xaa, 0xaa, 3, 0, 0, 0, 8, 0};
    uint8_t buffer[NcmHttRxPayloadOffset + 40] = {0}, frame[40];
    uint8_t *mpdu = buffer + NcmHttRxMpduStartOffset + 8;
    uint8_t *payload = buffer + NcmHttRxPayloadOffset;
    NcmRxCcmpPacket packet;

    buffer[80] = 20;
    buffer[85] = 2;
    buffer[135] = 0x80;
    buffer[144] = 0x84;
    buffer[145] = 0xe1; /* MPDU_START tag 194, payload length 120. */
    buffer[146] = 1;
    mpdu[12] = 2;
    mpdu[16] = 1;
    mpdu[28] = 6 << 2;
    mpdu[44] = 0xdd; /* Frame control, three addresses, sequence and QoS. */
    mpdu[45] = 2;
    mpdu[46] = 5; /* From DS and protected. */
    mpdu[56] = 0x88;
    mpdu[57] = 0x42;
    mpdu[86] = 7;
    memcpy(mpdu + 60, sta, sizeof(sta));
    memcpy(mpdu + 66, ap, sizeof(ap));
    memcpy(mpdu + 72, source, sizeof(source));
    memcpy(payload, sta, sizeof(sta));
    memcpy(payload + 6, source, sizeof(source));
    payload[12] = 8;
    assert(NcmRxCopyStationCcmp(frame, sizeof(frame), buffer, sizeof(buffer), 20, sta, ap, &packet) == 40);
    assert(packet.trafficClass == 7 && !packet.group && !packet.keyIndex);
    assert(packet.packetNumber == UINT64_C(0x100000002) && frame[1] == 0x42 && frame[24] == 7);
    mpdu[57] |= 0x08;
    assert(NcmRxCopyStationCcmp(frame, sizeof(frame), buffer, sizeof(buffer), 20, sta, ap, &packet) == 40);
    assert(frame[1] == 0x4a);
    mpdu[57] = 0x42;
    assert(!memcmp(frame + 26, snap, sizeof(snap)));
    assert(!NcmRxCopyStationCcmp(frame, sizeof(frame) - 1, buffer, sizeof(buffer), 20, sta, ap, &packet));
    buffer[133] = 4; /* Unprotected frame from RX decrypt status. */
    assert(!NcmRxCopyStationCcmp(frame, sizeof(frame), buffer, sizeof(buffer), 20, sta, ap, &packet));
    buffer[133] = 0;
    mpdu[66] ^= 4;
    assert(!NcmRxCopyStationCcmp(frame, sizeof(frame), buffer, sizeof(buffer), 20, sta, ap, &packet));
    mpdu[66] ^= 4;
    mpdu[86] |= 0x80;
    assert(!NcmRxCopyStationCcmp(frame, sizeof(frame), buffer, sizeof(buffer), 20, sta, ap, &packet));
    mpdu[86] = 7;
    buffer[80] = 38;
    buffer[85] = 1; /* Native Wi-Fi with QoS stripped by decapsulation. */
    memcpy(payload, mpdu + 56, 24);
    payload[0] = 0x08;
    memcpy(payload + 24, snap, sizeof(snap));
    memset(payload + 32, 0x5a, 6);
    assert(NcmRxCopyStationCcmp(frame, sizeof(frame), buffer, sizeof(buffer), 38,
                                sta, ap, &packet) == 40);
    assert(frame[0] == 0x88 && frame[24] == 7 && packet.trafficClass == 7);
    assert(!memcmp(frame + 26, snap, sizeof(snap)) && frame[39] == 0x5a);
    payload[24] ^= 1;
    assert(!NcmRxCopyStationCcmp(frame, sizeof(frame), buffer, sizeof(buffer), 38,
                                 sta, ap, &packet));
}

int main(void)
{
    NcmDpLinkAddress ring[8];
    NcmRxRecord records[4];
    uint64_t spt[512] = {0};
    TestRefill();
    TestCcmpReceive();
    assert(NcmRxPrepare(ring, 8, records, spt, 4, 0x400000, 2048, 256, 6) == 0);
    assert(ring[0].addressLow == 0x400000 && ring[0].addressInfo == 0x20000600);
    assert(ring[3].addressLow == 0x401800 && records[3].cookie == 0x20003);
    assert(spt[3] == (uint64_t)(uintptr_t)&records[3]);
    assert(ring[4].addressLow == 0 && ring[4].addressInfo == 0);
    assert(NcmRxFindRecord(records, 4, &ring[3], spt[3]) == 3);
    assert(NcmRxFindRecord(records, 4, &ring[3], 0) == 3);
    assert(NcmRxFindRecord(records, 4, &ring[3], spt[2]) < 0);
    assert(NcmRxFindRecord(records, 3, &ring[3], 0) < 0);
    assert(NcmRxFindRecord(records, 4, &ring[4], 0) < 0);
    {
        uint32_t length, received[NcmReoDestinationWords] = {0};
        received[0] = ring[3].addressLow;
        received[1] = ring[3].addressInfo;
        received[4] = (100u << 3) | 3u;
        received[5] = (uint32_t)spt[3];
        received[6] = (uint32_t)(spt[3] >> 32);
        received[7] = 2;
        assert(NcmRxReoBuffer(received, records, 4, &length) == 3 && length == 100);
        received[7] |= 1;
        assert(NcmRxReoBuffer(received, records, 4, &length) < 0 && length == 0);
        received[7] = 2;
        received[4] |= 4;
        assert(NcmRxReoBuffer(received, records, 4, &length) == 3 && length == 0);
        received[4] = (2049u << 3) | 3u;
        assert(NcmRxReoBuffer(received, records, 4, &length) == 3 && length == 0);
    }
    ring[3].addressInfo ^= 1u << 21; /* cookie from a different SPT */
    assert(NcmRxFindRecord(records, 4, &ring[3], 0) < 0);
    ring[3].addressInfo ^= 1u << 21;
    ring[3].addressLow ^= 128;
    assert(NcmRxFindRecord(records, 4, &ring[3], 0) < 0);
    assert(NcmRxPrepare(ring, 4, records, spt, 4, 0x400000, 2048, 256, 6) != 0);
    assert(NcmRxPrepare(ring, 8, records, spt, 4, 0x400001, 2048, 256, 6) != 0);
    assert(NcmRxPrepare(ring, 8, records, spt, 4, (UINT64_C(1)<<40)-2048,
                        2048, 256, 6) != 0);
    {
        uint8_t buffer[NcmHttRxPayloadOffset + 40] = {0};
        uint8_t *payload = buffer + NcmHttRxPayloadOffset + 2;
        NcmRxMsdu msdu;
        buffer[51] = 8; /* two bytes of L3 padding */
        buffer[80] = 18;
        buffer[85] = 2; /* Ethernet II */
        buffer[135] = 0x80;
        payload[12] = 0x88;
        payload[13] = 0x8e;
        assert(!NcmRxReadMsdu(buffer, sizeof(buffer), 18, &msdu));
        assert(msdu.payload == payload && NcmRxIsEapol(&msdu));
        payload[17] = 1; /* declared body is longer than the available bytes */
        assert(!NcmRxIsEapol(&msdu));
        assert(NcmRxReadMsdu(buffer, NcmHttRxPayloadOffset + 19, 18, &msdu) < 0);
        assert(NcmRxReadMsdu(buffer, sizeof(buffer), 17, &msdu) < 0);
        buffer[131] = 0x80; /* FCS error */
        assert(NcmRxReadMsdu(buffer, sizeof(buffer), 18, &msdu) < 0);
        buffer[131] = 0;
        buffer[135] = 0; /* completion bit missing */
        assert(NcmRxReadMsdu(buffer, sizeof(buffer), 18, &msdu) < 0);

        buffer[135] = 0x80;
        buffer[80] = 36;
        buffer[85] = 1; /* Native Wi-Fi, three-address data */
        payload[0] = 0x08;
        payload[1] = 2;
        payload[24] = payload[25] = 0xaa;
        payload[26] = 3;
        payload[30] = 0x88;
        payload[31] = 0x8e;
        assert(!NcmRxReadMsdu(buffer, sizeof(buffer), 36, &msdu));
        assert(NcmRxIsEapol(&msdu));
        payload[1] |= 0x40;
        assert(!NcmRxIsEapol(&msdu));
    }
    {
        static const uint8_t sta[] = {2, 0, 0, 0, 0, 1};
        static const uint8_t ap[] = {2, 0, 0, 0, 0, 2};
        static const uint8_t snap[] = {0xaa, 0xaa, 3, 0, 0, 0, 0x88, 0x8e};
        uint8_t eth[24] = {0}, native[48], copy[48];
        NcmRxMsdu msdu = {eth, sizeof(eth), 2};
        memcpy(eth, sta, sizeof(sta));
        memcpy(eth + 6, ap, sizeof(ap));
        eth[12] = 0x88; eth[13] = 0x8e;
        eth[14] = 2; eth[15] = 3; eth[17] = 3;
        eth[18] = 0x17; eth[19] = 0x18; eth[20] = 0x19;
        memset(native, 0xa5, sizeof(native));
        assert(NcmRxCopyStationEapol(native, 38, &msdu, sta, ap) == 0);
        assert(native[0] == 0xa5);
        assert(NcmRxCopyStationEapol(native, sizeof(native), &msdu, sta, ap) == 39);
        assert(native[0] == 8 && native[1] == 2 && !memcmp(native + 4, sta, sizeof(sta)));
        assert(!memcmp(native + 10, ap, sizeof(ap)) && !memcmp(native + 16, ap, sizeof(ap)));
        assert(!memcmp(native + 24, snap, sizeof(snap)));
        assert(!memcmp(native + 32, eth + 14, 7) && native[39] == 0xa5);
        assert(NcmRxCopyStationEapol(native, sizeof(native), &msdu, ap, sta) == 0);
        eth[17] = 12;
        assert(NcmRxCopyStationEapol(native, sizeof(native), &msdu, sta, ap) == 0);
        msdu.payload = native;
        msdu.bytes = 39;
        msdu.format = 1;
        assert(NcmRxCopyStationEapol(copy, sizeof(copy), &msdu, sta, ap) == 39);
        assert(!memcmp(native, copy, 39));
        native[21] ^= 1;
        assert(NcmRxCopyStationEapol(copy, sizeof(copy), &msdu, sta, ap) == 0);
    }
    puts("RX descriptor preparation tests passed");
    return 0;
}
