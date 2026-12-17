#include "wdicaps.h"
#include "wdiconnect.h"
#include "wifichannel.h"
#include <stddef.h>

/* WDI TLV header: UINT16 type, UINT16 length, little-endian payload.
 * Field sets match the WDI 1.0.21 (Windows 10 1607) schema that the driver
 * registers via WDI_VERSION_1_0_21; the OS parser of any Win10 build accepts
 * that version. Values are conservative: no optional features advertised.
 */
enum {
    WdiTlvCommunicationCapabilities = 0xE,
    WdiTlvInterfaceCapabilities = 0xF,
    WdiTlvCommunicationConfiguration = 0x20,
    WdiTlvInterfaceAttributes = 0x21,
    WdiTlvStationCapabilities = 0x11,
    WdiTlvStationAttributes = 0x22,
    WdiTlvUnicastAlgorithmList = 0x13,
    WdiTlvMulticastDataAlgorithmList = 0x14,
    WdiTlvChannelList = 0x04,
    WdiTlvPhyTypeList = 0x19,
    WdiTlvBandCapabilities = 0x1A,
    WdiTlvPhyCapabilities = 0x1B,
    WdiTlvPhyTxPowerLevelList = 0x1C,
    WdiTlvPhyDataRateList = 0x1F,
    WdiTlvPhyInfo = 0x26,
    WdiTlvBandInfo = 0x27,
    WdiTlvDatapathAttributes = 0xB8,
    WdiTlvDatapathCapabilities = 0xB9,
    WdiTlvChannelWidthList = 0xF5,
    WdiTlvFirmwareVersion = 0xF4
};

enum {
    WdiAuth80211Open = 1,
    WdiAuthRsna = 6,
    WdiAuthRsnaPsk = 7,
    WdiCipherNone = 0,
    WdiCipherCcmp = 4
};

typedef struct {
    uint8_t *out;
    uint32_t capacity, used;
    int failed;
} Builder;

static void put(Builder *b, const void *data, uint32_t bytes)
{
    if (b->failed || b->used + bytes > b->capacity) {
        b->failed = 1;
        return;
    }
    for (uint32_t i = 0; i < bytes; ++i)
        b->out[b->used + i] = ((const uint8_t *)data)[i];
    b->used += bytes;
}

static void put8(Builder *b, uint8_t v) { put(b, &v, 1); }

static void put16(Builder *b, uint16_t v)
{
    uint8_t raw[2] = {(uint8_t)v, (uint8_t)(v >> 8)};
    put(b, raw, 2);
}

static void put32(Builder *b, uint32_t v)
{
    uint8_t raw[4] = {(uint8_t)v, (uint8_t)(v >> 8),
                      (uint8_t)(v >> 16), (uint8_t)(v >> 24)};
    put(b, raw, 4);
}

static uint32_t tlvBegin(Builder *b, uint16_t tag)
{
    uint32_t payload = b->used;
    put16(b, tag);
    put16(b, 0); /* length patched by tlvEnd */
    return payload;
}

static void tlvEnd(Builder *b, uint32_t payload)
{
    uint16_t length;
    if (b->failed)
        return;
    length = (uint16_t)(b->used - payload - 4);
    b->out[payload + 2] = (uint8_t)length;
    b->out[payload + 3] = (uint8_t)(length >> 8);
}

