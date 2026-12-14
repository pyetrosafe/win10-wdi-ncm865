#ifndef NCM_MGMT_TX_STATE_H
#define NCM_MGMT_TX_STATE_H
#include <stdint.h>
enum { NcmMgmtTxSlots = 8 };
typedef struct {
    uint32_t descriptor;
    uint8_t state; /* 0 free, 1 host-owned, 2 published */
} NcmMgmtTxSlot;
typedef struct {
    NcmMgmtTxSlot slots[NcmMgmtTxSlots];
    uint32_t nextDescriptor;
} NcmMgmtTxState;
/* All operations require external serialization. A published slot's buffer
 * must remain allocated until matching completion or confirmed reset. */
void NcmMgmtTxInitialize(NcmMgmtTxState *state);
int NcmMgmtTxReserve(NcmMgmtTxState *state, uint32_t *slot, uint32_t *descriptor);
int NcmMgmtTxPublish(NcmMgmtTxState *state, uint32_t slot, uint32_t descriptor);
int NcmMgmtTxCancelUnpublished(NcmMgmtTxState *state, uint32_t slot, uint32_t descriptor);
int NcmMgmtTxComplete(NcmMgmtTxState *state, uint32_t descriptor, uint32_t *slot);
/* Pass exactly 1 after confirming reset, not a raw status code. Return 0 only
 * then, when all slots can be released; other values retain ownership. */
int NcmMgmtTxReset(NcmMgmtTxState *state, int resetConfirmed);
#endif
