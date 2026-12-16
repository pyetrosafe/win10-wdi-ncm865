#ifndef NCM_WDI_CONNECT_H
#define NCM_WDI_CONNECT_H
#include <stdint.h>
#include "wmibeacon.h"

/* View into the caller-owned WDI task buffer; do not retain after its lifetime.
 * Identifying data stays in memory and must not be logged. */
typedef struct {
    uint8_t bssid[6];
    uint32_t channel;
    uint32_t band;
    int32_t rssi;
    uint32_t linkQuality;
    const uint8_t *beacon; /* Body without the 802.11 MAC header. */
    uint32_t beaconBytes;
    const uint8_t *probeResponse;
    uint32_t probeResponseBytes;
    uint32_t unsupported;
} NcmWdiConnectBss;

enum { NcmWdiAssocBodyMax = 2304 };
enum { NcmWdiAllowErp = 1, NcmWdiAllowHt = 2, NcmWdiAllowVht = 4 };

typedef struct {
    uint8_t bssid[6];
    uint8_t ssid[32];
    uint32_t ssidBytes;
    uint32_t frequency;
    NcmVht80Info vht80;
    uint16_t beaconInterval;
    uint8_t allowedPhy;
    uint32_t beaconBytes;
    uint8_t beacon[NcmWdiAssocBodyMax];
} NcmWdiStationTarget;

typedef struct {
    const uint8_t *request;
    uint32_t requestBytes;
    const uint8_t *response;
    uint32_t responseBytes;
    const uint8_t *beacon;
    uint32_t beaconBytes;
    uint32_t phyType;
} NcmWdiAssocFrames;

/* Parse one WDI_TLV_CONNECT_BSS_ENTRY including its four-byte TLV header.
 * Parsing a candidate does not authorize a connection: caller must also
 * enforce the host's SSID, algorithm, BSSID and regulatory restrictions. */
int NcmWdiParseConnectBss(const uint8_t *tlv, uint32_t bytes,
                          NcmWdiConnectBss *out);

/* Conservative core check for an initial non-hidden WPA2-PSK/CCMP request.
 * Unknown/unsupported optional restrictions are rejected, not ignored.
 * Regulatory validation and the enclosing task's candidate ownership remain
 * the caller's responsibility. Never persist or log these input buffers. */
int NcmWdiCheckPskCcmpCore(const uint8_t *parameters, uint32_t bytes,
                           const NcmWdiConnectBss *candidate);
/* Selects the first supported candidate from a complete task TLV payload.
 * The output owns its bytes and may be copied into an in-memory worker. */
int NcmWdiSelectPskCcmp(const uint8_t *tlvs, uint32_t bytes,
                         const uint8_t *vhtRules, uint32_t vhtRulesBytes,
                         NcmWdiStationTarget *out);

enum { NcmWdiAssocResultBytes = 70 };

/* Report an established 802.11 association with the controlled port closed,
 * or a peer rejection carrying the received 802.11 status. */
int NcmWdiBuildAssocResult(uint8_t *out, uint32_t bytes, const uint8_t bssid[6],
                            uint32_t dot11Status, int duringAuthentication);
int NcmWdiBuildAssocSuccess(uint8_t *out, uint32_t bytes, const uint8_t bssid[6],
                             const NcmWdiAssocFrames *frames, uint32_t *written);

enum { NcmWdiDisassociationBytes = 14 };
int NcmWdiParseDisconnect(const uint8_t *tlv, uint32_t bytes, uint8_t bssid[6]);
int NcmWdiBuildDisassociation(uint8_t *out, uint32_t bytes, const uint8_t bssid[6], uint32_t reason);

enum { NcmWdiRxDirected = 1, NcmWdiRxMulticast = 2, NcmWdiRxAllMulticast = 4,
       NcmWdiRxBroadcast = 8, NcmWdiRxNativeData = 0x00010000,
       NcmWdiRxBroadcastManagement = 0x00040000 };
int NcmWdiParseStationPrivacy(const uint8_t *tlv, uint32_t bytes, uint32_t *eapolExempt);
int NcmWdiParseStationFilter(const uint8_t *tlv, uint32_t bytes, uint32_t *mask);

enum { NcmWdiMulticastLimit = 32 };
typedef struct {
    uint32_t count;
    uint8_t addresses[NcmWdiMulticastLimit][6];
} NcmWdiMulticastList;

int NcmWdiParseMulticastList(const uint8_t *tlv, uint32_t bytes, NcmWdiMulticastList *list);
int NcmWdiFindMulticast(const NcmWdiMulticastList *list, const uint8_t address[6]);

enum { NcmWdiResetInvalid = -1, NcmWdiResetTruncated = -2, NcmWdiResetUnknownTlv = 1 };
typedef struct {
    uint8_t defaultMib;
    uint8_t hasMac;
    uint8_t mac[6];
} NcmWdiResetParameters;

int NcmWdiParseReset(const uint8_t *tlv, uint32_t bytes, NcmWdiResetParameters *out,
                      uint32_t *unknownType);

enum { NcmWdiMacStatisticsBytes = 4 + 6 + 13 * 8 };
typedef struct {
    uint64_t transmitted;
    uint64_t received;
    uint64_t ccmpReplays;
    uint64_t decrypted;
} NcmWdiMacStatistics;

int NcmWdiBuildMacStatistics(uint8_t *out, uint32_t bytes, const uint8_t peer[6],
                             const NcmWdiMacStatistics *statistics);

enum { NcmCcmpKeyBytes = 16, NcmWdiMaxCcmpKeys = 5 };
typedef struct {
    uint8_t peer[6];
    uint8_t hasPeer;
    uint8_t group;
    uint32_t index;
    uint64_t receiveSequence;
    uint8_t material[NcmCcmpKeyBytes];
} NcmWdiCcmpKey;

typedef struct {
    uint32_t count;
    uint32_t remove;
    NcmWdiCcmpKey keys[NcmWdiMaxCcmpKeys];
} NcmWdiCcmpKeys;

/* Caller must erase the output on success and on failure. */
int NcmWdiParseCcmpKeys(const uint8_t *tlvs, uint32_t bytes, NcmWdiCcmpKeys *keys);
int NcmWdiParseCcmpKeyDeletion(const uint8_t *tlvs, uint32_t bytes, NcmWdiCcmpKeys *keys);
#endif
