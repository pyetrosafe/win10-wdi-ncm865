#include "dot11assoc.h"

static const uint8_t LegacyRates[NcmLegacyRates] = {
    0x82, 0x84, 0x8b, 0x96, 0x0c, 0x12, 0x18, 0x24, 0x30, 0x48, 0x60, 0x6c
};

enum { Dot11RetryFlag = 0x08 };
static const uint8_t EapolSnap[] = {0xaa, 0xaa, 3, 0, 0, 0, 0x88, 0x8e};

static void Put16(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static uint32_t Get16(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
}

static int ValidUnicast(const uint8_t *mac)
{
    uint32_t i, any = 0;
    if (!mac || (mac[0] & 1)) return 0;
    for (i = 0; i < 6; ++i) any |= mac[i];
    return any != 0;
}

static int SameMac(const uint8_t *a, const uint8_t *b)
{
    uint32_t i;
    for (i = 0; i < 6; ++i)
        if (a[i] != b[i]) return 0;
    return 1;
}

static void Header(uint8_t *out, uint8_t fc0, const uint8_t da[6],
                   const uint8_t sa[6], const uint8_t bssid[6], uint16_t seq)
{
    out[0] = fc0;
    out[1] = 0;
    out[2] = out[3] = 0; /* duration */
    {
        uint32_t i;
        for (i = 0; i < 6; ++i) out[4 + i] = da[i];
        for (i = 0; i < 6; ++i) out[10 + i] = sa[i];
        for (i = 0; i < 6; ++i) out[16 + i] = bssid[i];
    }
    Put16(out + 22, ((uint32_t)seq & 0xfff) << 4);
}

int NcmDot11BuildEapolStart(uint8_t *out, uint32_t bytes, const uint8_t ap[6],
                             const uint8_t station[6], uint16_t seq)
{
    uint32_t i;
    if (!out || bytes < NcmEapolStartBytes || !ValidUnicast(ap) || !ValidUnicast(station))
        return -1;
    Header(out, 0x08, ap, station, ap, seq);
    out[1] = 1; /* To DS */
    for (i = 0; i < sizeof(EapolSnap); ++i)
        out[24 + i] = EapolSnap[i];
    out[32] = 2;
    out[33] = 1;
    out[34] = out[35] = 0;
    return NcmEapolStartBytes;
}

int NcmDot11IsStationEapol(const uint8_t *frame, uint32_t bytes,
                           const uint8_t ap[6], const uint8_t station[6])
{
    uint32_t i, payload;
    if (!frame || bytes < NcmEapolStartBytes || !ap || !station ||
        frame[0] != 0x08 || (frame[1] & 0xc7) != 1 || (frame[22] & 0xf) ||
        !SameMac(frame + 4, ap) || !SameMac(frame + 10, station) || !SameMac(frame + 16, ap))
        return 0;
    for (i = 0; i < sizeof(EapolSnap); ++i)
        if (frame[24 + i] != EapolSnap[i])
            return 0;
    payload = ((uint32_t)frame[34] << 8) | frame[35];
    return payload == bytes - NcmEapolStartBytes;
}

int NcmDot11IsWpa2FinalEapol(const uint8_t *frame, uint32_t bytes)
{
    enum { KeyBody = NcmEapolStartBytes, KeyBytes = 95, KeyDataLength = KeyBody + 93 };
    const uint32_t finalFlags = 0x030a; /* v2 descriptor, pairwise, MIC, secure */
    uint32_t flags;
    if (!frame || bytes != KeyBody + KeyBytes || frame[33] != 3 || frame[KeyBody] != 2 ||
        Get16(frame + KeyDataLength))
        return 0;
    flags = ((uint32_t)frame[KeyBody + 1] << 8) | frame[KeyBody + 2];
    return flags == finalFlags;
}

uint32_t NcmDot11CopyFinalEapolEthernet(uint8_t *out, uint32_t capacity,
                                        const uint8_t *frame, uint32_t bytes,
                                        const uint8_t ap[6], const uint8_t station[6])
{
    uint32_t i;
    if (!out || !NcmDot11IsStationEapol(frame, bytes, ap, station) ||
        !NcmDot11IsWpa2FinalEapol(frame, bytes) || capacity < bytes - NcmEapolEthernetHeaderDelta)
        return 0;
    for (i = 0; i < 6; ++i) {
        out[i] = ap[i];
        out[6 + i] = station[i];
    }
    for (i = 30; i < bytes; ++i)
        out[i - NcmEapolEthernetHeaderDelta] = frame[i];
    return bytes - NcmEapolEthernetHeaderDelta;
}

int NcmDot11StationDataTid(const uint8_t *frame, uint32_t bytes,
                           const uint8_t ap[6], const uint8_t station[6])
{
    uint32_t header, i;
    if (!frame || !ap || !station || bytes < 32 ||
        (frame[0] != 0x08 && frame[0] != 0x88) || (frame[1] & 0x87) != 1 ||
        (frame[22] & 0xf) || !SameMac(frame + 4, ap) || !SameMac(frame + 10, station))
        return -1;
    header = frame[0] == 0x88 ? 26 : 24;
    if (bytes < header + 8 || (header == 26 && (frame[24] & 0x80)))
        return -1;
    for (i = 0; i < 6; ++i)
        if (frame[header + i] != EapolSnap[i])
            return -1;
    return header == 26 ? frame[24] & 0x0f : 0;
}

int NcmDot11BuildAuthOpen(uint8_t *out, uint32_t bytes, const uint8_t da[6],
                          const uint8_t sa[6], uint16_t seq)
{
    if (!out || bytes < NcmAuthOpenBytes || !ValidUnicast(da) ||
        !ValidUnicast(sa))
        return -1;
    Header(out, 0xb0, da, sa, da, seq);
    Put16(out + 24, 0); /* open system */
    Put16(out + 26, 1); /* authentication sequence 1 */
    Put16(out + 28, 0); /* status */
    return NcmAuthOpenBytes;
}

int NcmDot11BuildRsnPskCcmp(uint8_t *out, uint32_t bytes)
{
    static const uint8_t rsn[20] = {
        0x01, 0x00,             /* version 1 */
        0x00, 0x0f, 0xac, 0x04, /* group cipher: CCMP */
        0x01, 0x00,             /* one pairwise suite */
        0x00, 0x0f, 0xac, 0x04, /* pairwise cipher: CCMP */
        0x01, 0x00,             /* one AKM suite */
        0x00, 0x0f, 0xac, 0x02, /* AKM: PSK */
        0x00, 0x00              /* capabilities */
    };
    if (!out || bytes < NcmRsnPskCcmpBytes)
        return -1;
    out[0] = 48; /* RSN element id */
    out[1] = 20;
    {
        uint32_t i;
        for (i = 0; i < 20; ++i) out[2 + i] = rsn[i];
    }
    return NcmRsnPskCcmpBytes;
}

static uint16_t ParseHt20Mcs(const uint8_t *ies, uint32_t bytes, uint8_t *ampdu,
                            uint8_t *sgi, uint8_t *ldpc)
{
    static const uint8_t wmm[] = {0, 0x50, 0xf2, 2, 1, 1};
    uint32_t pos = 0;
    uint16_t mcs = 0;
    uint8_t aggregation = 0, shortGi = 0, rxLdpc = 0;
    int ht = 0, qos = 0;
    if (!ies || !ampdu)
        return 0;
    *ampdu = 0;
    *sgi = 0;
    *ldpc = 0;
    while (pos < bytes) {
        uint32_t id, len;
        if (bytes - pos < 2)
            return 0;
        id = ies[pos++];
        len = ies[pos++];
        if (len > bytes - pos)
            return 0;
        if (id == 45) {
            if (ht || len != 26)
                return 0;
            ht = 1;
            aggregation = ies[pos + 2] & 0x1f;
            shortGi = (Get16(ies + pos) & 0x20) != 0;
            rxLdpc = ies[pos] & 1u;
            mcs = (uint16_t)Get16(ies + pos + 3);
            if ((Get16(ies + pos) & 0x0c) != 0x0c)
                mcs &= 0xff; /* More than one stream needs unrestricted SM power save. */
        } else if (id == 221 && len == 24) {
            uint32_t i;
            for (i = 0; i < sizeof(wmm) && ies[pos + i] == wmm[i]; ++i) {}
            qos |= i == sizeof(wmm);
        }
        pos += len;
    }
    if (!qos || !(mcs & 0xff))
        return 0;
    *ampdu = aggregation;
    *sgi = shortGi;
    *ldpc = rxLdpc;
    return mcs;
}

uint16_t NcmDot11Ht20Mcs(const uint8_t *ies, uint32_t bytes, uint8_t *ampdu)
{
    uint8_t sgi, ldpc;
    return ParseHt20Mcs(ies, bytes, ampdu, &sgi, &ldpc);
}

int NcmDot11BuildAssocRequest(uint8_t *out, uint32_t bytes,
                              const uint8_t bssid[6], const uint8_t sa[6],
                              uint16_t seq, uint16_t listenInterval,
                              const uint8_t *ssid, uint32_t ssidBytes,
                              int privacy, NcmDot11AssocPhy phy, uint32_t vhtRxCapabilities)
{
    static const uint8_t htCaps[28] = {45, 26, 0x0c, 0, 0, 0xff, 0xff};
    static const uint8_t wmmInfo[] = {221, 7, 0, 0x50, 0xf2, 2, 0, 1, 0};
    static const uint8_t ofdm[] = {0x8c, 0x12, 0x98, 0x24, 0xb0, 0x48, 0x60, 0x6c};
    /* VHT80, two streams: MCS 0-9 in both directions. */
    static const uint8_t vhtCaps[] = {191, 12, 0, 0, 0, 0, 0xfa, 0xff, 0, 0, 0xfa, 0xff, 0, 0};
    uint32_t need, pos = NcmAssocFixedBytes, i;

    if (!out || !ValidUnicast(bssid) || !ValidUnicast(sa) || !ssid ||
        !ssidBytes || ssidBytes > NcmSsidMaxBytes ||
        (vhtRxCapabilities & ~(NcmDot11VhtRxFeatures | (7u << NcmDot11VhtAmpduShift))) ||
        (vhtRxCapabilities >> NcmDot11VhtAmpduShift) > NcmDot11VhtRxAmpduMaxExponent ||
        (phy != NcmDot11AssocErp && phy != NcmDot11AssocHt20 &&
         phy != NcmDot11AssocHt20Sgi && phy != NcmDot11AssocVht80))
        return -1;
    need = NcmAssocFixedBytes + 2 + ssidBytes + 10 +
           (phy == NcmDot11AssocVht80 ? sizeof(vhtCaps) : 6) +
           (privacy ? NcmRsnPskCcmpBytes : 0);
    if (phy != NcmDot11AssocErp)
        need += sizeof(htCaps) + sizeof(wmmInfo);
    if (bytes < need)
        return -1;

    Header(out, 0x00, bssid, sa, bssid, seq);
    Put16(out + 24, (uint32_t)(privacy ? 0x0011 : 0x0001)); /* ESS, privacy */
    Put16(out + 26, listenInterval);

    out[pos++] = 0; /* SSID */
    out[pos++] = (uint8_t)ssidBytes;
    for (i = 0; i < ssidBytes; ++i) out[pos++] = ssid[i];

    out[pos++] = 1; /* supported rates */
    out[pos++] = 8;
    if (phy == NcmDot11AssocVht80) {
        for (i = 0; i < sizeof(ofdm); ++i) out[pos++] = ofdm[i];
    } else {
        for (i = 0; i < 8; ++i) out[pos++] = LegacyRates[i];
        out[pos++] = 50; /* extended supported rates */
        out[pos++] = 4;
        for (i = 8; i < NcmLegacyRates; ++i) out[pos++] = LegacyRates[i];
    }

    if (privacy) {
        if (NcmDot11BuildRsnPskCcmp(out + pos, bytes - pos) < 0)
            return -1;
        pos += NcmRsnPskCcmpBytes;
    }
    if (phy != NcmDot11AssocErp) {
        uint32_t htStart = pos;
        for (i = 0; i < sizeof(htCaps); ++i) out[pos++] = htCaps[i];
        if (phy == NcmDot11AssocHt20Sgi)
            out[htStart + 2] |= 0x20; /* IEEE HT Capabilities: short GI on 20 MHz. */
        if (phy == NcmDot11AssocVht80) {
            uint32_t vhtStart = pos;
            out[htStart + 2] |= 2; /* allow 20/40 MHz HT within the VHT channel */
            for (i = 0; i < sizeof(vhtCaps); ++i) out[pos++] = vhtCaps[i];
            out[vhtStart + 2] = (uint8_t)vhtRxCapabilities;
            out[vhtStart + 4] = (uint8_t)(vhtRxCapabilities >> 16);
            out[vhtStart + 5] = (uint8_t)(vhtRxCapabilities >> 24);
        }
        for (i = 0; i < sizeof(wmmInfo); ++i) out[pos++] = wmmInfo[i];
    }
    return (int)pos;
}

int NcmDot11MatchAuthResponse(const uint8_t *frame, uint32_t bytes,
                              const uint8_t bssid[6], const uint8_t sa[6],
                              uint32_t *status)
{
    if (!frame || !status || !ValidUnicast(bssid) || !ValidUnicast(sa) ||
        bytes < NcmAuthOpenBytes || frame[0] != 0xb0 || (frame[1] & ~Dot11RetryFlag) ||
        !SameMac(frame + 4, sa) || !SameMac(frame + 10, bssid) ||
        !SameMac(frame + 16, bssid) || Get16(frame + 24) != 0 ||
        Get16(frame + 26) != 2)
        return -1;
    *status = Get16(frame + 28);
    return 0;
}

int NcmDot11MatchAssocResponse(const uint8_t *frame, uint32_t bytes,
                               const uint8_t bssid[6], const uint8_t sa[6],
                               uint32_t *status, uint32_t *aid)
{
    uint32_t responseStatus, responseAid;
    if (!frame || !status || !aid || !ValidUnicast(bssid) || !ValidUnicast(sa) ||
        bytes < NcmAssocRespBytes || frame[0] != 0x10 || (frame[1] & ~Dot11RetryFlag) ||
        !SameMac(frame + 4, sa) || !SameMac(frame + 10, bssid) ||
        !SameMac(frame + 16, bssid))
        return -1;
    responseStatus = Get16(frame + 26);
    responseAid = Get16(frame + 28) & 0x3fff;
    if (!responseStatus && (!responseAid || responseAid > 2007))
        return -1;
    *status = responseStatus;
    *aid = responseAid;
    return 0;
}

int NcmDot11ParseAssocRates(const uint8_t *frame, uint32_t bytes,
                            NcmDot11AssocRates *rates)
{
    NcmDot11AssocRates result = {0};
    uint32_t pos = NcmAssocRespBytes, seen = 0, supported = 0, vhtCount = 0, i;
    if (!frame || !rates || bytes < pos || Get16(frame + 26))
        return -1;
    while (pos < bytes) {
        uint32_t id, len, rateElement;
        if (bytes - pos < 2)
            return -1;
        id = frame[pos++];
        len = frame[pos++];
        if (len > bytes - pos)
            return -1;
        rateElement = id == 1 ? 1u : (id == 50 ? 2u : 0u);
        if (rateElement) {
            uint32_t j;
            if ((seen & rateElement) || !len || (id == 1 && len > 8))
                return -1;
            seen |= rateElement;
            for (j = 0; j < len; ++j) {
                uint8_t rate = frame[pos + j] & 0x7f;
                for (i = 0; i < NcmLegacyRates; ++i)
                    if ((LegacyRates[i] & 0x7f) == rate)
                        break;
                if (i < NcmLegacyRates)
                    supported |= 1u << i;
                else if (frame[pos + j] & 0x80)
                    return -1;
            }
        } else if (id == 191) {
            ++vhtCount;
            if (len == 12) {
                result.vhtCapabilities = Get16(frame + pos) | (Get16(frame + pos + 2) << 16);
                result.vhtRxMcsMap = (uint16_t)Get16(frame + pos + 4);
                result.vhtTxMcsMap = (uint16_t)Get16(frame + pos + 8);
                result.vhtPresent = (result.vhtRxMcsMap & 3) != 3 &&
                                    (result.vhtTxMcsMap & 3) != 3;
            }
        }
        pos += len;
    }
    if (!(seen & 1) || !supported)
        return -1;
    if (vhtCount != 1 || !result.vhtPresent) {
        result.vhtPresent = 0;
        result.vhtCapabilities = 0;
        result.vhtRxMcsMap = result.vhtTxMcsMap = 0;
    }
    result.capabilities = (uint16_t)Get16(frame + 24);
    result.htMcs = ParseHt20Mcs(frame + NcmAssocRespBytes, bytes - NcmAssocRespBytes,
                                &result.htAmpdu, &result.ht20Sgi, &result.htLdpc);
    for (i = 0; i < NcmLegacyRates; ++i)
        if (supported & (1u << i))
            result.rates[result.rateCount++] = LegacyRates[i] & 0x7f;
    *rates = result;
    return 0;
}
