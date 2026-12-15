#ifndef NCM_WMI_VDEV_H
#define NCM_WMI_VDEV_H
#include <stdint.h>
enum { NcmWmiVdevCreateWords = 21, NcmWmiVdevStartWords = 37 };
int NcmWmiBuildStation(uint32_t *out, uint32_t words, const uint8_t mac[6],
                       uint32_t pdevId, uint32_t chains);
int NcmWmiFindSinglePdev(const uint8_t *frame, uint32_t bytes, uint32_t *pdevId);
/* Serialize a passive 20 MHz station vdev start; regulatory eligibility and
 * power in half-dBm units must be validated by the caller. Does not send. */
int NcmWmiBuildPassiveVdevStart(uint32_t *out, uint32_t words,
                                uint32_t frequency, uint32_t powerHalfDbm,
                                uint32_t beaconInterval, uint32_t dtim,
                                uint32_t chains);
/* Caller must first validate a TX-permitted channel with the firmware rules. */
int NcmWmiBuildStaVdevStart(uint32_t *out, uint32_t words,
                             uint32_t frequency, uint32_t powerHalfDbm,
                             uint32_t beaconInterval, uint32_t dtim,
                             uint32_t chains);
int NcmWmiParseVdevStartResponse(const uint8_t *frame, uint32_t bytes,
                                  uint8_t endpoint, uint32_t vdev,
                                  uint32_t *request, uint32_t *status);
#endif
