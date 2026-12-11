#ifndef NCM_WDI_BSS_H
#define NCM_WDI_BSS_H
#include <stdint.h>
#include "wmibeacon.h"

/* Serialize one WDI_TLV_BSS_ENTRY, without a WDI_MESSAGE_HEADER.
 * Link quality must be measured or supplied by the caller (0-100).
 * Only 2.4 GHz channel numbers validated against frequency are supported.
 */
int NcmWdiBuildBss(uint8_t *out, uint32_t capacity, uint32_t *written,
                   const NcmBeacon *beacon, const uint8_t *packet,
                   uint32_t packetBytes, uint32_t linkQuality);
int NcmWdiBuildBssFromWmi(uint8_t *out, uint32_t capacity, uint32_t *written,
                          const uint8_t *frame, uint32_t frameBytes,
                          uint32_t linkQuality);
/* Unsolicited BSS_ENTRY_LIST payload: WDI_MESSAGE_HEADER followed by TLV.
 * This does not issue an NDIS indication or establish a WDI port.
 */
int NcmWdiBuildBssIndication(uint8_t *out, uint32_t capacity, uint32_t *written,
                             uint16_t port, const uint8_t *frame,
                             uint32_t frameBytes, uint32_t linkQuality);
#endif
