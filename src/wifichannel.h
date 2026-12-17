#ifndef NCM_WIFI_CHANNEL_H
#define NCM_WIFI_CHANNEL_H
#include <stdint.h>

enum { NcmWifiBand24 = 1, NcmWifiBand5 = 2, NcmWifiVht80CenterCount = 6 };

static inline uint32_t NcmWifiFrequency(uint32_t band, uint32_t channel)
{
    if (band == NcmWifiBand24 && channel >= 1 && channel <= 13)
        return 2407 + channel * 5;
    if (band == NcmWifiBand5 &&
        ((channel >= 36 && channel <= 64 && channel % 4 == 0) ||
         (channel >= 100 && channel <= 144 && channel % 4 == 0) ||
         (channel >= 149 && channel <= 165 && (channel - 149) % 4 == 0)))
        return 5000 + channel * 5;
    return 0;
}

static inline uint32_t NcmWifiVht80Center(uint32_t index)
{
    static const uint32_t centers[NcmWifiVht80CenterCount] = {5210, 5290, 5530, 5610, 5690, 5775};
    return index < NcmWifiVht80CenterCount ? centers[index] : 0;
}

static inline int NcmWifiVht80Primary(uint32_t primary, uint32_t center)
{
    uint32_t i;
    for (i = 0; i < NcmWifiVht80CenterCount; ++i)
        if (center == NcmWifiVht80Center(i))
            return primary == center - 30 || primary == center - 10 ||
                   primary == center + 10 || primary == center + 30;
    return 0;
}

#endif
