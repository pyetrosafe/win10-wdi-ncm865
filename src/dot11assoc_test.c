#include "dot11assoc.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void Put16(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void PutMac(uint8_t *p, const uint8_t m[6])
{
    memcpy(p, m, 6);
}

int main(void)
{
    uint8_t sta[] = {2, 0x12, 0x34, 0x56, 0x78, 0x9a};
    uint8_t ap[] = {2, 0xaa, 0xbb, 0xcc, 0xdd, 0xee};
    uint8_t auth[NcmAuthOpenBytes];
    uint8_t rsn[NcmRsnPskCcmpBytes];
    uint8_t assoc[80];
    uint8_t finalEapol[131] = {0};
    uint8_t ethernet[sizeof(finalEapol) - NcmEapolEthernetHeaderDelta];
    uint8_t resp[64];
    uint32_t status = 0xffffffff, aid = 0xffffffff;
    int bytes;

    assert(NcmDot11BuildAuthOpen(auth, sizeof(auth), ap, sta, 5) == NcmAuthOpenBytes);
    assert(auth[0] == 0xb0 && auth[1] == 0);
    assert(memcmp(auth + 4, ap, 6) == 0 && memcmp(auth + 10, sta, 6) == 0);
    assert(memcmp(auth + 16, ap, 6) == 0);
    assert(auth[22] == 0x50 && auth[23] == 0);
    assert(auth[24] == 0 && auth[25] == 0);
    assert(auth[26] == 1 && auth[27] == 0);
    assert(auth[28] == 0 && auth[29] == 0);
    assert(NcmDot11BuildAuthOpen(auth, NcmAuthOpenBytes - 1, ap, sta, 5) < 0);

    assert(NcmDot11BuildEapolStart(assoc, NcmEapolStartBytes - 1, ap, sta, 6) < 0);
    assert(NcmDot11BuildEapolStart(assoc, sizeof(assoc), ap, sta, 6) == NcmEapolStartBytes);
    assert(assoc[0] == 8 && assoc[1] == 1 && memcmp(assoc + 4, ap, 6) == 0);
    assert(memcmp(assoc + 10, sta, 6) == 0 && memcmp(assoc + 16, ap, 6) == 0);
    assert(assoc[22] == 0x60 && assoc[30] == 0x88 && assoc[31] == 0x8e);
    assert(NcmDot11IsStationEapol(assoc, NcmEapolStartBytes, ap, sta));
    assert(NcmDot11StationDataTid(assoc, NcmEapolStartBytes, ap, sta) == 0);
    assert(!NcmDot11IsStationEapol(assoc, NcmEapolStartBytes - 1, ap, sta));
    assoc[4] ^= 4;
    assert(!NcmDot11IsStationEapol(assoc, NcmEapolStartBytes, ap, sta));
    assoc[4] ^= 4;
    assoc[35] = 1;
    assert(!NcmDot11IsStationEapol(assoc, NcmEapolStartBytes, ap, sta));
    assoc[35] = 0;
    assert(assoc[32] == 2 && assoc[33] == 1 && !assoc[34] && !assoc[35]);

    memcpy(finalEapol, assoc, NcmEapolStartBytes);
    finalEapol[33] = 3;
    finalEapol[35] = 95;
    finalEapol[36] = 2;
    finalEapol[37] = 3;
    finalEapol[38] = 0x0a;
    assert(NcmDot11IsStationEapol(finalEapol, sizeof(finalEapol), ap, sta));
    assert(NcmDot11IsWpa2FinalEapol(finalEapol, sizeof(finalEapol)));
    assert(NcmDot11CopyFinalEapolEthernet(ethernet, sizeof(ethernet), finalEapol,
                                           sizeof(finalEapol), ap, sta) == sizeof(ethernet));
    assert(!memcmp(ethernet, ap, 6) && !memcmp(ethernet + 6, sta, 6));
    assert(ethernet[12] == 0x88 && ethernet[13] == 0x8e);
    assert(!memcmp(ethernet + 14, finalEapol + 32, sizeof(finalEapol) - 32));
    assert(!NcmDot11CopyFinalEapolEthernet(ethernet, sizeof(ethernet) - 1, finalEapol,
                                            sizeof(finalEapol), ap, sta));
    assert(!NcmDot11CopyFinalEapolEthernet(ethernet, sizeof(ethernet), finalEapol,
                                            sizeof(finalEapol), sta, ap));
    assert(!NcmDot11IsWpa2FinalEapol(finalEapol, sizeof(finalEapol) - 1));
    finalEapol[38] |= 0x80;
    assert(!NcmDot11IsWpa2FinalEapol(finalEapol, sizeof(finalEapol)));
    assert(!NcmDot11CopyFinalEapolEthernet(ethernet, sizeof(ethernet), finalEapol,
                                            sizeof(finalEapol), ap, sta));
    finalEapol[38] &= 0x7f;
    finalEapol[37] = 2;
    assert(!NcmDot11IsWpa2FinalEapol(finalEapol, sizeof(finalEapol)));
    finalEapol[37] = 3;
    finalEapol[130] = 1;
    assert(!NcmDot11IsWpa2FinalEapol(finalEapol, sizeof(finalEapol)));
    memmove(finalEapol + 26, finalEapol + 24, 12);
    finalEapol[0] = 0x88;
    finalEapol[1] |= 0x40;
    finalEapol[24] = 7;
    assert(NcmDot11StationDataTid(finalEapol, 38, ap, sta) == 7);
    assert(NcmDot11StationDataTid(finalEapol, 38, sta, ap) < 0);
    assert(NcmDot11StationDataTid(finalEapol, 33, ap, sta) < 0);
    finalEapol[24] |= 0x80;
    assert(NcmDot11StationDataTid(finalEapol, 38, ap, sta) < 0);

    assert(NcmDot11BuildRsnPskCcmp(rsn, sizeof(rsn)) == NcmRsnPskCcmpBytes);
    assert(rsn[0] == 48 && rsn[1] == 20 && rsn[2] == 1 && rsn[3] == 0);
    assert(rsn[4] == 0x00 && rsn[5] == 0x0f && rsn[6] == 0xac && rsn[7] == 0x04);
    assert(rsn[10] == 0x00 && rsn[11] == 0x0f && rsn[12] == 0xac && rsn[13] == 0x04);
    assert(rsn[16] == 0x00 && rsn[17] == 0x0f && rsn[18] == 0xac && rsn[19] == 0x02);
    assert(rsn[20] == 0 && rsn[21] == 0);

    bytes = NcmDot11BuildAssocRequest(assoc, sizeof(assoc), ap, sta, 1, 10,
                                      (const uint8_t *)"test", 4, 1, NcmDot11AssocErp, 0);
    assert(bytes == 72);
    assert(assoc[0] == 0x00 && assoc[1] == 0);
    assert(memcmp(assoc + 4, ap, 6) == 0 && memcmp(assoc + 10, sta, 6) == 0);
    assert(memcmp(assoc + 16, ap, 6) == 0);
    assert(assoc[22] == 0x10 && assoc[23] == 0);
    assert(assoc[24] == 0x11 && assoc[25] == 0x00);
    assert(assoc[26] == 10 && assoc[27] == 0);
    assert(assoc[28] == 0 && assoc[29] == 4 && memcmp(assoc + 30, "test", 4) == 0);
    assert(assoc[34] == 1 && assoc[35] == 8 && assoc[36] == 0x82 && assoc[43] == 0x24);
    assert(assoc[44] == 50 && assoc[45] == 4 && assoc[46] == 0x30 && assoc[49] == 0x6c);
    assert(assoc[50] == 48 && assoc[51] == 20 && assoc[52] == 1 && assoc[53] == 0);
    assert(NcmDot11BuildAssocRequest(assoc, 71, ap, sta, 1, 10,
                                     (const uint8_t *)"test", 4, 1, NcmDot11AssocErp, 0) < 0);

    bytes = NcmDot11BuildAssocRequest(assoc, sizeof(assoc), ap, sta, 1, 10,
                                      (const uint8_t *)"test", 4, 0, NcmDot11AssocErp, 0);
    assert(bytes == 50);
    assert(assoc[24] == 0x01 && assoc[25] == 0);

    memset(resp, 0, sizeof(resp));
    resp[0] = 0xb0;
    PutMac(resp + 4, sta);
    PutMac(resp + 10, ap);
    PutMac(resp + 16, ap);
    Put16(resp + 24, 0);
    Put16(resp + 26, 2);
    Put16(resp + 28, 0);
    assert(NcmDot11MatchAuthResponse(resp, 30, ap, sta, &status) == 0 && status == 0);
    resp[1] = 0x08;
    assert(NcmDot11MatchAuthResponse(resp, 30, ap, sta, &status) == 0 && status == 0);
    resp[1] = 0x0c;
    assert(NcmDot11MatchAuthResponse(resp, 30, ap, sta, &status) != 0);
    resp[1] = 0;
    Put16(resp + 26, 1);
    assert(NcmDot11MatchAuthResponse(resp, 30, ap, sta, &status) != 0);
    Put16(resp + 26, 2);
    Put16(resp + 28, 37);
    assert(NcmDot11MatchAuthResponse(resp, 30, ap, sta, &status) == 0 && status == 37);
    resp[10] ^= 1;
    assert(NcmDot11MatchAuthResponse(resp, 30, ap, sta, &status) != 0);

    memset(resp, 0, sizeof(resp));
    resp[0] = 0x10;
    PutMac(resp + 4, sta);
    PutMac(resp + 10, ap);
    PutMac(resp + 16, ap);
    Put16(resp + 24, 1);
    Put16(resp + 26, 0);
    Put16(resp + 28, 0xc001);
    assert(NcmDot11MatchAssocResponse(resp, 30, ap, sta, &status, &aid) == 0);
    assert(status == 0 && aid == 1);
    resp[1] = 0x08;
    assert(NcmDot11MatchAssocResponse(resp, 30, ap, sta, &status, &aid) == 0);
    resp[1] = 0x0c;
    assert(NcmDot11MatchAssocResponse(resp, 30, ap, sta, &status, &aid) != 0);
    resp[1] = 0;
    Put16(resp + 28, 0xc000);
    assert(NcmDot11MatchAssocResponse(resp, 30, ap, sta, &status, &aid) != 0);
    Put16(resp + 28, 0xc7d8);
    assert(NcmDot11MatchAssocResponse(resp, 30, ap, sta, &status, &aid) != 0);
    Put16(resp + 28, 0xc7d7);
    assert(NcmDot11MatchAssocResponse(resp, 30, ap, sta, &status, &aid) == 0 && aid == 2007);
    Put16(resp + 26, 17);
    assert(NcmDot11MatchAssocResponse(resp, 30, ap, sta, &status, &aid) == 0 && status == 17);
    assert(NcmDot11MatchAssocResponse(resp, 29, ap, sta, &status, &aid) != 0);

    {
        static const uint8_t ies[] = {1, 3, 0x82, 0x8c, 0x12, 50, 3, 0x0c, 0x7e, 0x6c};
        NcmDot11AssocRates result;
        Put16(resp + 24, 0x11);
        Put16(resp + 26, 0);
        memcpy(resp + NcmAssocRespBytes, ies, sizeof(ies));
        assert(NcmDot11ParseAssocRates(resp, NcmAssocRespBytes + sizeof(ies), &result) == 0);
        assert(result.capabilities == 0x11 && result.rateCount == 4);
        assert(result.rates[0] == 2 && result.rates[1] == 12 &&
               result.rates[2] == 18 && result.rates[3] == 108);
        assert(NcmDot11ParseAssocRates(resp, NcmAssocRespBytes + sizeof(ies) - 1, &result) != 0);
        resp[NcmAssocRespBytes + 8] |= 0x80;
        assert(NcmDot11ParseAssocRates(resp, NcmAssocRespBytes + sizeof(ies), &result) != 0);
    }

    {
        uint8_t ies[54] = {45, 26, 0x0c, 0, 0x0d, 0xff, 0x80};
        uint8_t htAssoc[109];
        uint8_t htResponse[NcmAssocRespBytes + 3 + sizeof(ies)] = {0};
        NcmDot11AssocRates rates;
        uint8_t ampdu = 0;
        const uint8_t wmm[] = {221, 24, 0, 0x50, 0xf2, 2, 1, 1};
        memcpy(ies + 28, wmm, sizeof(wmm));
        assert(NcmDot11Ht20Mcs(ies, sizeof(ies), &ampdu) == 0x80ff && ampdu == 0x0d);
        ies[2] = 0;
        assert(NcmDot11Ht20Mcs(ies, sizeof(ies), &ampdu) == 0xff);
        assert(!NcmDot11Ht20Mcs(ies, sizeof(ies) - 1, &ampdu));
        assert(!NcmDot11Ht20Mcs(ies, 28, &ampdu));
        bytes = NcmDot11BuildAssocRequest(htAssoc, sizeof(htAssoc), ap, sta, 1, 10,
                                          (const uint8_t *)"test", 4, 1, NcmDot11AssocHt20, 0);
        assert(bytes == 109 && htAssoc[72] == 45 && htAssoc[100] == 221);
        assert(!(htAssoc[74] & 0x20));
        bytes = NcmDot11BuildAssocRequest(htAssoc, sizeof(htAssoc), ap, sta, 1, 10,
            (const uint8_t *)"test", 4, 1, NcmDot11AssocHt20Sgi, 0);
        assert(bytes == 109 && (htAssoc[74] & 0x22) == 0x20);
        htResponse[NcmAssocRespBytes] = 1;
        htResponse[NcmAssocRespBytes + 1] = 1;
        htResponse[NcmAssocRespBytes + 2] = 0x8c;
        ies[2] = 0x2c;
        memcpy(htResponse + NcmAssocRespBytes + 3, ies, sizeof(ies));
        assert(!NcmDot11ParseAssocRates(htResponse, sizeof(htResponse), &rates));
        assert(rates.htMcs == 0x80ff && rates.ht20Sgi == 1);
        assert(!rates.htLdpc);
        htResponse[NcmAssocRespBytes + 5] |= 1;
        assert(!NcmDot11ParseAssocRates(htResponse, sizeof(htResponse), &rates));
        assert(rates.htLdpc && rates.ht20Sgi);
        assert(NcmDot11ParseAssocRates(htResponse, sizeof(htResponse) - 1, &rates) ||
               rates.ht20Sgi == 0);
    }
    {
        uint8_t wide[117];
        const uint8_t ies[] = {1, 1, 0x8c, 191, 12, 0, 0, 0, 1,
                               0xfa, 0xff, 0, 0, 0xf9, 0xff, 0, 0};
        NcmDot11AssocRates rates;
        assert(NcmDot11BuildAssocRequest(wide, sizeof(wide), ap, sta, 1, 10,
                (const uint8_t *)"test", 4, 1, NcmDot11AssocVht80, 0) == sizeof(wide));
        assert(wide[34] == 1 && wide[35] == 8 && wide[36] == 0x8c && wide[43] == 0x6c);
        assert(wide[44] == 48 && wide[66] == 45 && (wide[68] & 2));
        assert(wide[94] == 191 && wide[95] == 12 && wide[100] == 0xfa &&
               wide[101] == 0xff && wide[104] == 0xfa && wide[108] == 221);
        assert(wide[98] == 0 && wide[99] == 0);
        assert(NcmDot11BuildAssocRequest(wide, sizeof(wide), ap, sta, 1, 10,
                (const uint8_t *)"test", 4, 1, NcmDot11AssocVht80,
                2u << NcmDot11VhtAmpduShift) == sizeof(wide));
        assert(wide[98] == 0 && wide[99] == 1 && wide[100] == 0xfa);
        assert(NcmDot11BuildAssocRequest(wide, sizeof(wide), ap, sta, 1, 10,
                (const uint8_t *)"test", 4, 1, NcmDot11AssocVht80,
                (3u << NcmDot11VhtAmpduShift) | NcmDot11VhtSgi80) == sizeof(wide));
        assert(wide[96] == NcmDot11VhtSgi80 && wide[98] == 0x80 &&
               wide[99] == 1 && wide[100] == 0xfa);
        assert(NcmDot11BuildAssocRequest(wide, sizeof(wide), ap, sta, 1, 10,
                (const uint8_t *)"test", 4, 1, NcmDot11AssocVht80,
                NcmDot11VhtRxLdpc | NcmDot11VhtSgi80) == sizeof(wide));
        assert(wide[96] == 0x30 && wide[97] == 0 && wide[98] == 0 && wide[99] == 0);
        assert(NcmDot11BuildAssocRequest(wide, sizeof(wide), ap, sta, 1, 10,
                (const uint8_t *)"test", 4, 1, NcmDot11AssocVht80, 0x40) < 0);
        assert(NcmDot11BuildAssocRequest(wide, sizeof(wide), ap, sta, 1, 10,
                (const uint8_t *)"test", 4, 1, NcmDot11AssocVht80,
                (4u << NcmDot11VhtAmpduShift) | NcmDot11VhtRxFeatures) == sizeof(wide));
        assert(wide[96] == 0x30 && wide[97] == 0 && wide[98] == 0 && wide[99] == 2);
        assert(NcmDot11BuildAssocRequest(wide, sizeof(wide), ap, sta, 1, 10,
                (const uint8_t *)"test", 4, 1, NcmDot11AssocVht80,
                5u << NcmDot11VhtAmpduShift) < 0);
        assert(NcmDot11BuildAssocRequest(wide, sizeof(wide) - 1, ap, sta, 1, 10,
                (const uint8_t *)"test", 4, 1, NcmDot11AssocVht80, 0) < 0);
        Put16(resp + 26, 0);
        memcpy(resp + NcmAssocRespBytes, ies, sizeof(ies));
        assert(!NcmDot11ParseAssocRates(resp, NcmAssocRespBytes + sizeof(ies), &rates));
        assert(rates.vhtPresent && rates.vhtCapabilities == 0x01000000 &&
               rates.vhtRxMcsMap == 0xfffa && rates.vhtTxMcsMap == 0xfff9);
        memcpy(resp + NcmAssocRespBytes + sizeof(ies), ies + 3, sizeof(ies) - 3);
        assert(!NcmDot11ParseAssocRates(resp, NcmAssocRespBytes + 2 * sizeof(ies) - 3, &rates));
        assert(!rates.vhtPresent && !rates.vhtCapabilities && !rates.vhtRxMcsMap);
    }
    sta[0] |= 1;
    assert(NcmDot11BuildAuthOpen(auth, sizeof(auth), ap, sta, 1) < 0);
    sta[0] = 0;
    assert(NcmDot11BuildAssocRequest(assoc, sizeof(assoc), ap, sta, 1, 10,
                                     (const uint8_t *)"test", 0, 1, NcmDot11AssocErp, 0) < 0);

    puts("802.11 authentication/association builders passed");
    return 0;
}
