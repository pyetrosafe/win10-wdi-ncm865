// Standalone user-mode test: link bhi.c and this file using WDK km headers.
#include "bhi.h"

struct NcmBootDma { ULONGLONG address; };
ULONGLONG NcmBootDmaSblAddress(const NcmBootDma *dma) { return dma->address; }

typedef struct {
    ULONG step, failAt, stopAt, terminal, environment, waits;
    ULONGLONG now;
    BOOLEAN bad;
    NcmBhiOwnership ownership;
} Simulation;

static NTSTATUS Access(Simulation *s, ULONG offset, BOOLEAN write, ULONG value)
{
    static const ULONG offsets[] = {0x28, 0x2c, 0xc, 8, 0x10, 0x18, 0x18, 0x2c};
    static const BOOLEAN writes[] = {FALSE, TRUE, TRUE, TRUE, TRUE, FALSE, TRUE, FALSE};
    static const ULONG values[] = {0, 0, 0x12345678, 0x9abc0000, 0x40000, 0, 6, 0};
    ULONG i = s->step < 7 ? s->step : 7;
    if (offset != offsets[i] || write != writes[i] || (write && value != values[i]) ||
        s->ownership != (i >= 6 ? NcmBhiPublished : NcmBhiHostOwned))
        s->bad = TRUE;
    return ++s->step == s->failAt ? STATUS_UNSUCCESSFUL : STATUS_SUCCESS;
}

static NTSTATUS SimRead(void *ctx, ULONG offset, ULONG *value)
{
    Simulation *s = ctx;
    NTSTATUS status = Access(s, offset, FALSE, 0);
    *value = offset == 0x28 ? s->environment : 0;
    if (offset == 0x18)
        *value = 5;
    if (offset == 0x2c)
        *value = s->waits ? s->terminal : 0x123;
    return status;
}

static NTSTATUS SimWrite(void *ctx, ULONG offset, ULONG value)
{
    return Access(ctx, offset, TRUE, value);
}

static ULONGLONG SimTime(void *ctx) { return ((Simulation *)ctx)->now; }
static void SimWait(void *ctx, ULONG ms)
{
    Simulation *s = ctx;
    s->now += ms;
    ++s->waits;
}
static BOOLEAN SimStop(void *ctx)
{
    Simulation *s = ctx;
    return s->stopAt && s->step + 1 == s->stopAt;
}

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)
int main(void)
{
    PCI_COMMON_CONFIG pci = {0};
    NcmBootDma dma = {0x123456789abc0000ULL};
    Simulation initial = {0}, s;
    NcmBhiIo io = {&s, SimRead, SimWrite, SimTime, SimWait, SimStop};
    ULONG i;
#define RUN() NcmBhiTransferSbl(&pci, &dma, &io, &s.ownership)
    pci.VendorID = 0x17cb;
    pci.DeviceID = 0x1107;
    pci.u.type0.SubVendorID = 0x105b;
    pci.u.type0.SubSystemID = 0xe0f7;
    initial.now = 5;
    initial.terminal = 0x80000122;
    s = initial;
    CHECK(RUN() == STATUS_NOT_SUPPORTED && !s.step);
    pci.RevisionID = 1;
    s.environment = 1;
    CHECK(RUN() == STATUS_INVALID_DEVICE_STATE && s.step == 1 && !s.bad);
    s = initial;
    CHECK(RUN() == STATUS_SUCCESS && s.step == 9 && !s.bad && s.waits == 1);
    CHECK(s.ownership == NcmBhiSblComplete);
    CHECK(RUN() == STATUS_INVALID_DEVICE_STATE && s.step == 9);
    for (i = 1; i <= 9; ++i) {
        s = initial;
        s.failAt = i;
        CHECK(RUN() == STATUS_UNSUCCESSFUL && s.step == i && !s.bad);
        CHECK(s.ownership == (i >= 7 ? NcmBhiPublished : NcmBhiHostOwned));
        s = initial;
        s.stopAt = i;
        CHECK(RUN() == STATUS_CANCELLED && s.step + 1 == i && !s.bad);
        CHECK(s.ownership == (i > 7 ? NcmBhiPublished : NcmBhiHostOwned));
    }
    for (i = 1; i <= 3; i += 2) {
        s = initial;
        s.terminal = i << 30;
        CHECK(RUN() == STATUS_IO_DEVICE_ERROR && !s.bad && s.step == 9);
        CHECK(s.ownership == NcmBhiPublished);
    }
    s = initial;
    s.terminal = MAXULONG;
    CHECK(RUN() == STATUS_DEVICE_NOT_CONNECTED && s.ownership == NcmBhiPublished);
    s = initial;
    s.terminal = 0;
    CHECK(RUN() == STATUS_IO_TIMEOUT && !s.bad && s.waits == 15500);
    CHECK(s.ownership == NcmBhiPublished);
    CHECK(RUN() == STATUS_INVALID_DEVICE_STATE && s.step == 15508);
    return 0;
}
