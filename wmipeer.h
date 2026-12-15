#ifndef NCM_WMI_PEER_H
#define NCM_WMI_PEER_H
#include <stdint.h>
enum { NcmPeerCreateWords = 5, NcmPeerDeleteWords = 4 };
int NcmWmiBuildPeerCreate(uint32_t *out, uint32_t words, const uint8_t mac[6]);
int NcmWmiBuildPeerDelete(uint32_t *out, uint32_t words, const uint8_t mac[6]);
/* Returns zero only for a matching peer-map HTC/HTT frame. */
int NcmHttMatchPeerMap(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                       const uint8_t mac[6], uint32_t *peerId);
/* Returns zero for an unmap of the same mapped peer ID on station vdev 0. */
int NcmHttMatchPeerUnmap(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                         uint32_t peerId);
typedef struct {
    uint32_t id;
    uint8_t mapped;
    uint8_t unmapped;
} NcmHttStationPeer;
int NcmHttObserveStationUnmap(NcmHttStationPeer *peer, const uint8_t *frame,
                              uint32_t bytes, uint8_t endpoint);
int NcmWmiMatchPeerDelete(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                          const uint8_t mac[6]);
#endif
