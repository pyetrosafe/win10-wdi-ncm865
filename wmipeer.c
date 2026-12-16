#include "wmipeer.h"

static uint32_t Le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static int ValidMac(const uint8_t *mac)
{
    uint32_t i, any = 0;
    if (!mac || (mac[0] & 1)) return 0;
    for (i = 0; i < 6; ++i) any |= mac[i];
    return any != 0;
}
static uint32_t FramePayload(const uint8_t *frame, uint32_t bytes, uint8_t endpoint)
{
    uint32_t payload, trailer;
    if (!frame || !endpoint || bytes < 8 || frame[0] != endpoint)
        return 0;
    payload = Le32(frame) >> 16;
    if (payload > bytes - 8) return 0;
    trailer = (frame[1] & 2) ? frame[4] : 0;
    return trailer <= payload ? payload - trailer : 0;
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
int NcmWmiBuildPeerCreate(uint32_t *out, uint32_t words, const uint8_t mac[6])
{
    if (!out || words < NcmPeerCreateWords || !ValidMac(mac)) return -1;
    out[0] = 0x00610010; out[1] = 0; out[2] = MacLow(mac);
    out[3] = MacHigh(mac); out[4] = 0;
    return 0;
}
int NcmWmiBuildPeerDelete(uint32_t *out, uint32_t words, const uint8_t mac[6])
{
    if (!out || words < NcmPeerDeleteWords || !ValidMac(mac)) return -1;
    out[0] = 0x0062000c; out[1] = 0; out[2] = MacLow(mac); out[3] = MacHigh(mac);
    return 0;
}
int NcmHttMatchPeerMap(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                       const uint8_t mac[6], NcmHttStationPeer *peer)
{
    uint32_t info, type, macAndIndex, payload = FramePayload(frame, bytes, endpoint);
    NcmHttStationPeer mapped = {0};
    if (!peer || !ValidMac(mac) || payload < 12)
        return -1;
    info = Le32(frame + 8); type = info & 0xff;
    macAndIndex = Le32(frame + 16);
    if ((type != 3 && type != 0x1e && type != 0x2b) ||
        ((info >> 8) & 0xff) != 0 || Le32(frame + 12) != MacLow(mac) ||
        (macAndIndex & 0xffff) != MacHigh(mac) || (type != 3 && payload < 16))
        return -1;
    mapped.id = info >> 16;
    mapped.mapped = 1;
    mapped.hasAst = type != 3;
    if (type == 0x1e) {
        mapped.astIndex = (uint16_t)(macAndIndex >> 16);
        mapped.astHash = (uint16_t)Le32(frame + 20);
    } else if (type == 0x2b) {
        uint32_t ast = Le32(frame + 20);
        mapped.astIndex = (uint16_t)ast;
        mapped.astHash = (uint16_t)(ast >> 16);
    }
    *peer = mapped;
    return 0;
}

int NcmHttMatchPeerUnmap(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                         uint32_t peerId)
{
    uint32_t info, type;
    if (peerId > 0xffff || FramePayload(frame, bytes, endpoint) < 4)
        return -1;
    info = Le32(frame + 8);
    type = info & 0xff;
    if ((type != 4 && type != 0x1f) || ((info >> 8) & 0xff) != 0 ||
        (info >> 16) != peerId)
        return -1;
    return 0;
}

int NcmHttObserveStationUnmap(NcmHttStationPeer *peer, const uint8_t *frame,
                              uint32_t bytes, uint8_t endpoint)
{
    if (!peer->mapped || peer->unmapped || NcmHttMatchPeerUnmap(frame, bytes, endpoint, peer->id))
        return 0;
    peer->unmapped = 1;
    return 1;
}
int NcmWmiMatchPeerDelete(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                          const uint8_t mac[6])
{
    uint32_t payload = FramePayload(frame, bytes, endpoint), tlv, length;
    if (!ValidMac(mac) || payload < 20 ||
        (Le32(frame + 8) & 0xffffff) != 0x6007 ||
        Le32(frame + 16) != 0 ||
        Le32(frame + 20) != MacLow(mac) ||
        (Le32(frame + 24) & 0xffff) != MacHigh(mac))
        return -1;
    tlv = Le32(frame + 12);
    length = tlv & 0xffff;
    if ((tlv >> 16) != 0x1c3 || length < 12 || length > payload - 8)
        return -1;
    return 0;
}
