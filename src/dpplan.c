#include "dpplan.h"

enum { Reo = 0x00a38000, Tcl = 0x00a44000, Wbm = 0x00a34000 };

int NcmDpEncodeLinkAddress(NcmDpLinkAddress *out, uint64_t address,
                           uint32_t cookie, uint32_t returnManager)
{
    if (!out || !address || (address & 127) || (address >> 40) ||
        cookie > 0xfffff || returnManager > 15)
        return -1;
    out->addressLow = (uint32_t)address;
    out->addressInfo = (uint32_t)(address >> 32) |
                       (returnManager << 8) | (cookie << 12);
    return 0;
}

int NcmDpBuildIdleEntries(NcmDpLinkAddress *entries, uint32_t ringEntries,
                          uint64_t bankAddress, uint32_t bankBytes,
                          uint32_t bankId, uint32_t returnManager,
                          uint32_t *entriesWritten)
{
    uint32_t count, i, cookie;
    uint64_t bytes;
    if (!entries || !entriesWritten || ringEntries < 2 ||
        (ringEntries & (ringEntries - 1)) || bankId >= 8 || returnManager > 15 ||
        !bankAddress || (bankAddress & 127))
        return -1;
    count = ringEntries - 1;
    bytes = (uint64_t)count * 128;
    if (bytes > bankBytes || count > 0x1bfff ||
        bankAddress >= (UINT64_C(1) << 40) ||
        bytes > (UINT64_C(1) << 40) - bankAddress)
        return -1;
    for (i = 0; i < count; ++i) {
        cookie = ((count - i + 0x4000) << 3) | bankId;
        if (NcmDpEncodeLinkAddress(&entries[i], bankAddress + (uint64_t)i * 128,
                                   cookie, returnManager))
            return -1;
    }
    entries[count].addressLow = 0;
    entries[count].addressInfo = 0;
    *entriesWritten = count;
    return 0;
}

int NcmDpReserve(NcmDpArenaPlan *arena, uint32_t bytes, uint32_t alignment,
                 uint32_t *offset, uint64_t *deviceAddress)
{
    uint64_t current, aligned, displacement;
    if (!arena || !offset || !deviceAddress || !bytes || !alignment ||
        (alignment & (alignment - 1)) || arena->used > arena->bytes ||
        arena->deviceBase > UINT64_MAX - arena->used)
        return -1;
    current = arena->deviceBase + arena->used;
    if (current > UINT64_MAX - (alignment - 1))
        return -1;
    aligned = (current + alignment - 1) & ~((uint64_t)alignment - 1);
    displacement = aligned - arena->deviceBase;
    if (displacement > arena->bytes || bytes > arena->bytes - displacement ||
        aligned > UINT64_MAX - (bytes - 1) ||
        aligned + bytes - 1 >= (UINT64_C(1) << 40))
        return -1;
    *offset = (uint32_t)displacement;
    *deviceAddress = aligned;
    arena->used = (uint32_t)displacement + bytes;
    return 0;
}

int NcmDpLocateRing(NcmDpRingLocation *out, NcmDpRingType type, uint32_t index)
{
    static const uint32_t completion[] = {0, 2, 4};
    uint32_t r0, r2, id, isDst = 0, completionRing = 0;

    if (!out)
        return -1;
    switch (type) {
    case NcmDpWbmIdle:
        if (index) return -1;
        r0 = Wbm + 0xd3c; r2 = Wbm + 0x30b8; id = 120;
        break;
    case NcmDpSwRelease:
        if (index) return -1;
        r0 = Wbm + 0x37c; r2 = Wbm + 0x3010; id = 121;
        break;
    case NcmDpTclData:
        if (index >= 3) return -1;
        r0 = Tcl + 0x900 + index * 0x78;
        r2 = Tcl + 0x2000 + index * 8;
        id = 24 + index;
        completionRing = completion[index];
        break;
    case NcmDpTxCompletion:
        if (index >= 3) return -1;
        completionRing = completion[index];
        r0 = Wbm + 0xe08 + completionRing * 0x78;
        r2 = Wbm + 0x30c8 + completionRing * 8;
        id = 128 + completionRing;
        isDst = 1;
        break;
    case NcmDpReoReinject:
        if (index) return -1;
        r0 = Reo + 0x304; r2 = Reo + 0x3028; id = 16;
        break;
    case NcmDpRxRelease:
        if (index) return -1;
        r0 = Wbm + 0xe08 + 3 * 0x78;
        r2 = Wbm + 0x30c8 + 3 * 8;
        id = 131; isDst = 1;
        break;
    case NcmDpReoException:
        if (index) return -1;
        r0 = Reo + 0x8a4; r2 = Reo + 0x3088; id = 0; isDst = 1;
        break;
    case NcmDpReoCommand:
        if (index) return -1;
        r0 = Reo + 0x28c; r2 = Reo + 0x3020; id = 20;
        break;
    case NcmDpReoStatus:
        if (index) return -1;
        r0 = Reo + 0xa84; r2 = Reo + 0x30a8; id = 21; isDst = 1;
        break;
    case NcmDpReoDestination:
        if (index >= NcmReoDestinationRings) return -1;
        r0 = Reo + 0x4e4 + index * 0x78;
        r2 = Reo + 0x3048 + index * 8;
        id = 1 + index; isDst = 1;
        break;
    default:
        return -1;
    }
    out->r0 = r0;
    out->r2 = r2;
    out->ringId = id;
    out->isDestination = isDst;
    out->completionRing = completionRing;
    return 0;
}

