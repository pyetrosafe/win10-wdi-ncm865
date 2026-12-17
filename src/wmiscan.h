#ifndef NCM_WMI_SCAN_H
#define NCM_WMI_SCAN_H
#include <stdint.h>
enum { NcmScanChannels = 11, NcmScanListWords = 82, NcmScanStartWords = 57 };
enum {
    NcmScanMaxChannels = 38,
    NcmScanListBatchChannels = 17,
    NcmScanListBatchWords = 5 + 7 * NcmScanListBatchChannels,
    NcmScanFullStartWords = 46 + NcmScanMaxChannels
};
typedef struct {
    uint32_t frequency;
    uint32_t power;
    uint32_t radar;
} NcmScanChannel;
enum { NcmScanStarted = 1, NcmScanCompleted = 2, NcmScanStartFailed = 0x40 };
enum { NcmWmiCurrentCountryCmd = 0x3a001, NcmWmiCurrentCountryWords = 3,
       NcmWmi11dStartCmd = 0x3a002, NcmWmi11dStopCmd = 0x3a003,
       NcmWmi11dStartWords = 4, NcmWmi11dStopWords = 2 };

int NcmWmiBuildCurrentCountry(uint32_t out[NcmWmiCurrentCountryWords],
                               uint32_t pdev, uint32_t country);
void NcmWmiBuild11dStart(uint32_t out[NcmWmi11dStartWords], uint32_t vdev);
void NcmWmiBuild11dStop(uint32_t out[NcmWmi11dStopWords], uint32_t vdev);
/* Reports an uppercase alpha-2 discovery result, or zero for other events. */
uint32_t NcmWmi11dCountry(const uint8_t *frame, uint32_t bytes, uint8_t endpoint);

typedef struct {
    uint32_t type;
    uint32_t reason;
    uint32_t frequency;
} NcmWmiScanEvent;

int NcmWmiParseScanEvent(const uint8_t *frame, uint32_t bytes, uint8_t endpoint,
                         uint32_t requester, uint32_t scanId, uint32_t vdev,
                         NcmWmiScanEvent *event);
int NcmWmiRegAllows(const uint8_t *frame, uint32_t bytes, uint32_t freq,
                    uint32_t *power);
int NcmWmiRegAllowsStaTx(const uint8_t *frame, uint32_t bytes, uint32_t freq,
                         uint32_t *power);
/* Returns only the two-letter regulatory domain or the firmware's world code. */
uint32_t NcmWmiRegDomain(const uint8_t *frame, uint32_t bytes);
int NcmWmiMatchesRegionalRules(const uint8_t *frame, uint32_t bytes, uint32_t country);
typedef enum {
    NcmVht80Unavailable, NcmVht80Candidate, NcmVht80Restricted
} NcmVht80Policy;
/* Classifies firmware rules and returns the power limit only for a candidate.
 * The caller still owns station and hardware policy. */
NcmVht80Policy NcmWmiVht80Policy(const uint8_t *frame, uint32_t bytes,
                                 uint32_t primary, uint32_t center, uint32_t *power,
                                 uint32_t *restrictionFlags);
int NcmWmiBuildScanList(uint32_t *out, uint32_t words, uint32_t pdev,
                        const uint32_t power[NcmScanChannels]);
int NcmWmiBuildPassiveScan(uint32_t *out, uint32_t words);
uint32_t NcmWmiSelectScanChannels(const uint8_t *rules, uint32_t bytes,
                                  NcmScanChannel channels[NcmScanMaxChannels]);
uint32_t NcmWmiBuildScanListBatch(uint32_t *out, uint32_t words, uint32_t pdev,
                                 const NcmScanChannel *channels, uint32_t count, int append);
uint32_t NcmWmiBuildRuntimeScan(uint32_t *out, uint32_t words,
                                const NcmScanChannel *channels, uint32_t count,
                                uint32_t timeMs);
#endif
