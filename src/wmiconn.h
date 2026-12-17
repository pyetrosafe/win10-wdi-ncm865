#ifndef NCM_WMI_CONN_H
#define NCM_WMI_CONN_H
#include <stdint.h>

/* Word counts include the four-byte WMI TLV header. */
enum {
    NcmPeerCreateVdevWords = 5,  /* tag 0x61, body 16: vdev, mac+pad, type */
    NcmVdevUpWords = 9,          /* tag 0x5c, body 32 */
    NcmPeerAuthorizeWords = 6,   /* tag 0x64, body 20 */
    NcmWmiEchoWords = 2,
    NcmClearCcmpWords = 27,      /* tag 0x60, body 100, empty bytes TLV */
    NcmInstallCcmpWords = 31     /* key command with 16 bytes of material */
};

/* WMI_PEER_CREATE with an explicit vdev id and peer type, following the
 * Linux v6.12 struct wmi_peer_create_cmd layout. Peer type 0 is the
 * default station/AP peer; the diagnostic probe used it implicitly. */
int NcmWmiBuildPeerCreateVdev(uint32_t *out, uint32_t words, uint32_t vdevId,
                              const uint8_t mac[6], uint32_t peerType);

/* WMI_VDEV_UP (0x5c). The transmit BSSID mirrors the BSSID for a
 * single-link station, as ath12k_wmi_vdev_up does when tx_bssid is NULL. */
int NcmWmiBuildVdevUp(uint32_t *out, uint32_t words, uint32_t vdevId,
                      uint32_t aid, const uint8_t bssid[6]);

/* WMI_PEER_SET_PARAM with WMI_PEER_AUTHORIZE=3 and value 1. Sent after the
 * four-way handshake so the firmware accepts protected traffic. */
int NcmWmiBuildPeerAuthorize(uint32_t *out, uint32_t words, uint32_t vdevId,
                             const uint8_t mac[6]);
void NcmWmiBuildEcho(uint32_t out[NcmWmiEchoWords], uint32_t token);
int NcmWmiMatchEcho(const uint8_t *frame, uint32_t bytes, uint8_t endpoint, uint32_t token);

/* Matches WMI_PEER_ASSOC_CONF_EVENT (0x6006, tag 0x1b2) for one vdev/peer.
 * Returns zero only when the event names the expected vdev and MAC. */
int NcmWmiMatchPeerAssocConf(const uint8_t *frame, uint32_t bytes,
                             uint8_t endpoint, uint32_t vdevId,
                             const uint8_t mac[6]);
int NcmWmiBuildCcmpKey(uint32_t *out, uint32_t words, const uint8_t mac[6], uint32_t index,
                      uint32_t flags, uint64_t receiveSequence, const uint8_t key[16]);
int NcmWmiClearCcmpKey(uint32_t *out, uint32_t words, const uint8_t mac[6], uint32_t index,
                      uint32_t flags);
int NcmWmiMatchCcmpKey(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                      const uint8_t mac[6], uint32_t index, uint32_t flags, uint32_t *status);
#endif
