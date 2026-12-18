#ifndef NCM_WMI_VDEV_H
#define NCM_WMI_VDEV_H
#include <stdint.h>
enum { NcmWmiVdevCreateWords = 21, NcmWmiVdevStartWords = 37 };
int NcmWmiBuildStation(uint32_t *out, uint32_t words, const uint8_t mac[6],
                       uint32_t pdevId, uint32_t chains);
int NcmWmiFindSinglePdev(const uint8_t *frame, uint32_t bytes, uint32_t *pdevId,
                        uint32_t *ht20Sgi);
int NcmWmiFindBandPdev(const uint8_t *frame, uint32_t bytes, uint32_t *pdevId,
                      uint32_t *ht20Sgi, int fiveGhz);
/* Serialize a passive 20 MHz station vdev start; regulatory eligibility and
 * power in half-dBm units must be validated by the caller. Does not send. */
int NcmWmiBuildPassiveVdevStart(uint32_t *out, uint32_t words,
                                uint32_t frequency, uint32_t powerHalfDbm,
                                uint32_t beaconInterval, uint32_t dtim,
                                uint32_t chains);
/* Serialize a station channel using firmware rules. A zero center selects
 * the legacy 2.4 GHz path; VHT80 requires a permitted 5 GHz block. */
int NcmWmiBuildStaVdevStart(uint32_t *out, uint32_t words,
                             const uint8_t *rules, uint32_t rulesBytes,
                             uint32_t frequency, uint32_t center,
                             uint32_t beaconInterval, uint32_t dtim,
                             uint32_t chains);
int NcmWmiParseVdevStartResponse(const uint8_t *frame, uint32_t bytes,
                                  uint8_t endpoint, uint32_t vdev,
                                  uint32_t *request, uint32_t *status);
#endif
