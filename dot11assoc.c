#include "dot11assoc.h"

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

int NcmDot11BuildAssocRequest(uint8_t *out, uint32_t bytes,
                              const uint8_t bssid[6], const uint8_t sa[6],
                              uint16_t seq, uint16_t listenInterval,
                              const uint8_t *ssid, uint32_t ssidBytes,
                              int privacy)
{
    static const uint8_t rates[8] = {
        0x82, 0x84, 0x8b, 0x96, 0x0c, 0x12, 0x18, 0x24
    };
    static const uint8_t extRates[4] = {0x30, 0x48, 0x60, 0x6c};
    uint32_t need, pos = NcmAssocFixedBytes, i;

    if (!out || !ValidUnicast(bssid) || !ValidUnicast(sa) || !ssid ||
        !ssidBytes || ssidBytes > NcmSsidMaxBytes)
        return -1;
    need = NcmAssocFixedBytes + 2 + ssidBytes + 10 + 6 +
           (privacy ? NcmRsnPskCcmpBytes : 0);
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
    for (i = 0; i < 8; ++i) out[pos++] = rates[i];

    out[pos++] = 50; /* extended supported rates */
    out[pos++] = 4;
    for (i = 0; i < 4; ++i) out[pos++] = extRates[i];

    if (privacy) {
        if (NcmDot11BuildRsnPskCcmp(out + pos, bytes - pos) < 0)
            return -1;
        pos += NcmRsnPskCcmpBytes;
    }
    return (int)pos;
}

int NcmDot11MatchAuthResponse(const uint8_t *frame, uint32_t bytes,
                              const uint8_t bssid[6], const uint8_t sa[6],
                              uint32_t *status)
{
    if (!frame || !status || !ValidUnicast(bssid) || !ValidUnicast(sa) ||
        bytes < NcmAuthOpenBytes || frame[0] != 0xb0 || frame[1] != 0 ||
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
        bytes < NcmAssocRespBytes || frame[0] != 0x10 || frame[1] != 0 ||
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