int NcmDpCommonRingSpec(NcmDpRingSpec *out, NcmDpRingType type, uint32_t index)
{
    NcmDpRingLocation location;
    uint32_t entries, entryBytes;
    if (!out || NcmDpLocateRing(&location, type, index))
        return -1;
    switch (type) {
    case NcmDpSwRelease: entries = 64; entryBytes = 32; break;
    case NcmDpTclData: entries = 512; entryBytes = 32; break;
    case NcmDpTxCompletion: entries = 32768; entryBytes = 32; break;
    case NcmDpReoReinject: entries = 32; entryBytes = 32; break;
    case NcmDpRxRelease: entries = 1024; entryBytes = 32; break;
    case NcmDpReoException: entries = 128; entryBytes = 32; break;
    case NcmDpReoCommand: entries = 128; entryBytes = 48; break;
    case NcmDpReoStatus: entries = 2048; entryBytes = 112; break;
    case NcmDpReoDestination: entries = 2048; entryBytes = NcmReoDestinationWords * 4; break;
    default: return -1; /* Idle list sizing depends on link descriptor banks. */
    }
    out->location = location;
    out->entries = entries;
    out->entryBytes = entryBytes;
    out->ringBytes = entries * entryBytes;
    return 0;
}

int NcmDpLocateReoStorage(uint32_t index, NcmReoDestinationStorage *storage)
{
    if (!storage || index >= NcmReoDestinationRings)
        return -1;
    storage->extraArena = index >= 2;
    if (storage->extraArena) {
        storage->ringOffset = (index - 2) * 0x10000;
        storage->producerOffset = 0x60000 + (index - 2) * 4;
    } else {
        storage->ringOffset = index ? 0x234000 : 0x212000;
        storage->producerOffset = index ? 0x223020 : 0x223010;
    }
    return 0;
}

int NcmDpBuildStationTx(uint32_t out[NcmDpTxWords], uint64_t address, uint32_t cookie,
                         uint32_t bytes, uint32_t pdev, uint32_t bank, uint32_t tid,
                         uint16_t astIndex, uint16_t astHash)
{
    NcmDpLinkAddress link;
    if (!out || !cookie || bytes < 24 || bytes > NcmDpStationTxMaxBytes ||
        !pdev || pdev > 3 || bank >= NcmDpStationTxBanks || tid > 15 ||
        NcmDpEncodeLinkAddress(&link, address, cookie, NcmDpTxReturnManager) ||
        bytes > (UINT64_C(1) << 40) - address)
        return -1;
    out[0] = link.addressLow;
    out[1] = link.addressInfo;
    out[2] = bank << 2;
    out[3] = (1u | (pdev << 11)) << 16; /* HTT v2 metadata for station vdev 0. */
    out[4] = bytes;
    out[5] = 1u | (tid << 4); /* Preserve the TID carried in WDI's QoS header. */
    out[6] = astIndex | ((uint32_t)(astHash & 0xf) << 20);
    out[7] = 0;
    return 0;
}

