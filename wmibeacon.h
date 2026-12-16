#ifndef NCM_WMI_BEACON_H
#define NCM_WMI_BEACON_H
#include <stdint.h>
#include "rsn.h"

typedef struct {
    uint8_t bssid[6];
    uint8_t ssid[32];
    uint8_t ssidBytes;
    uint8_t hasRsn;
    uint16_t beaconInterval;
    uint16_t capabilities;
    uint32_t channel;
    uint32_t frequency;
    int32_t rssi;
    uint8_t rsnValid;
    NcmRsnInfo rsn;
    uint16_t vht80CenterMhz;
    uint16_t vhtRxMcsMap;
    uint16_t vhtTxMcsMap;
} NcmBeacon;

typedef struct {
    uint32_t offset;
    uint32_t bytes;
    uint32_t channel;
    uint32_t frequency;
    int32_t rssi;
} NcmMgmtRx;

/* Read a management frame received without a firmware error. The view
 * refers to input bytes and is valid only until the CE2 buffer is reposted. */
int NcmWmiParseMgmtRx(const uint8_t *frame, uint32_t bytes, NcmMgmtRx *out);

/* Decode a complete HTC/WMI management RX event, without retaining pointers. */
int NcmWmiParseBeacon(const uint8_t *frame, uint32_t bytes, NcmBeacon *out);
/* Also returns the validated frame offset and its unpadded byte count. */
int NcmWmiParseBeaconEx(const uint8_t *frame, uint32_t bytes, NcmBeacon *out,
                        uint32_t *packetOffset, uint32_t *packetBytes);
#endif
