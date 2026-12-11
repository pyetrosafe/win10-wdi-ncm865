#ifndef NCM_CE_PLAN_H
#define NCM_CE_PLAN_H

#include <stdint.h>

/* Pure register planning; this interface never allocates DMA or touches MMIO. */
typedef enum {
    NcmCeSource,
    NcmCeReceiveBuffer,
    NcmCeReceiveStatus
} NcmCeRingKind;

typedef struct {
    uint32_t bank;
    uint32_t r0;
    uint32_t r2;
    uint32_t ringId;
    uint32_t entryDwords;
    uint32_t ringDwords;
    uint32_t baseLow;
    uint32_t baseHighSize;
    uint32_t remotePointerLow;
    uint32_t remotePointerHigh;
    uint32_t idRegister;
    uint32_t miscRegister;
} NcmCeRingPlan;

/* 0 indicates success. Addresses are device DMA addresses, not CPU pointers. */
int NcmCePlanRing(NcmCeRingPlan *plan, NcmCeRingKind kind, uint32_t ce,
                  uint32_t entries, uint64_t ringDma, uint64_t remoteDma);
int NcmCeEncodeReceive(uint32_t descriptor[2], uint64_t bufferDma);

#endif
