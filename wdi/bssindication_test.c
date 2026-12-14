#include "bssindication.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned calls;
static NDIS_PORT_NUMBER expectedPort;
static uint16_t expectedWdiPort;
static uint8_t *expectedScratch;
void NdisMIndicateStatusEx(NDIS_HANDLE adapter, NDIS_STATUS_INDICATION *ind)
{
    const uint8_t *p = ind->StatusBuffer;
    assert(adapter == (void *)1 && ind->SourceHandle == adapter);
    assert(ind->Header.Type == NDIS_OBJECT_TYPE_STATUS_INDICATION);
    assert(ind->Header.Revision == NDIS_STATUS_INDICATION_REVISION_1);
    assert(ind->Header.Size == NDIS_SIZEOF_STATUS_INDICATION_REVISION_1);
    assert(ind->PortNumber == expectedPort);
    assert(ind->StatusCode == NDIS_STATUS_WDI_INDICATION_BSS_ENTRY_LIST);
    assert(!ind->Flags && !ind->DestinationHandle && !ind->RequestId);
    assert(p == expectedScratch && ind->StatusBufferSize == 98);
    assert(p[0] == (uint8_t)expectedWdiPort && p[1] == (expectedWdiPort >> 8));
    assert(p[8] == 0 && p[16] == 8 && p[18] == 78);
    ++calls;
}
static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}
int main(void)
{
    uint8_t frame[128] = {0}, scratch[128] = {0};
    uint8_t *rx = frame + 16, *mpdu = frame + 88;
    NcmWdiBssSink sink = {0};
    put32(frame, (120u << 16) | 2);
    put32(frame + 8, 0x7001); put32(frame + 12, 0x002c0044);
    put32(rx, 1); put32(rx + 16, 40); put32(rx + 44, (uint32_t)-63);
    put32(rx + 64, 2412); put32(frame + 84, 0x00110028);
    mpdu[0] = 0x80; mpdu[16] = 2; mpdu[21] = 1;
    mpdu[32] = 100; mpdu[36] = 0; mpdu[37] = 2;
    mpdu[38] = 'a'; mpdu[39] = 'b';
    expectedPort = 9; expectedWdiPort = 7; expectedScratch = scratch;
    assert(NcmIndicateWmiBss((void *)1, 9, 7, frame, sizeof(frame),
                             70, scratch, sizeof(scratch)) == NDIS_STATUS_SUCCESS);
    assert(calls == 1);
    assert(NcmIndicateWmiBss((void *)1, 9, 0xffff, frame, sizeof(frame),
                             70, scratch, sizeof(scratch)) != NDIS_STATUS_SUCCESS);
    assert(NcmIndicateWmiBss((void *)1, 9, 7, frame, sizeof(frame),
                             70, scratch, 97) != NDIS_STATUS_SUCCESS);
    mpdu[37] = 3;
    assert(NcmIndicateWmiBss((void *)1, 9, 7, frame, sizeof(frame),
                              70, scratch, sizeof(scratch)) != NDIS_STATUS_SUCCESS);
    assert(calls == 1);
    mpdu[37] = 2;
    sink.adapter = (void *)1;
    sink.ndisPort = 9;
    sink.wdiPort = 7;
    sink.scratch = scratch;
    sink.scratchBytes = sizeof(scratch);
    NcmWdiIndicateBeaconSink(&sink, frame, sizeof(frame));
    assert(calls == 2 && sink.indicated == 1 && sink.lastStatus == NDIS_STATUS_SUCCESS);
    mpdu[37] = 3;
    NcmWdiIndicateBeaconSink(&sink, frame, sizeof(frame));
    assert(calls == 2 && sink.indicated == 1 && sink.lastStatus == NDIS_STATUS_INVALID_DATA);
    puts("WDI BSS NDIS indication mock tests passed");
    return 0;
}
