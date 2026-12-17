#include "wdiconnect.h"
#include "dot11assoc.h"
#include "rsn.h"
#include "wifichannel.h"
#include "wmiscan.h"
static uint32_t Le16(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
}
static uint32_t Le32(const uint8_t *p)
{
    return Le16(p) | (Le16(p + 2) << 16);
}

static int SameBssid(const uint8_t *first, const uint8_t *second)
{
    uint32_t i;
    for (i = 0; i < 6 && first[i] == second[i]; ++i) {}
    return i == 6;
}

enum { BeaconIntervalOffset = 8, BeaconFixedBytes = 12 };
enum {
    ConnectMalformedBss = 0x10000,
    ConnectUnsupportedChannel,
    ConnectNoFrame,
    ConnectMissingSsidOrRsn,
    ConnectUnsupportedRsn,
    ConnectUnmatchedSsid,
    ConnectInvalidInterval,
    ConnectNoCandidate,
    ConnectInvalidPayload,
    ConnectBssElement = 0x20000,
    ConnectParameter = 0x30000,
    ConnectTaskElement = 0x40000
};

int NcmWdiParseConnectBss(const uint8_t *tlv, uint32_t bytes,
                          NcmWdiConnectBss *out)
{
    NcmWdiConnectBss result = {0};
    uint32_t pos = 4, end, seen = 0, i, any = 0;
    if (!tlv || !out || bytes < 4 || Le16(tlv) != 0x34)
        return -1;
    end = 4 + Le16(tlv + 2);
    if (end > bytes) return -1;
    while (pos < end) {
        uint32_t type, length, bit = 0;
        const uint8_t *value;
        if (end - pos < 4) return -1;
        type = Le16(tlv + pos);
        length = Le16(tlv + pos + 2);
        pos += 4;
        if (length > end - pos) return -1;
        value = tlv + pos;
        if (type == 2) {
            bit = 1;
            if (length < 6 || (value[0] & 1)) return -1;
            for (i = 0; i < 6; ++i) {
                result.bssid[i] = value[i];
                any |= value[i];
            }
            if (!any) return -1;
        } else if (type == 0x0b) {
            bit = 2;
            if (length < 8) return -1;
            result.rssi = (int32_t)Le32(value);
            result.linkQuality = Le32(value + 4);
            if (result.linkQuality > 100) return -1;
        } else if (type == 0x3a) {
            bit = 4;
            if (length < 8) return -1;
            result.channel = Le32(value);
            result.band = Le32(value + 4);
        } else if (type == 0x0a) {
            bit = 8;
            if (length < BeaconFixedBytes) return -1;
            result.beacon = value;
            result.beaconBytes = length;
        } else if (type == 0x09) {
            bit = 16;
            if (length < BeaconFixedBytes) return -1;
            result.probeResponse = value;
            result.probeResponseBytes = length;
        } else if (type == 0x10f) {
            enum { HostPreferred = 1, RecentAssociationError = 2 };
            bit = 32;
            /* These flags annotate the host's candidate order. AP-requested
             * transition and unknown flags require their own handling. */
            if (length != 4 || (Le32(value) & ~(HostPreferred | RecentAssociationError)))
                return ConnectBssElement | type;
        } else {
            /* Parsing may preserve unknown TLVs, but the limited connection
             * check must not ignore possible per-BSS restrictions. */
            result.unsupported = ConnectBssElement | type;
        }
        if (bit && (seen & bit)) return -1;
        seen |= bit;
        pos += length;
    }
    if ((seen & 7) != 7)
        return ConnectMalformedBss;
    if (!NcmWifiFrequency(result.band, result.channel) ||
        (result.band == NcmWifiBand24 && result.channel > 11))
        return ConnectUnsupportedChannel;
    *out = result;
    return 0;
}

static int Contains32(const uint8_t *p, uint32_t bytes, uint32_t value)
{
    uint32_t i;
    if (!bytes || (bytes % 4)) return -1;
    for (i = 0; i < bytes; i += 4)
        if (Le32(p + i) == value) return 1;
    return 0;
}

static int BssidListMatches(const uint8_t *list, uint32_t bytes,
                            const uint8_t *bssid, int allowedList)
{
    static const uint8_t any[6] = {255, 255, 255, 255, 255, 255};
    uint32_t i;
    int match = 0;
    if (!bytes || bytes % 6) return -1;
    for (i = 0; i < bytes; i += 6) {
        if (allowedList && SameBssid(list + i, any))
            match = 1;
        else if (list[i] & 1)
            return -1;
        else if (SameBssid(list + i, bssid))
            match = 1;
    }
    return match;
}

