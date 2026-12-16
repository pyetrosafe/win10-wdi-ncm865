#ifndef NCM_PEER_ASSOC_H
#define NCM_PEER_ASSOC_H
#include <stdint.h>

enum { NcmPeerAssocFixedWords = 62, NcmPeerAssocMaxRates = 12, NcmPeerAssocMaxWords = 81 };
typedef struct {
    uint8_t mac[6];
    uint32_t vdevId;
    uint32_t associationId;
    uint32_t peerFlags;
    uint32_t capabilities;
    uint32_t listenInterval;
    uint32_t maxMpdu;
    uint8_t rates[NcmPeerAssocMaxRates];
    uint32_t rateCount;
    uint16_t htMcs;
    uint8_t htAmpdu;
} NcmPeerAssocLegacy;

/* Serializes the WMI peer association layout for legacy and HT20.
 * Capabilities and rates must be negotiated by the caller.
 * Does not transmit or authorize a peer. */
int NcmWmiBuildPeerAssocLegacy(uint32_t *out, uint32_t capacityWords,
                               uint32_t *writtenWords,
                               const NcmPeerAssocLegacy *arg);
#endif
