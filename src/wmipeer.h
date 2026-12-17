#ifndef NCM_WMI_PEER_H
#define NCM_WMI_PEER_H
#include <stdint.h>
enum { NcmPeerCreateWords = 5, NcmPeerDeleteWords = 4 };
int NcmWmiBuildPeerCreate(uint32_t *out, uint32_t words, const uint8_t mac[6]);
int NcmWmiBuildPeerDelete(uint32_t *out, uint32_t words, const uint8_t mac[6]);
/* Returns zero for an unmap of the same mapped peer ID on station vdev 0. */
int NcmHttMatchPeerUnmap(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                         uint32_t peerId);
typedef struct {
    uint32_t id;
    uint16_t astIndex;
    uint16_t astHash;
    uint8_t hasAst;
    uint8_t mapped;
    uint8_t unmapped;
} NcmHttStationPeer;
/* Updates the peer only for a matching complete map. */
int NcmHttMatchPeerMap(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                       const uint8_t mac[6], NcmHttStationPeer *peer);
int NcmHttObserveStationUnmap(NcmHttStationPeer *peer, const uint8_t *frame,
                              uint32_t bytes, uint8_t endpoint);
int NcmWmiMatchPeerDelete(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                          const uint8_t mac[6]);
#endif