static int CheckPskCcmp(const uint8_t *parameters, uint32_t bytes,
                        const NcmWdiConnectBss *candidate,
                        const uint8_t *vhtRules, uint32_t vhtRulesBytes,
                        NcmWdiStationTarget *target)
{
    const uint8_t *ssid = 0, *frame;
    uint32_t ssidBytes = 0, frameBytes, pos, end, seen = 0, matchingSsid = 0, i;
    NcmRsnInfo rsn = {0};
    NcmVht80Info vht80 = {0};
    int haveRsn = 0;
    uint8_t allowedPhy;
    uint8_t htAmpdu;
    uint32_t frequency;
    if (!parameters || !candidate || bytes < 4 || Le16(parameters) != 0x33)
        return ConnectInvalidPayload;
    frequency = NcmWifiFrequency(candidate->band, candidate->channel);
    if (!frequency || (candidate->band == NcmWifiBand24 && candidate->channel > 11) ||
        (candidate->band == NcmWifiBand5 && !vhtRules))
        return ConnectUnsupportedChannel;
    allowedPhy = candidate->band == NcmWifiBand5 ? NcmWdiAllowVht : NcmWdiAllowErp | NcmWdiAllowHt;
    if (candidate->unsupported)
        return (int)candidate->unsupported;
    frame = candidate->beacon ? candidate->beacon : candidate->probeResponse;
    frameBytes = candidate->beacon ? candidate->beaconBytes : candidate->probeResponseBytes;
    if (!frame || frameBytes < BeaconFixedBytes)
        return ConnectNoFrame;
    /* Extract only the SSID and RSN IE from the caller-owned frame. */
    pos = BeaconFixedBytes;
    while (pos < frameBytes) {
        uint32_t id, length;
        if (frameBytes - pos < 2) return -1;
        id = frame[pos++];
        length = frame[pos++];
        if (length > frameBytes - pos) return -1;
        if (id == 0) {
            if (ssid || !length || length > 32) return -1;
            ssid = frame + pos;
            ssidBytes = length;
        } else if (id == 48) {
            if (haveRsn || NcmParseRsn(frame + pos, length, &rsn))
                return -1;
            haveRsn = 1;
        }
        pos += length;
    }
    if (!ssid || !haveRsn)
        return ConnectMissingSsidOrRsn;
    if (!rsn.groupCcmp || !rsn.pairwiseCcmp || !rsn.akmPsk || rsn.mfpRequired)
        return ConnectUnsupportedRsn;
    end = 4 + Le16(parameters + 2);
    if (end > bytes) return -1;
    pos = 4;
    while (pos < end) {
        uint32_t type, length, bit = 0;
        const uint8_t *value;
        if (end - pos < 4) return -1;
        type = Le16(parameters + pos);
        length = Le16(parameters + pos + 2);
        pos += 4;
        if (length > end - pos) return -1;
        value = parameters + pos;
        if (type == 0x3b) {
            if (length > 32) return -1;
            if (length == ssidBytes) {
                for (i = 0; i < length && value[i] == ssid[i]; ++i) {}
                if (i == length) matchingSsid = 1;
            }
        } else if (type == 0x3c || type == 0x3d || type == 0x3e) {
            int found = Contains32(value, length, type == 0x3c ? 7 : 4);
            bit = type == 0x3c ? 1 : (type == 0x3d ? 2 : 4);
            if (found != 1) return ConnectParameter | type;
        } else if (type == 0x3f) {
            bit = 8;
            /* No roaming, hidden SSID, PMF, FIPS, or BSS transition yet. */
            if (length != 14 || value[0] || value[1] || value[2] > 1 ||
                value[3] || value[4] || Le32(value + 5) || Le32(value + 9) ||
                value[13])
                return ConnectParameter | type;
        } else if (type == 0x19) {
            bit = 16;
            allowedPhy &= (uint8_t)((Contains32(value, length, 6) == 1 ? NcmWdiAllowErp : 0) |
                                    (Contains32(value, length, 7) == 1 ? NcmWdiAllowHt : 0) |
                                    (Contains32(value, length, 8) == 1 ? NcmWdiAllowVht : 0));
            if (!allowedPhy)
                return ConnectParameter | type;
        } else if (type == 0xc2 || type == 0xc3) {
            int allowedList = type == 0xc2;
            bit = allowedList ? 32 : 64;
            if (BssidListMatches(value, length, candidate->bssid, allowedList) != allowedList)
                return ConnectParameter | type;
        } else {
            /* Extra IEs and other policies require their own handling. */
            return ConnectParameter | type;
        }
        if (bit && (seen & bit)) return -1;
        seen |= bit;
        pos += length;
    }
    if ((seen & 15) != 15)
        return ConnectInvalidPayload;
    if (!matchingSsid)
        return ConnectUnmatchedSsid;
    if (candidate->band == NcmWifiBand5) {
        if (NcmParseVht80Ies(frame + BeaconFixedBytes, frameBytes - BeaconFixedBytes,
                             frequency, &vht80) ||
            NcmWmiVht80Policy(vhtRules, vhtRulesBytes, frequency,
                              vht80.centerMhz, 0, 0) != NcmVht80Candidate)
            return ConnectUnsupportedChannel;
    } else if (!NcmDot11Ht20Mcs(frame + BeaconFixedBytes, frameBytes - BeaconFixedBytes, &htAmpdu)) {
        allowedPhy &= NcmWdiAllowErp;
    }
    if (!allowedPhy)
        return ConnectParameter | 0x19;
    if (target) {
        uint16_t interval = (uint16_t)Le16(frame + BeaconIntervalOffset);
        if (!interval || frameBytes > sizeof(target->beacon))
            return ConnectInvalidInterval;
        for (i = 0; i < sizeof(*target); ++i)
            ((uint8_t *)target)[i] = 0;
        target->beaconInterval = interval;
        target->allowedPhy = allowedPhy;
        target->ssidBytes = ssidBytes;
        target->frequency = frequency;
        target->vht80 = vht80;
        for (i = 0; i < 6; ++i)
            target->bssid[i] = candidate->bssid[i];
        for (i = 0; i < ssidBytes; ++i)
            target->ssid[i] = ssid[i];
        target->beaconBytes = frameBytes;
        for (i = 0; i < frameBytes; ++i)
            target->beacon[i] = frame[i];
    }
    return 0;
}

