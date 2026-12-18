#ifndef NCM_DOT11_ASSOC_H
#define NCM_DOT11_ASSOC_H
#include <stdint.h>

enum { NcmEapolStartBytes = 36 };
int NcmDot11BuildEapolStart(uint8_t *out, uint32_t bytes, const uint8_t ap[6],
                             const uint8_t station[6], uint16_t seq);
int NcmDot11IsStationEapol(const uint8_t *frame, uint32_t bytes,
                           const uint8_t ap[6], const uint8_t station[6]);
/* Call only after NcmDot11IsStationEapol has validated the peer and frame. */
int NcmDot11IsWpa2FinalEapol(const uint8_t *frame, uint32_t bytes);
enum { NcmEapolEthernetHeaderDelta = 18 };
uint32_t NcmDot11CopyFinalEapolEthernet(uint8_t *out, uint32_t capacity,
                                        const uint8_t *frame, uint32_t bytes,
                                        const uint8_t ap[6], const uint8_t station[6]);
int NcmDot11StationDataTid(const uint8_t *frame, uint32_t bytes,
                           const uint8_t ap[6], const uint8_t station[6]);

enum {
    NcmAuthOpenBytes = 30,
    NcmAssocRespBytes = 30,
    NcmRsnPskCcmpBytes = 22,
    NcmAssocFixedBytes = 28,   /* header, capability and listen interval */
    NcmSsidMaxBytes = 32,
    NcmLegacyRates = 12
};

typedef struct {
    uint16_t capabilities;
    uint8_t rates[NcmLegacyRates];
    uint8_t rateCount;
    uint16_t htMcs;
    uint8_t htAmpdu;
    uint8_t ht20Sgi;
    uint8_t htLdpc;
    uint8_t vhtPresent;
    uint16_t vhtRxMcsMap;
    uint16_t vhtTxMcsMap;
    uint32_t vhtCapabilities;
} NcmDot11AssocRates;

typedef enum {
    NcmDot11AssocErp, NcmDot11AssocHt20, NcmDot11AssocVht80, NcmDot11AssocHt20Sgi
} NcmDot11AssocPhy;

enum { NcmDot11VhtRxAmpduMaxExponent = 4, NcmDot11VhtAmpduShift = 23,
       NcmDot11VhtRxLdpc = 1u << 4, NcmDot11VhtSgi80 = 1u << 5,
       NcmDot11VhtRxFeatures = NcmDot11VhtRxLdpc | NcmDot11VhtSgi80 };

/* Reads the two HT20 stream masks when a complete WMM parameter IE is present. */
uint16_t NcmDot11Ht20Mcs(const uint8_t *ies, uint32_t bytes, uint8_t *ampdu);

/* Builds an open-system authentication request (management frame, 30 bytes).
 * The sequence control value is the caller's 12-bit sequence number. */
int NcmDot11BuildAuthOpen(uint8_t *out, uint32_t bytes, const uint8_t da[6],
                          const uint8_t sa[6], uint16_t seq);

/* Builds the RSN information element for WPA2-PSK with CCMP group and
 * pairwise ciphers. Exactly 22 bytes: element id, length and 20-byte body. */
int NcmDot11BuildRsnPskCcmp(uint8_t *out, uint32_t bytes);

/* Builds an association request with SSID, supported rates, extended
 * supported rates and, when privacy is set, the RSN element above.
 * Returns the number of bytes written or a negative value on error. */
int NcmDot11BuildAssocRequest(uint8_t *out, uint32_t bytes,
                              const uint8_t bssid[6], const uint8_t sa[6],
                              uint16_t seq, uint16_t listenInterval,
                              const uint8_t *ssid, uint32_t ssidBytes,
                              int privacy, NcmDot11AssocPhy phy, uint32_t vhtRxCapabilities);

/* Validates an open-system sequence-2 authentication response against the
 * peer and extracts the status code (0 means success). */
int NcmDot11MatchAuthResponse(const uint8_t *frame, uint32_t bytes,
                              const uint8_t bssid[6], const uint8_t sa[6],
                              uint32_t *status);

/* Validates an association response and extracts status and AID. A successful
 * response must have an AID in the 1..2007 range. */
int NcmDot11MatchAssocResponse(const uint8_t *frame, uint32_t bytes,
                               const uint8_t bssid[6], const uint8_t sa[6],
                               uint32_t *status, uint32_t *aid);

/* Called on a matched, successful association response. Rates are in 500 kbps. */
int NcmDot11ParseAssocRates(const uint8_t *frame, uint32_t bytes,
                            NcmDot11AssocRates *rates);
#endif
