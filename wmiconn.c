#include "wmiconn.h"

static uint32_t Le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t MacLow(const uint8_t *m)
{
    return (uint32_t)m[0] | ((uint32_t)m[1] << 8) |
           ((uint32_t)m[2] << 16) | ((uint32_t)m[3] << 24);
}

static uint32_t MacHigh(const uint8_t *m)
{
    return (uint32_t)m[4] | ((uint32_t)m[5] << 8);
}

static int ValidMac(const uint8_t *mac)
{
    uint32_t i, any = 0;
    if (!mac || (mac[0] & 1)) return 0;
    for (i = 0; i < 6; ++i) any |= mac[i];
    return any != 0;
}

int NcmWmiBuildPeerCreateVdev(uint32_t *out, uint32_t words, uint32_t vdevId,
                              const uint8_t mac[6], uint32_t peerType)
{
    if (!out || words < NcmPeerCreateVdevWords || !ValidMac(mac) ||
        vdevId > 0xffff || peerType > 0xffff)
        return -1;
    out[0] = 0x00610010; /* WMI_TAG_PEER_CREATE_CMD, 16-byte body */
    out[1] = vdevId;
    out[2] = MacLow(mac);
    out[3] = MacHigh(mac);
    out[4] = peerType;
    return 0;
}

int NcmWmiBuildVdevUp(uint32_t *out, uint32_t words, uint32_t vdevId,
                      uint32_t aid, const uint8_t bssid[6])
{
    if (!out || words < NcmVdevUpWords || !ValidMac(bssid) ||
        vdevId > 0xffff || aid > 0x3fff)
        return -1;
    out[0] = 0x005c0020; /* WMI_TAG_VDEV_UP_CMD, 32-byte body */
    out[1] = vdevId;
    out[2] = aid;
    out[3] = MacLow(bssid);
    out[4] = MacHigh(bssid);
    out[5] = MacLow(bssid); /* tx_vdev_bssid, same BSSID on one link */
    out[6] = MacHigh(bssid);
    out[7] = 0;             /* nontx_profile_idx */
    out[8] = 0;             /* nontx_profile_cnt */
    return 0;
}

int NcmWmiBuildPeerAuthorize(uint32_t *out, uint32_t words, uint32_t vdevId,
                             const uint8_t mac[6])
{
    if (!out || words < NcmPeerAuthorizeWords || !ValidMac(mac) ||
        vdevId > 0xffff)
        return -1;
    out[0] = 0x00640014; /* WMI_TAG_PEER_SET_PARAM_CMD, 20-byte body */
    out[1] = vdevId;
    out[2] = MacLow(mac);
    out[3] = MacHigh(mac);
    out[4] = 3;          /* WMI_PEER_AUTHORIZE */
    out[5] = 1;
    return 0;
}

int NcmWmiMatchPeerAssocConf(const uint8_t *frame, uint32_t bytes,
                             uint8_t endpoint, uint32_t vdevId,
                             const uint8_t mac[6])
{
    uint32_t header, payload, trailer;
    if (!frame || !endpoint || !ValidMac(mac) || bytes < 28 ||
        frame[0] != endpoint ||
        (Le32(frame + 8) & 0xffffff) != 0x6006)
        return -1;
    payload = Le32(frame) >> 16;
    if (payload < 20 || payload > bytes - 8)
        return -1;
    trailer = (frame[1] & 2) ? frame[4] : 0;
    if (trailer > payload - 20)
        return -1;
    header = Le32(frame + 12);
    if ((header >> 16) != 0x1b2 || (header & 0xffff) < 12 ||
        (header & 0xffff) > payload - trailer - 8)
        return -1;
    if (Le32(frame + 16) != vdevId ||
        Le32(frame + 20) != MacLow(mac) ||
        (Le32(frame + 24) & 0xffff) != MacHigh(mac))
        return -1;
    return 0;
}