int NcmWdiCheckPskCcmpCore(const uint8_t *parameters, uint32_t bytes,
                           const NcmWdiConnectBss *candidate)
{
    return CheckPskCcmp(parameters, bytes, candidate, 0, 0, 0);
}

int NcmWdiSelectPskCcmp(const uint8_t *tlvs, uint32_t bytes,
                         const uint8_t *vhtRules, uint32_t vhtRulesBytes,
                         NcmWdiStationTarget *out)
{
    uint32_t pos, size, parameters = 0, parametersBytes = 0;
    int parseError = ConnectNoCandidate, policyError = 0;
    if (!tlvs || !out)
        return -1;
    for (pos = 0; pos < bytes; pos += size) {
        if (bytes - pos < 4)
            return ConnectInvalidPayload;
        size = Le16(tlvs + pos + 2) + 4;
        if (size > bytes - pos)
            return -1;
        if (Le16(tlvs + pos) == 0x33) {
            if (parametersBytes)
                return -1;
            parameters = pos;
            parametersBytes = size;
        } else if (Le16(tlvs + pos) != 0x34) {
            return ConnectTaskElement | Le16(tlvs + pos);
        }
    }
    if (!parametersBytes)
        return -1;
    for (pos = 0; pos < bytes; pos += size) {
        NcmWdiConnectBss candidate;
        int error;
        size = Le16(tlvs + pos + 2) + 4;
        if (Le16(tlvs + pos) != 0x34)
            continue;
        error = NcmWdiParseConnectBss(tlvs + pos, size, &candidate);
        if (error) {
            parseError = error;
            continue;
        }
        policyError = CheckPskCcmp(tlvs + parameters, parametersBytes, &candidate,
                                   vhtRules, vhtRulesBytes, out);
        if (!policyError)
            return 0;
    }
    return policyError ? policyError : parseError;
}