static void interfaceCapabilities(Builder *b, const uint8_t mac[6])
{
    uint32_t t = tlvBegin(b, WdiTlvInterfaceCapabilities);
    uint8_t zeroMask[6] = {0};
    put32(b, 1500);          /* MTU */
    put32(b, NcmWdiMulticastLimit);
    put16(b, 0);             /* backfill */
    put(b, mac, 6);          /* permanent MAC (per-boot LAA) */
    put32(b, 585000);        /* VHT80 MCS 7, two streams, long GI; kbps */
    put32(b, 585000);        /* same PHY rate for receive */
    put8(b, 1);              /* radio enabled by hardware */
    put8(b, 1);              /* radio enabled by software */
    put8(b, 0);              /* PLR */
    put8(b, 0);              /* FLR */
    put8(b, 0);              /* action frames */
    put8(b, 2);              /* RX spatial streams */
    put8(b, 2);              /* TX spatial streams */
    put8(b, 1);              /* concurrent channels */
    put8(b, 0);              /* antenna diversity */
    put8(b, 0);              /* eCSA */
    put8(b, 0);              /* MAC randomization */
    put(b, zeroMask, 6);     /* randomization bit mask */
    put32(b, 0);             /* Bluetooth coexistence */
    put8(b, 0);              /* non-WDI OIDs */
    put8(b, 0);              /* Fast Transition */
    put8(b, 0);              /* Mu-MIMO */
    put8(b, 1);              /* Miracast sink not supported */
    put8(b, 0);              /* 802.11v BSS transition */
    put8(b, 0);              /* IP docking (1.0.21) */
    tlvEnd(b, t);
}

static void stationCapabilities(Builder *b)
{
    uint32_t t = tlvBegin(b, WdiTlvStationCapabilities);
    put32(b, 1);             /* scan SSID list size */
    put32(b, 1);             /* desired BSSID list size */
    put32(b, 1);             /* desired SSID list size */
    put32(b, 1);             /* privacy exemption list size */
    put32(b, 4);             /* key mapping table size */
    put32(b, 4);             /* default key table size */
    put32(b, 13);            /* max WEP key value length */
    put32(b, 1);             /* per-STA default key tables */
    put8(b, 1);              /* WMM/QoS */
    put8(b, 0);              /* host FIPS mode */
    put8(b, 0);              /* 802.11w MFP */
    put8(b, 0);              /* auto power save */
    put8(b, 0);              /* maintain BSS list cache */
    put8(b, 0);              /* assoc outside preferred BSSID list */
    put32(b, 0);             /* network offload list size */
    put8(b, 0);              /* HESSID tracking */
    put8(b, 0);              /* HESSID offload */
    tlvEnd(b, t);
}

enum { PhyOfdm = 4, PhyErp = 6, PhyHt = 7, PhyVht = 8 };

static void phyCapabilities(Builder *b, uint32_t phyType)
{
    enum {
        DataRateRx = 0x02,
        DataRateTx = 0x04
    };
    static const uint16_t rates[] = {2, 4, 11, 22, 12, 18, 24, 36, 48, 72, 96, 108};
    uint32_t i, phy = tlvBegin(b, WdiTlvPhyInfo);
    uint32_t t = tlvBegin(b, WdiTlvPhyCapabilities);
    put32(b, phyType);
    put8(b, 0);        /* CF Poll */
    put32(b, 2304);
    put32(b, 0);       /* unspecified temperature class */
    put32(b, 0);       /* no antenna diversity advertised */
    tlvEnd(b, t);
    t = tlvBegin(b, WdiTlvPhyTxPowerLevelList);
    put32(b, 1);       /* nominal mW; firmware regulatory limits govern TX */
    tlvEnd(b, t);
    t = tlvBegin(b, WdiTlvPhyDataRateList);
    for (i = (phyType == PhyOfdm || phyType == PhyVht) ? 4 : 0;
         i < sizeof(rates) / sizeof(rates[0]); ++i) {
        put8(b, DataRateRx | DataRateTx);
        put16(b, rates[i]);
    }
    tlvEnd(b, t);
    tlvEnd(b, phy);
}

