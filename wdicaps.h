#ifndef NCM_WDI_CAPS_H
#define NCM_WDI_CAPS_H
#include <stdint.h>

/* OID_WDI_GET_ADAPTER_CAPABILITIES response payload for WDI 1.0.21.
 * Pure C, no NDIS dependency, so the serializer is unit-testable offline.
 * The response never contains SSIDs, keys or the user's real addresses; the
 * MAC supplied by the caller is a per-boot locally administered address.
 */
enum {
    NcmWdiCapsBytes = 796,
    NcmWdiMaxCommandBytes = 8192
};

/* Builds the TLV payload (no WDI_MESSAGE_HEADER). mac is 6 bytes.
 * Returns 0 on success; nonzero when capacity is insufficient.
 */
int NcmWdiBuildAdapterCapabilities(uint8_t *out, uint32_t capacity,
                                   uint32_t *written, const uint8_t mac[6]);
#endif
