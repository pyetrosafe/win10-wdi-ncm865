#include "peerassoc.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    NcmPeerAssoc arg = {0};
    uint32_t out[NcmPeerAssocMaxWords], n, i;
    arg.mac[0] = 2; arg.mac[5] = 1;
    arg.vdevId = 3; arg.associationId = 17; arg.peerFlags = 0x20;
    arg.capabilities = 0x11; arg.listenInterval = 10; arg.maxMpdu = 4096;
    arg.rateCount = 5;
    for (i = 0; i < arg.rateCount; ++i) arg.rates[i] = (uint8_t)(i + 1);
    assert(NcmWmiBuildPeerAssoc(out, 80, &n, &arg) == 0);
    assert(n == 76 && out[0] == 0x006500f4 && out[1] == 2 && out[2] == 0x100);
    assert(out[3] == 3 && out[4] == 1 && out[5] == 17 && out[6] == 0x20);
    assert(out[7] == 0x11 && out[8] == 10 && out[10] == 4096);
    assert(out[13] == 1 && out[15] == 1 && out[18] == 5 && out[45] == 0xffffffff);
    assert(out[62] == 0x00110008 && out[63] == 0x04030201 && out[64] == 5);
    assert(out[65] == 0x00110000 && out[66] == 0x00660014);
    assert(out[72] == 0x00120000 && out[75] == 0x00120000);
    memset(out, 0xa5, sizeof(out));
    assert(NcmWmiBuildPeerAssoc(out, 75, &n, &arg) != 0);
    assert(n == 0 && out[0] == 0xa5a5a5a5);
    arg.associationId = 0;
    assert(NcmWmiBuildPeerAssoc(out, 80, &n, &arg) != 0);
    arg.associationId = 1; arg.rateCount = 13;
    assert(NcmWmiBuildPeerAssoc(out, 80, &n, &arg) != 0);
    arg.rateCount = NcmPeerAssocMaxRates;
    arg.maxMpdu = 0;
    assert(NcmWmiBuildPeerAssoc(out, NcmPeerAssocMaxWords, &n, &arg) == 0);
    assert(n == NcmPeerAssocMaxWords - 4 && out[10] == 0);
    arg.htMcs = 0xffff;
    arg.htAmpdu = 0x0d;
    assert(!NcmWmiBuildPeerAssoc(out, NcmPeerAssocMaxWords, &n, &arg));
    assert(n == NcmPeerAssocMaxWords && out[6] == 0x1022 && out[10] == 16383);
    assert(out[11] == 1 && out[12] == 9 && out[13] == 2 && out[15] == 5 && out[19] == 16);
    assert(out[66] == 0x00110010 && out[67] == 0x03020100 && out[70] == 0x0f0e0d0c);
    arg.ht20Sgi = 1;
    assert(!NcmWmiBuildPeerAssoc(out, NcmPeerAssocMaxWords, &n, &arg));
    assert(out[9] == 0x2c && out[12] == 13);
    arg.ht20Sgi = 0;
    arg.peerFlags = 4;
    arg.vht80 = 1;
    arg.vhtRxMcsMap = 0xfffa;
    arg.vhtTxMcsMap = 0xfffe;
    arg.vhtCapabilities = 3u << 23;
    assert(!NcmWmiBuildPeerAssoc(out, NcmPeerAssocMaxWords, &n, &arg));
    assert(out[6] == 0x06001006 && out[10] == 65535);
    assert(out[13] == 2 && out[14] == arg.vhtCapabilities && out[15] == 10);
    assert(out[71] == 0x00660014 && out[73] == 0xfffa && out[75] == 0xfffe);
    arg.htLdpc = 1;
    assert(!NcmWmiBuildPeerAssoc(out, NcmPeerAssocMaxWords, &n, &arg));
    assert(out[6] == 0x06001006 && out[9] == 0x0c);
    arg.vhtCapabilities |= 0x10;
    assert(!NcmWmiBuildPeerAssoc(out, NcmPeerAssocMaxWords, &n, &arg));
    assert(out[6] == 0x06011006 && out[9] == 0x0d);
    arg.htLdpc = 0;
    assert(!NcmWmiBuildPeerAssoc(out, NcmPeerAssocMaxWords, &n, &arg));
    assert(out[6] == 0x06001006 && out[9] == 0x0c);
    arg.vhtRxMcsMap = 0xffaa;
    arg.vhtTxMcsMap = 0xffa9;
    assert(!NcmWmiBuildPeerAssoc(out, NcmPeerAssocMaxWords, &n, &arg));
    assert(out[73] == 0xfffa && out[75] == 0xfff9);
    arg.vhtRxMcsMap = 0xffff;
    assert(NcmWmiBuildPeerAssoc(out, NcmPeerAssocMaxWords, &n, &arg) && n == 0);
    arg.vhtRxMcsMap = 0xfffa;
    arg.htMcs = 0;
    assert(NcmWmiBuildPeerAssoc(out, NcmPeerAssocMaxWords, &n, &arg) && n == 0);
    puts("WMI peer association serialization tests passed");
    return 0;
}
