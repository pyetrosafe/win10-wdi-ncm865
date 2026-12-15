#ifndef NCM_WMI_SCAN_H
#define NCM_WMI_SCAN_H
#include <stdint.h>
enum { NcmScanChannels = 11, NcmScanListWords = 82, NcmScanStartWords = 57 };
int NcmWmiRegAllows(const uint8_t *frame, uint32_t bytes, uint32_t freq,
                    uint32_t *power);
int NcmWmiRegAllowsStaTx(const uint8_t *frame, uint32_t bytes, uint32_t freq,
                         uint32_t *power);
int NcmWmiBuildScanList(uint32_t *out, uint32_t words, uint32_t pdev,
                        const uint32_t power[NcmScanChannels]);
int NcmWmiBuildPassiveScan(uint32_t *out, uint32_t words);
#endif