int NcmWdiBuildAssocResult(uint8_t *out, uint32_t bytes, const uint8_t bssid[6],
                            uint32_t dot11Status, int duringAuthentication)
{
    enum { Parameters = 18, ParameterBytes = 44, PhyList = Parameters + ParameterBytes };
    uint32_t i;
    if (!out || bytes < NcmWdiAssocResultBytes || !bssid || (bssid[0] & 1) ||
        (!dot11Status && duringAuthentication) || dot11Status > 0xffff)
        return -1;
    for (i = 0; i < NcmWdiAssocResultBytes; ++i) out[i] = 0;
    out[0] = 0x35; /* association result container */
    out[2] = NcmWdiAssocResultBytes - 4;
    out[4] = 2;
    out[6] = 6;
    for (i = 0; i < 6; ++i) out[8 + i] = bssid[i];
    out[14] = 0x2d;
    out[16] = ParameterBytes;
    if (dot11Status)
        out[Parameters] = duringAuthentication ? 44 : 54;
    out[Parameters + 4] = (uint8_t)dot11Status;
    out[Parameters + 5] = (uint8_t)(dot11Status >> 8);
    out[Parameters + 9] = 7; /* RSNA PSK */
    out[Parameters + 13] = 4; /* CCMP unicast */
    out[Parameters + 17] = 4; /* CCMP multicast */
    out[Parameters + 28] = 3; /* DS unknown */
    out[Parameters + 36] = 1; /* 2.4 GHz */
    out[PhyList] = 0x19;
    out[PhyList + 2] = 4;
    out[PhyList + 4] = 6; /* ERP */
    return 0;
}

int NcmWdiBuildAssocSuccess(uint8_t *out, uint32_t bytes, const uint8_t bssid[6],
                             const NcmWdiAssocFrames *frames, uint32_t *written)
{
    uint32_t i, j, required = NcmWdiAssocResultBytes;
    if (!frames || !written)
        return -1;
    {
        const uint8_t *bodies[] = {frames->request, frames->response, frames->beacon};
        const uint32_t lengths[] = {frames->requestBytes, frames->responseBytes, frames->beaconBytes};
        const uint32_t minimum[] = {4, 6, 12};
        for (i = 0; i < 3; ++i) {
            if (!bodies[i] || lengths[i] < minimum[i] || lengths[i] > NcmWdiAssocBodyMax)
                return -1;
            required += 4 + lengths[i];
        }
        if (required > bytes || NcmWdiBuildAssocResult(out, bytes, bssid, 0, 0))
            return -1;
        if (frames->phyType == 7 || frames->phyType == 8)
            out[NcmWdiAssocResultBytes - 4] = (uint8_t)frames->phyType;
        if (frames->phyType == 8)
            out[18 + 36] = NcmWifiBand5;
        required = NcmWdiAssocResultBytes;
        for (i = 0; i < 3; ++i) {
            uint32_t length = lengths[i];
            out[required++] = (uint8_t)(0x2e + i);
            out[required++] = 0;
            out[required++] = (uint8_t)length;
            out[required++] = (uint8_t)(length >> 8);
            for (j = 0; j < length; ++j)
                out[required++] = bodies[i][j];
        }
    }
    out[2] = (uint8_t)(required - 4);
    out[3] = (uint8_t)((required - 4) >> 8);
    *written = required;
    return 0;
}

int NcmWdiParseDisconnect(const uint8_t *tlv, uint32_t bytes, uint8_t bssid[6])
{
    uint32_t i, any = 0;
    if (!tlv || !bssid || bytes != 12 || Le16(tlv) != 0x36 || Le16(tlv + 2) != 8 ||
        (tlv[4] & 1))
        return -1;
    for (i = 0; i < 6; ++i)
        any |= tlv[4 + i];
    if (!any)
        return -1;
    for (i = 0; i < 6; ++i)
        bssid[i] = tlv[4 + i];
    return 0;
}

int NcmWdiBuildDisassociation(uint8_t *out, uint32_t bytes, const uint8_t bssid[6], uint32_t reason)
{
    uint32_t i;
    if (!out || bytes < NcmWdiDisassociationBytes || !bssid || (bssid[0] & 1) || !reason)
        return -1;
    out[0] = 0xbc;
    out[1] = 0;
    out[2] = 10;
    out[3] = 0;
    for (i = 0; i < 6; ++i)
        out[4 + i] = bssid[i];
    for (i = 0; i < 4; ++i)
        out[10 + i] = (uint8_t)(reason >> (8 * i));
    return 0;
}

