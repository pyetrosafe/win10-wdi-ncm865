#include "wmiconn.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void PutLe32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

int main(void)
{
    uint8_t mac[] = {2, 0x12, 0x34, 0x56, 0x78, 0x9a};
    uint8_t bssid[] = {2, 0xaa, 0xbb, 0xcc, 0xdd, 0xee};
    uint32_t create[NcmPeerCreateVdevWords];
    uint32_t up[NcmVdevUpWords];
    uint32_t auth[NcmPeerAuthorizeWords];
    uint8_t event[28];

    {
        uint32_t echo[NcmWmiEchoWords];
        uint8_t reply[24] = {2, 0, 12, 0};
        NcmWmiBuildEcho(echo, 0x01020304);
        assert(echo[0] == 0x00950004 && echo[1] == 0x01020304);
        PutLe32(reply + 8, 0x1d001);
        PutLe32(reply + 12, 0x00360004);
        PutLe32(reply + 16, echo[1]);
        assert(!NcmWmiMatchEcho(reply, 20, 2, echo[1]));
        assert(NcmWmiMatchEcho(reply, 20, 2, echo[1] + 1));
        assert(NcmWmiMatchEcho(reply, 20, 3, echo[1]));
        assert(NcmWmiMatchEcho(reply, 19, 2, echo[1]));
        reply[1] = 2;
        reply[2] = 16;
        reply[4] = 4;
        assert(!NcmWmiMatchEcho(reply, sizeof(reply), 2, echo[1]));
        reply[4] = 5;
        assert(NcmWmiMatchEcho(reply, sizeof(reply), 2, echo[1]));
        reply[4] = 4;
        reply[14] ^= 1;
        assert(NcmWmiMatchEcho(reply, sizeof(reply), 2, echo[1]));
    }

    assert(NcmWmiBuildPeerCreateVdev(create, NcmPeerCreateVdevWords, 3, mac, 0) == 0);
    assert(create[0] == 0x00610010 && create[1] == 3);
    assert(create[2] == 0x56341202 && create[3] == 0x9a78 && create[4] == 0);
    assert(NcmWmiBuildPeerCreateVdev(create, NcmPeerCreateVdevWords - 1, 3, mac, 0) != 0);
    assert(NcmWmiBuildPeerCreateVdev(create, NcmPeerCreateVdevWords, 0x10000, mac, 0) != 0);

    assert(NcmWmiBuildVdevUp(up, NcmVdevUpWords, 3, 0x1234, bssid) == 0);
    assert(up[0] == 0x005c0020 && up[1] == 3 && up[2] == 0x1234);
    assert(up[3] == 0xccbbaa02 && up[4] == 0xeedd);
    assert(up[5] == up[3] && up[6] == up[4] && up[7] == 0 && up[8] == 0);
    assert(NcmWmiBuildVdevUp(up, NcmVdevUpWords, 3, 0x4000, bssid) != 0);

    assert(NcmWmiBuildPeerAuthorize(auth, NcmPeerAuthorizeWords, 3, mac) == 0);
    assert(auth[0] == 0x00640014 && auth[1] == 3);
    assert(auth[2] == 0x56341202 && auth[3] == 0x9a78);
    assert(auth[4] == 3 && auth[5] == 1);

    memset(event, 0, sizeof(event));
    event[0] = 2;
    event[2] = 20;
    PutLe32(event + 8, 0x6006);
    PutLe32(event + 12, (0x1b2u << 16) | 12);
    PutLe32(event + 16, 3);
    memcpy(event + 20, mac, 6);
    assert(NcmWmiMatchPeerAssocConf(event, sizeof(event), 2, 3, mac) == 0);
    assert(NcmWmiMatchPeerAssocConf(event, sizeof(event), 2, 4, mac) != 0);
    assert(NcmWmiMatchPeerAssocConf(event, sizeof(event), 1, 3, mac) != 0);
    assert(NcmWmiMatchPeerAssocConf(event, sizeof(event) - 1, 2, 3, mac) != 0);
    event[2] = 19;
    assert(NcmWmiMatchPeerAssocConf(event, sizeof(event), 2, 3, mac) != 0);
    event[2] = 20; event[1] = 2; event[4] = 1;
    assert(NcmWmiMatchPeerAssocConf(event, sizeof(event), 2, 3, mac) != 0);
    event[1] = 0; event[4] = 0;
    PutLe32(event + 12, (0x1b2u << 16) | 16);
    assert(NcmWmiMatchPeerAssocConf(event, sizeof(event), 2, 3, mac) != 0);
    PutLe32(event + 12, (0x1b2u << 16) | 12);
    event[20] ^= 1;
    assert(NcmWmiMatchPeerAssocConf(event, sizeof(event), 2, 3, mac) != 0);

    {
        const uint8_t fixture[16] = {1, 2, 3, 4};
        uint32_t command[NcmInstallCcmpWords], status;
        uint8_t complete[40] = {2, 0, 32, 0};
        assert(!NcmWmiBuildCcmpKey(command, NcmInstallCcmpWords, mac, 1, 1,
                                    UINT64_C(0x010203040506), fixture));
        assert(command[0] == 0x00600064 && command[1] == 0 && command[4] == 1 && command[5] == 1);
        assert(command[6] == 4 && command[7] == 0x03040506 && command[8] == 0x0102);
        assert(command[21] == 16 && command[26] == 0x00110010 && command[27] == 0x04030201);
        assert(NcmWmiBuildCcmpKey(command, NcmInstallCcmpWords, mac, 1, 1, UINT64_C(1) << 48, fixture));
        memset(command, 0xff, sizeof(command));
        assert(NcmWmiClearCcmpKey(command, NcmClearCcmpWords - 1, mac, 2, 1));
        assert(!NcmWmiClearCcmpKey(command, NcmClearCcmpWords, mac, 2, 1));
        assert(command[0] == 0x00600064 && command[4] == 2 && command[5] == 1);
        assert(!command[6] && !command[7] && !command[21] && command[26] == 0x00110000);
        assert(command[27] == UINT32_MAX);
        PutLe32(complete + 8, 0x5003);
        PutLe32(complete + 12, 0x002a0018);
        memcpy(complete + 20, mac, 6);
        PutLe32(complete + 28, 1);
        PutLe32(complete + 32, 1);
        PutLe32(complete + 36, 3);
        assert(!NcmWmiMatchCcmpKey(complete, sizeof(complete), 2, mac, 1, 1, &status) && status == 3);
        assert(NcmWmiMatchCcmpKey(complete, sizeof(complete), 2, mac, 2, 1, &status));
        assert(NcmWmiMatchCcmpKey(complete, sizeof(complete) - 1, 2, mac, 1, 1, &status));
    }

    puts("WMI connection tests passed");
    return 0;
}
