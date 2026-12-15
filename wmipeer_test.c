#include "wmipeer.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    uint8_t mac[] = {2,0x12,0x34,0x56,0x78,0x9a};
    uint32_t create[5], del[4], peer = 0;
    uint32_t map[] = {0x000c0001,0,0x1234001e,0x56341202,0xdead9a78};
    uint32_t unmap[] = {0x00040001,0,0x1234001f};
    uint32_t resp[] = {0x00140002,0,0x6007,0x01c3000c,0,0x56341202,0x00009a78,0};
    NcmHttStationPeer station = {0};
    assert(NcmWmiBuildPeerCreate(create, 5, mac) == 0);
    assert(create[0] == 0x00610010 && create[2] == 0x56341202 && create[3] == 0x9a78);
    assert(NcmWmiBuildPeerDelete(del, 4, mac) == 0 && del[0] == 0x0062000c);
    assert(NcmHttMatchPeerMap((const uint8_t *)map, sizeof(map), 1, mac, &peer) == 0);
    assert(peer == 0x1234);
    assert(NcmHttMatchPeerMap((const uint8_t *)map, sizeof(map) - 1, 1, mac, &peer) != 0);
    assert(!NcmHttMatchPeerUnmap((const uint8_t *)unmap, sizeof(unmap), 1, peer));
    assert(NcmHttMatchPeerUnmap((const uint8_t *)unmap, sizeof(unmap), 2, peer));
    assert(NcmHttMatchPeerUnmap((const uint8_t *)unmap, sizeof(unmap), 1, 0x1235));
    assert(NcmHttMatchPeerUnmap((const uint8_t *)unmap, sizeof(unmap) - 1, 1, peer));
    assert(!NcmHttObserveStationUnmap(&station, (const uint8_t *)unmap, sizeof(unmap), 1));
    station.mapped = 1;
    station.id = 0x1235;
    assert(!NcmHttObserveStationUnmap(&station, (const uint8_t *)unmap, sizeof(unmap), 1));
    station.id = peer;
    assert(NcmHttObserveStationUnmap(&station, (const uint8_t *)unmap, sizeof(unmap), 1));
    assert(station.unmapped);
    assert(!NcmHttObserveStationUnmap(&station, (const uint8_t *)unmap, sizeof(unmap), 1));
    unmap[2] |= 1 << 8;
    assert(NcmHttMatchPeerUnmap((const uint8_t *)unmap, sizeof(unmap), 1, peer));
    assert(NcmWmiMatchPeerDelete((const uint8_t *)resp, sizeof(resp), 2, mac) == 0);
    resp[3] = 0x01c30010;
    assert(NcmWmiMatchPeerDelete((const uint8_t *)resp, sizeof(resp), 2, mac) != 0);
    resp[0] = 0x00180002;
    assert(NcmWmiMatchPeerDelete((const uint8_t *)resp, sizeof(resp), 2, mac) == 0);
    assert(NcmWmiMatchPeerDelete((const uint8_t *)resp, sizeof(resp) - 1, 2, mac) != 0);
    resp[5] ^= 1;
    assert(NcmWmiMatchPeerDelete((const uint8_t *)resp, sizeof(resp), 2, mac) != 0);
    mac[0] = 1;
    assert(NcmWmiBuildPeerCreate(create, 5, mac) != 0);
    puts("WMI peer and HTT peer-map tests passed");
    return 0;
}