int NcmWdiParseStationPrivacy(const uint8_t *tlv, uint32_t bytes, uint32_t *eapolExempt)
{
    uint32_t action, match;
    if (!eapolExempt)
        return -1;
    if (!bytes) {
        *eapolExempt = 0;
        return 0;
    }
    /* The STA advertises one exemption. Allow only the 802.1X control protocol. */
    if (!tlv || bytes != 14 || Le16(tlv) != 0x48 || Le16(tlv + 2) != 10 ||
        tlv[4] != 0x88 || tlv[5] != 0x8e)
        return -1;
    action = Le32(tlv + 6);
    match = Le32(tlv + 10);
    if (action > 2 || !match || match > 3)
        return -1;
    /* No key is installed in the preauthorization path. */
    *eapolExempt = action != 0 && (match & 1);
    return 0;
}

int NcmWdiParseStationFilter(const uint8_t *tlv, uint32_t bytes, uint32_t *mask)
{
    uint32_t requested;
    if (!tlv || !mask || bytes != 8 || Le16(tlv) != 0x47 || Le16(tlv + 2) != 4)
        return -1;
    requested = Le32(tlv + 4);
    *mask = requested;
    return (requested & ~(0x0fu | NcmWdiRxNativeData | NcmWdiRxBroadcastManagement)) != 0;
}

int NcmWdiParseMulticastList(const uint8_t *tlv, uint32_t bytes, NcmWdiMulticastList *list)
{
    uint32_t addressBytes = 0, row, col;
    if (!list)
        return -1;
    if (bytes) {
        if (!tlv || bytes < 4 || Le16(tlv) != 0x6a)
            return -1;
        addressBytes = Le16(tlv + 2);
        if (addressBytes != bytes - 4 || !addressBytes || addressBytes % 6 ||
            addressBytes / 6 > NcmWdiMulticastLimit)
            return -1;
    }
    list->count = addressBytes / 6;
    for (row = 0; row < NcmWdiMulticastLimit; ++row)
        for (col = 0; col < 6; ++col)
            list->addresses[row][col] = row < list->count ? tlv[4 + row * 6 + col] : 0;
    return 0;
}

int NcmWdiFindMulticast(const NcmWdiMulticastList *list, const uint8_t address[6])
{
    uint32_t row, col;
    for (row = 0; row < list->count; ++row) {
        for (col = 0; col < 6 && list->addresses[row][col] == address[col]; ++col) {}
        if (col == 6)
            return 1;
    }
    return 0;
}

int NcmWdiParseReset(const uint8_t *tlv, uint32_t bytes, NcmWdiResetParameters *out,
                      uint32_t *unknownType)
{
    enum { ResetParameters = 0xa2, ConfiguredMac = 0x99 };
    static const uint8_t zero[6] = {0};
    NcmWdiResetParameters result = {0};
    uint32_t seenParameters = 0;
    if (!tlv || !out || !unknownType)
        return NcmWdiResetInvalid;
    *unknownType = 0;
    while (bytes) {
        uint32_t type, length, i;
        if (bytes < 4)
            return NcmWdiResetTruncated;
        type = Le16(tlv);
        length = Le16(tlv + 2);
        tlv += 4;
        bytes -= 4;
        if (length > bytes)
            return NcmWdiResetTruncated;
        if (type == ResetParameters) {
            if (seenParameters || length != 1 || tlv[0] > 1)
                return NcmWdiResetInvalid;
            seenParameters = 1;
            result.defaultMib = tlv[0];
        } else if (type == ConfiguredMac) {
            if (result.hasMac || length != sizeof(result.mac) || (tlv[0] & 1) || SameBssid(tlv, zero))
                return NcmWdiResetInvalid;
            for (i = 0; i < sizeof(result.mac); ++i)
                result.mac[i] = tlv[i];
            result.hasMac = 1;
        } else {
            *unknownType = type;
            return NcmWdiResetUnknownTlv;
        }
        tlv += length;
        bytes -= length;
    }
    if (!seenParameters)
        return NcmWdiResetInvalid;
    *out = result;
    return 0;
}

int NcmWdiBuildMacStatistics(uint8_t *out, uint32_t bytes, const uint8_t peer[6],
                             const NcmWdiMacStatistics *statistics)
{
    uint32_t i;
    if (!out || bytes < NcmWdiMacStatisticsBytes || !peer || !statistics)
        return -1;
    for (i = 0; i < NcmWdiMacStatisticsBytes; ++i)
        out[i] = 0;
    out[0] = 0xa6; /* WDI_TLV_MAC_STATISTICS */
    out[2] = NcmWdiMacStatisticsBytes - 4;
    for (i = 0; i < 6; ++i)
        out[4 + i] = peer[i];
    for (i = 0; i < 8; ++i) {
        uint32_t shift = i * 8;
        out[10 + i] = (uint8_t)(statistics->transmitted >> shift);
        out[18 + i] = (uint8_t)(statistics->received >> shift);
        out[66 + i] = (uint8_t)(statistics->ccmpReplays >> shift);
        out[98 + i] = (uint8_t)(statistics->decrypted >> shift);
    }
    return NcmWdiMacStatisticsBytes;
}

