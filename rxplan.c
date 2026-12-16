#include "rxplan.h"
#include "httplan.h"

enum { RxSptEntries = 512 };

void NcmRxRefillInit(NcmRxRefill *refill)
{
    uint32_t slot;
    for (slot = 0; slot < NcmRxBufferCount; ++slot) {
        refill->queued[slot] = (uint16_t)slot;
        refill->consumed[slot] = 0;
    }
    refill->head = NcmRxBufferCount;
    refill->tail = 0;
}

int NcmRxRefillObserve(NcmRxRefill *refill, uint32_t tailWords)
{
    const uint32_t mask = NcmRxRefillEntries - 1;
    uint32_t tail = tailWords / NcmRxRefillWords;
    if (tail >= NcmRxRefillEntries || tailWords % NcmRxRefillWords ||
        ((tail - refill->tail) & mask) > ((refill->head - refill->tail) & mask))
        return -1;
    while (refill->tail != tail) {
        uint32_t slot = refill->queued[refill->tail];
        refill->consumed[slot] = 1;
        refill->tail = (refill->tail + 1) & mask;
    }
    return 0;
}

int NcmRxRefillRepost(NcmRxRefill *refill, uint32_t slot,
                      const NcmRxRecord *record, NcmDpLinkAddress *entry)
{
    uint32_t next = (refill->head + 1) & (NcmRxRefillEntries - 1);
    if (slot >= NcmRxBufferCount || !refill->consumed[slot] || next == refill->tail ||
        NcmDpEncodeLinkAddress(entry, record->deviceAddress, record->cookie, 6))
        return -1;
    refill->queued[refill->head] = (uint16_t)slot;
    refill->consumed[slot] = 0;
    refill->head = next;
    return 0;
}

int NcmRxPrepare(NcmDpLinkAddress *ring, uint32_t ringEntries,
                 NcmRxRecord *records, uint64_t *spt, uint32_t count,
                 uint64_t buffersDevice, uint32_t bufferBytes,
                 uint32_t pptIndex, uint32_t returnManager)
{
    uint64_t total;
    uint32_t i, cookie;
    NcmDpLinkAddress entry;

    if (!ring || !records || !spt || !count || count > RxSptEntries ||
        ringEntries < 2 || (ringEntries & (ringEntries - 1)) ||
        count >= ringEntries || !buffersDevice || (buffersDevice & 127) ||
        !bufferBytes || (bufferBytes & 127) || pptIndex >= 2048 ||
        returnManager > 15)
        return -1;
    total = (uint64_t)count * bufferBytes;
    if (buffersDevice >= (UINT64_C(1) << 40) ||
        total > (UINT64_C(1) << 40) - buffersDevice)
        return -1;
    for (i = 0; i < ringEntries; ++i) {
        ring[i].addressLow = 0;
        ring[i].addressInfo = 0;
    }
    for (i = 0; i < count; ++i) {
        cookie = (pptIndex << 9) | i;
        if (NcmDpEncodeLinkAddress(&entry, buffersDevice + (uint64_t)i * bufferBytes,
                                   cookie, returnManager))
            return -1;
        records[i].deviceAddress = buffersDevice + (uint64_t)i * bufferBytes;
        records[i].cookie = cookie;
        records[i].bytes = bufferBytes;
        spt[i] = (uint64_t)(uintptr_t)&records[i];
        ring[i] = entry;
    }
    return 0;
}

int NcmRxFindRecord(const NcmRxRecord *records, uint32_t count,
                     const NcmDpLinkAddress *address, uint64_t convertedAddress)
{
    uint32_t cookie, index;
    uint64_t deviceAddress;
    const NcmRxRecord *record;
    if (!records || !address || !count || count > RxSptEntries)
        return -1;
    cookie = address->addressInfo >> 12;
    index = cookie & (RxSptEntries - 1);
    if (index >= count)
        return -1;
    record = &records[index];
    deviceAddress = address->addressLow | ((uint64_t)(address->addressInfo & 0xff) << 32);
    if (!deviceAddress || !record->bytes ||
        record->cookie != cookie || record->deviceAddress != deviceAddress ||
        (convertedAddress && convertedAddress != (uint64_t)(uintptr_t)record))
        return -1;
    return (int)index;
}

int NcmRxReoBuffer(const uint32_t descriptor[NcmReoDestinationWords],
                    const NcmRxRecord *records, uint32_t count)
{
    NcmDpLinkAddress address;
    uint64_t converted;
    if (!descriptor || (descriptor[7] & 1)) /* Link descriptor, not an MSDU buffer. */
        return -1;
    address.addressLow = descriptor[0];
    address.addressInfo = descriptor[1];
    converted = descriptor[5] | ((uint64_t)descriptor[6] << 32);
    return NcmRxFindRecord(records, count, &address, converted);
}