static void radioCapabilities(Builder *b, uint32_t bandId)
{
    enum { ChannelWidth20MHz = 20, ChannelWidth80MHz = 80 };
    uint32_t band = tlvBegin(b, WdiTlvBandInfo);
    uint32_t t = tlvBegin(b, WdiTlvBandCapabilities);
    uint32_t phyType = bandId == NcmWifiBand24 ? PhyErp : PhyOfdm;
    uint32_t i;
    put32(b, bandId);
    put8(b, 1);
    tlvEnd(b, t);
    t = tlvBegin(b, WdiTlvPhyTypeList);
    put32(b, phyType);
    if (bandId == NcmWifiBand24)
        put32(b, PhyHt);
    else
        put32(b, PhyVht);
    tlvEnd(b, t);
    t = tlvBegin(b, WdiTlvChannelList);
    for (i = 1; i <= 165; ++i) {
        uint32_t frequency = NcmWifiFrequency(bandId, i);
        if (frequency) {
            put32(b, i);
            put32(b, frequency);
        }
    }
    tlvEnd(b, t);
    t = tlvBegin(b, WdiTlvChannelWidthList);
    put32(b, ChannelWidth20MHz);
    if (bandId == NcmWifiBand5)
        put32(b, ChannelWidth80MHz);
    tlvEnd(b, t);
    tlvEnd(b, band);

    phyCapabilities(b, phyType);
    if (bandId == NcmWifiBand24)
        phyCapabilities(b, PhyHt);
    else
        phyCapabilities(b, PhyVht);
}

static void datapathCapabilities(Builder *b)
{
    uint32_t attributes = tlvBegin(b, WdiTlvDatapathAttributes);
    uint32_t caps = tlvBegin(b, WdiTlvDatapathCapabilities);
    put32(b, 0);       /* PCI memory-mapped interconnect */
    put8(b, 8);        /* Host peer table, including WDI's virtual peers */
    put8(b, 0);        /* Host scheduling */
    put16(b, 8);       /* Maximum scatter/gather elements per frame */
    put8(b, 0);        /* Completion for every TX frame */
    put16(b, 64);      /* Minimum effective frame size */
    put16(b, 1);       /* Frame allocation granularity */
    put8(b, 0);        /* No RX-to-TX forwarding */
    put32(b, 1170);    /* 585 Mb/s, in units of 0.5 Mb/s */
    tlvEnd(b, caps);
    tlvEnd(b, attributes);
}

static void stationAlgorithmList(Builder *b, uint16_t tag)
{
    static const uint32_t algorithms[][2] = {
        {WdiAuth80211Open, WdiCipherNone},
        {WdiAuthRsna, WdiCipherCcmp},
        {WdiAuthRsnaPsk, WdiCipherCcmp}
    };
    uint32_t t = tlvBegin(b, tag);
    size_t i;

    /* The Windows 10 WDI parser uses two UINT32 fields per pair. */
    for (i = 0; i < sizeof(algorithms) / sizeof(algorithms[0]); ++i) {
        put32(b, algorithms[i][0]);
        put32(b, algorithms[i][1]);
    }
    tlvEnd(b, t);
}

int NcmWdiBuildAdapterCapabilities(uint8_t *out, uint32_t capacity,
                                   uint32_t *written, const uint8_t mac[6])
{
    Builder b = {out, capacity, 0, 0};
    if (!out || !written || !mac || capacity < 4)
        return -1;
    {
        uint32_t communication = tlvBegin(&b, WdiTlvCommunicationConfiguration);
        uint32_t capabilities = tlvBegin(&b, WdiTlvCommunicationCapabilities);
        put32(&b, NcmWdiMaxCommandBytes);
        tlvEnd(&b, capabilities);
        tlvEnd(&b, communication);
    }
    {
        static const char firmwareVersion[] = "unknown";
        uint32_t iface = tlvBegin(&b, WdiTlvInterfaceAttributes);
        uint32_t version;
        interfaceCapabilities(&b, mac);
        version = tlvBegin(&b, WdiTlvFirmwareVersion);
        put(&b, firmwareVersion, sizeof(firmwareVersion));
        tlvEnd(&b, version);
        tlvEnd(&b, iface);
    }
    {
        uint32_t station = tlvBegin(&b, WdiTlvStationAttributes);
        stationCapabilities(&b);
        stationAlgorithmList(&b, WdiTlvUnicastAlgorithmList);
        stationAlgorithmList(&b, WdiTlvMulticastDataAlgorithmList);
        tlvEnd(&b, station);
    }
    datapathCapabilities(&b);
    radioCapabilities(&b, NcmWifiBand24);
    radioCapabilities(&b, NcmWifiBand5);
    if (b.failed)
        return -1;
    *written = b.used;
    return 0;
}