static int NcmWdiParseCcmpKey(const uint8_t *tlvs, uint32_t bytes, uint32_t remove, NcmWdiCcmpKey *key)
{
    enum { Peer = 1, Index = 2, Type = 4, Sequence = 8, Material = 16 };
    uint32_t seen = 0, pos = 0, direction = 0;
    while (pos < bytes) {
        uint32_t type, size, bit, i, kind;
        const uint8_t *value;
        if (bytes - pos < 4)
            return -1;
        type = Le16(tlvs + pos);
        size = Le16(tlvs + pos + 2);
        pos += 4;
        if (size > bytes - pos)
            return -1;
        value = tlvs + pos;
        switch (type) {
        case 0x4c:
            bit = Peer;
            if (size != sizeof(key->peer)) return -1;
            for (i = 0; i < size; ++i) key->peer[i] = value[i];
            key->hasPeer = 1;
            break;
        case 0x4d:
            bit = Index;
            if (size != 4 || Le32(value) > 3) return -1;
            key->index = Le32(value);
            break;
        case 0x4e:
            bit = Type;
            if (size != 13 || Le32(value) != 4 || value[8]) return -1;
            direction = Le32(value + 4);
            kind = Le32(value + 9);
            if (kind != 1 && kind != 2) return -1;
            key->group = (uint8_t)(kind == 2);
            break;
        case 0x4f:
            bit = Sequence;
            if (remove || size != 6) return -1;
            key->receiveSequence = 0;
            for (i = 0; i < size; ++i)
                key->receiveSequence |= (uint64_t)value[i] << (8 * i);
            break;
        case 0x50:
            bit = Material;
            if (remove || size != sizeof(key->material)) return -1;
            for (i = 0; i < size; ++i) key->material[i] = value[i];
            break;
        default:
            return -1;
        }
        if (seen & bit)
            return -1;
        seen |= bit;
        pos += size;
    }
    if (!(seen & Type) || (!remove && (seen & (Sequence | Material)) != (Sequence | Material)))
        return -1;
    if (key->group)
        return (seen & Index) && (direction == 1 || direction == 3) ? 0 : -1;
    return (seen & Peer) && !(key->peer[0] & 1) && !key->index && direction == 3 ? 0 : -1;
}

static int NcmWdiParseCcmpKeyList(const uint8_t *tlvs, uint32_t bytes, uint32_t remove,
                                 NcmWdiCcmpKeys *keys)
{
    uint32_t pos = 0, i, slots = 0;
    if (!tlvs || !keys || !bytes)
        return -1;
    for (i = 0; i < sizeof(*keys); ++i)
        ((uint8_t *)keys)[i] = 0;
    keys->remove = remove;
    while (pos < bytes) {
        uint32_t size, slot;
        NcmWdiCcmpKey *key;
        if (bytes - pos < 4 || keys->count == NcmWdiMaxCcmpKeys ||
            Le16(tlvs + pos) != (remove ? 0x53u : 0x52u))
            return -1;
        key = &keys->keys[keys->count];
        size = Le16(tlvs + pos + 2);
        if (size > bytes - pos - 4 || NcmWdiParseCcmpKey(tlvs + pos + 4, size, remove, key))
            return -1;
        slot = key->group ? key->index + 1 : 0;
        if (slots & (1u << slot))
            return -1;
        slots |= 1u << slot;
        ++keys->count;
        pos += 4 + size;
    }
    return 0;
}

int NcmWdiParseCcmpKeys(const uint8_t *tlvs, uint32_t bytes, NcmWdiCcmpKeys *keys)
{
    return NcmWdiParseCcmpKeyList(tlvs, bytes, 0, keys);
}

int NcmWdiParseCcmpKeyDeletion(const uint8_t *tlvs, uint32_t bytes, NcmWdiCcmpKeys *keys)
{
    return NcmWdiParseCcmpKeyList(tlvs, bytes, 1, keys);
}