int NcmRxDescribeReo(const uint32_t descriptor[NcmReoDestinationWords],
                      const NcmRxRecord *records, uint32_t count, uint32_t *bytes)
{
    uint32_t length;
    int slot;
    if (!descriptor || !bytes || (descriptor[7] & 0x1fff) != 2 ||
        (descriptor[4] & 0x20007) != 3)
        return -1;
    slot = NcmRxReoBuffer(descriptor, records, count);
    length = (descriptor[4] >> 3) & 0x3fff;
    if (slot < 0 || !length || length > records[slot].bytes)
        return -1;
    *bytes = length;
    return slot;
}

static uint32_t NcmRxReadLe32(const uint8_t *p)
{
    return p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int NcmRxReadMsdu(const uint8_t *buffer, uint32_t capacity, uint32_t reoBytes,
                   NcmRxMsdu *out)
{
    enum { LengthOffset = 80, DecapOffset = 84, ErrorOffset = 128, DoneOffset = 132 };
    const uint32_t errors = 0xfc431000; /* RX truncation, integrity or decryption errors */
    uint32_t bytes, offset;
    if (!buffer || !out || capacity < NcmHttRxPayloadOffset ||
        !(NcmRxReadLe32(buffer + DoneOffset) & 0x80000000u) ||
        (NcmRxReadLe32(buffer + ErrorOffset) & errors))
        return -1;
    bytes = NcmRxReadLe32(buffer + LengthOffset) & 0x3fff;
    offset = NcmHttRxPayloadOffset + ((buffer[51] >> 2) & 3);
    if (!bytes || bytes != reoBytes || offset > capacity || bytes > capacity - offset)
        return -1;
    out->payload = buffer + offset;
    out->bytes = bytes;
    out->format = (NcmRxReadLe32(buffer + DecapOffset) >> 8) & 3;
    return 0;
}

static const uint8_t NcmEapolSnap[] = {0xaa, 0xaa, 3, 0, 0, 0, 0x88, 0x8e};

static uint32_t NcmRxEapolOffset(const NcmRxMsdu *msdu, uint32_t *bytes)
{
    const uint8_t *frame;
    uint32_t offset, length;
    if (!msdu || !msdu->payload)
        return 0;
    frame = msdu->payload;
    if (msdu->format == 2) { /* Ethernet II */
        offset = 14;
        if (msdu->bytes < offset || frame[12] != 0x88 || frame[13] != 0x8e)
            return 0;
    } else if (msdu->format == 1) { /* Native Wi-Fi */
        uint32_t i, header;
        if (msdu->bytes < 24 || (frame[0] != 0x08 && frame[0] != 0x88) ||
            (frame[1] & 0xc7) != 2 || (frame[22] & 0x0f))
            return 0;
        header = frame[0] == 0x88 ? 26 : 24;
        offset = header + sizeof(NcmEapolSnap);
        if (msdu->bytes < offset)
            return 0;
        for (i = 0; i < sizeof(NcmEapolSnap); ++i)
            if (frame[header + i] != NcmEapolSnap[i])
                return 0;
    } else {
        return 0;
    }
    if (msdu->bytes - offset < 4)
        return 0;
    length = 4 + (((uint32_t)frame[offset + 2] << 8) | frame[offset + 3]);
    if (length > msdu->bytes - offset)
        return 0;
    *bytes = length;
    return offset;
}

int NcmRxIsEapol(const NcmRxMsdu *msdu)
{
    uint32_t bytes;
    return NcmRxEapolOffset(msdu, &bytes) != 0;
}

static int NcmRxMatchesMac(const uint8_t *first, const uint8_t *second)
{
    uint32_t i;
    for (i = 0; i < 6 && first[i] == second[i]; ++i) {}
    return i == 6;
}

uint32_t NcmRxCopyStationCcmp(uint8_t *out, uint32_t capacity, const uint8_t *buffer,
                              uint32_t bufferBytes, uint32_t reoBytes, const uint8_t station[6],
                              const uint8_t bssid[6], NcmRxCcmpPacket *packet)
{
    enum { MpduTag = NcmHttRxMpduStartOffset, Mpdu = MpduTag + 8, Pn = 12,
           Cipher = 28, Valid = 44, Key = 48, FrameControl = 56,
           Receiver = 60, Transmitter = 66, Source = 72, Sequence = 78, Qos = 86 };
    enum { Required = 0x5025d, Unexpected = 0x27c20, Status = 132,
           DecryptBypass = 1u << 23, DecryptResult = 7u << 10, Ccmp128 = 6 };
    const uint8_t *mpdu, *frame;
    uint32_t tag, flags, header, payload, prefix, i;
    NcmRxMsdu msdu;
    if (!out || !station || !bssid || !packet ||
        NcmRxReadMsdu(buffer, bufferBytes, reoBytes, &msdu) ||
        (NcmRxReadLe32(buffer + Status) & DecryptResult) ||
        (NcmRxReadLe32(buffer + Status - 4) & DecryptBypass))
        return 0;
    tag = NcmRxReadLe32(buffer + MpduTag);
    if (((tag >> 1) & 0x1ff) != 194 || ((tag >> 10) & 0xfff) < Qos + 2)
        return 0;
    mpdu = buffer + Mpdu;
    flags = NcmRxReadLe32(mpdu + Valid);
    if ((flags & Required) != Required || (flags & Unexpected) ||
        ((mpdu[Cipher] >> 2) & 0xf) != Ccmp128 || mpdu[Key] > 3 ||
        (mpdu[FrameControl] != 0x08 && mpdu[FrameControl] != 0x88) ||
        (mpdu[FrameControl + 1] & 0xc7) != 0x42 || (mpdu[Sequence] & 0xf) ||
        !NcmRxMatchesMac(mpdu + Transmitter, bssid) ||
        (!(mpdu[Receiver] & 1) && !NcmRxMatchesMac(mpdu + Receiver, station)))
        return 0;
    header = mpdu[FrameControl] == 0x88 ? 26 : 24;
    if (header == 26 && (!(flags & 0x80) || (mpdu[Qos] & 0x80)))
        return 0;
    frame = msdu.payload;
    if (msdu.format == 2) {
        payload = 14;
        prefix = 8;
        if (msdu.bytes < payload || !NcmRxMatchesMac(frame, mpdu + Receiver) ||
            !NcmRxMatchesMac(frame + 6, mpdu + Source) ||
            (((uint32_t)frame[12] << 8) | frame[13]) < 1536)
            return 0;
    } else if (msdu.format == 1) {
        if (msdu.bytes < 24 || (frame[0] != mpdu[FrameControl] &&
                                !(header == 26 && frame[0] == 0x08)))
            return 0;
        // Native Wi-Fi decapsulation can omit QoS Control. The original
        // frame control and QoS fields come from the validated MPDU TLV.
        payload = frame[0] == 0x88 ? 26 : 24;
        prefix = 0;
        if (msdu.bytes < payload + 8 ||
            !NcmRxMatchesMac(frame + 4, mpdu + Receiver) ||
            !NcmRxMatchesMac(frame + 10, mpdu + Transmitter) ||
            !NcmRxMatchesMac(frame + 16, mpdu + Source))
            return 0;
        if (payload != header) {
            for (i = 0; i < 6; ++i)
                if (frame[payload + i] != NcmEapolSnap[i])
                    return 0;
        }
    } else {
        return 0;
    }
    if (capacity < header + prefix || msdu.bytes - payload > capacity - header - prefix)
        return 0;
    packet->packetNumber = NcmRxReadLe32(mpdu + Pn) |
                           ((uint64_t)(NcmRxReadLe32(mpdu + Pn + 4) & 0xffff) << 32);
    if (!packet->packetNumber)
        return 0;
    packet->group = mpdu[Receiver] & 1;
    packet->keyIndex = mpdu[Key];
    packet->trafficClass = header == 26 ? mpdu[Qos] & 0x0f : 16;
    for (i = 0; i < 24; ++i)
        out[i] = mpdu[FrameControl + i];
    if (header == 26) {
        out[24] = mpdu[Qos];
        out[25] = mpdu[Qos + 1];
    }
    if (prefix) {
        for (i = 0; i < 6; ++i)
            out[header + i] = NcmEapolSnap[i]; /* LLC/SNAP prefix for Ethernet II */
        out[header + 6] = frame[12];
        out[header + 7] = frame[13];
    }
    for (i = payload; i < msdu.bytes; ++i)
        out[header + prefix + i - payload] = frame[i];
    return header + prefix + msdu.bytes - payload;
}

uint32_t NcmRxCopyStationEapol(uint8_t *out, uint32_t capacity,
                               const NcmRxMsdu *msdu, const uint8_t station[6],
                               const uint8_t bssid[6])
{
    enum { Dot11Header = 24, Receiver = 4, Transmitter = 10, Source = 16 };
    uint32_t offset, bytes, header, i;
    const uint8_t *frame;
    if (!out || !station || !bssid || ((station[0] | bssid[0]) & 1))
        return 0;
    offset = NcmRxEapolOffset(msdu, &bytes);
    if (!offset)
        return 0;
    frame = msdu->payload;
    header = msdu->format == 1 ? offset : Dot11Header + sizeof(NcmEapolSnap);
    if (capacity < header || bytes > capacity - header)
        return 0;
    if (msdu->format == 1) {
        if (!NcmRxMatchesMac(frame + Receiver, station) ||
            !NcmRxMatchesMac(frame + Transmitter, bssid) ||
            !NcmRxMatchesMac(frame + Source, bssid))
            return 0;
        for (i = 0; i < header; ++i)
            out[i] = frame[i];
    } else {
        if (!NcmRxMatchesMac(frame, station) || !NcmRxMatchesMac(frame + 6, bssid))
            return 0;
        for (i = 0; i < Dot11Header; ++i)
            out[i] = 0;
        out[0] = 0x08; /* 802.11 data */
        out[1] = 0x02; /* From DS */
        for (i = 0; i < 6; ++i) {
            out[Receiver + i] = station[i];
            out[Transmitter + i] = out[Source + i] = bssid[i];
        }
        for (i = 0; i < sizeof(NcmEapolSnap); ++i)
            out[Dot11Header + i] = NcmEapolSnap[i];
    }
    for (i = 0; i < bytes; ++i)
        out[header + i] = frame[offset + i];
    return header + bytes;
}