int NcmDpBuildStationTxExt(uint32_t out[NcmDpTxWords], uint64_t address,
                           uint32_t cookie, uint32_t pdev, uint32_t bank,
                           uint32_t tid, uint16_t astIndex, uint16_t astHash)
{
    NcmDpLinkAddress link;
    if (!out || !cookie || pdev == 0 || pdev > 3 || bank >= NcmDpStationTxBanks ||
        tid > 15 ||
        NcmDpEncodeLinkAddress(&link, address, cookie, NcmDpTxReturnManager))
        return -1;
    out[0] = link.addressLow;
    out[1] = link.addressInfo;
    out[2] = (bank << 2) | 2u; /* TCL points to an MSDU extension descriptor. */
    out[3] = (1u | (1u << 2) | (pdev << 11)) << 16; /* HTT v2, extension valid. */
    out[4] = NcmDpStationTxExtBytes | (1u << 21); /* To firmware, with HTT metadata. */
    out[5] = 1u | (tid << 4);
    out[6] = astIndex | ((uint32_t)(astHash & 0xf) << 20);
    out[7] = 0;
    return 0;
}

int NcmDpBuildStationTxExtData(uint32_t out[NcmDpStationTxExtBytes / 4],
                               uint64_t frameAddress, uint32_t frameBytes)
{
    if (!out || !frameAddress || (frameAddress >> 40) || frameBytes < 24 ||
        frameBytes > NcmDpStationTxMaxBytes)
        return -1;
    for (uint32_t i = 0; i < NcmDpStationTxExtBytes / 4; ++i)
        out[i] = 0;
    /* HAL_TX_MSDU_EXT_INFO*: packet address, override to RAW, OPEN cipher. */
    out[6] = (uint32_t)frameAddress;
    out[7] = (uint32_t)(frameAddress >> 32) | (1u << 8) | (7u << 11) |
             (frameBytes << 16);
    /* HTT metadata: valid-encrypt-type and host-owned TX descriptor pool. */
    out[18] = 0x80000100u;
    return 0;
}

uint32_t NcmDpStationTxPollBudget(uint32_t remaining, uint64_t elapsed)
{
    if (remaining != NcmDpStationTxSlots || elapsed < 15000 || elapsed >= 26000)
        return 0;
    return elapsed <= 24000 ? 2000u : (uint32_t)(26000 - elapsed);
}

int NcmDpStationTxDistance(uint32_t previous, uint32_t current, uint32_t limit)
{
    enum { RingWords = NcmDpStationTxRingEntries * NcmDpTxWords };
    uint32_t distance;
    if (previous >= RingWords || current >= RingWords ||
        previous % NcmDpTxWords || current % NcmDpTxWords)
        return -1;
    distance = ((current + RingWords - previous) % RingWords) / NcmDpTxWords;
    return distance <= limit ? (int)distance : -1;
}

static uint32_t NcmDpStationTxCompletionCookie(const uint32_t in[NcmDpTxWords])
{
    return ((in[7] >> 20) & 0xff) << 12 | ((in[2] >> 18) & 0xfff);
}

int NcmDpStationTxBatchIndex(const uint32_t in[NcmDpTxWords], uint32_t firstCookie,
                             uint64_t firstToken, uint32_t count)
{
    uint64_t index;
    if (in[2] & (1u << 30)) {
        const uint64_t token = (uint64_t)in[1] << 32 | in[0];
        if (token < firstToken)
            return -1;
        index = token - firstToken;
    } else {
        const uint32_t cookie = NcmDpStationTxCompletionCookie(in);
        if (!cookie || cookie > NcmDpStationTxCookieCount)
            return -1;
        index = cookie + (cookie < firstCookie ? NcmDpStationTxCookieCount : 0) - firstCookie;
    }
    return index < count ? (int)index : -1;
}

int NcmDpReadStationTxCompletion(const uint32_t in[NcmDpTxWords], uint32_t cookie,
                                  uint64_t token, uint32_t *source, uint32_t *reason,
                                  uint32_t *peer)
{
    uint32_t info, kind;
    if (!in || !cookie || cookie > 0xfffff || !token || !source || !reason || !peer)
        return -1;
    info = in[2];
    kind = info & 7;
    if ((kind != 0 && kind != 3) || (info & 0x800001c0u))
        return -1;
    if (info & (1u << 30)) {
        if (((uint64_t)in[1] << 32 | in[0]) != token)
            return -1;
    } else if (NcmDpStationTxCompletionCookie(in) != cookie) {
        return -1;
    }
    *source = kind;
    *reason = (info >> 13) & 0xf;
    *peer = in[7] & 0xffff;
    return 0;
}
