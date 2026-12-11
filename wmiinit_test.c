#include "wmiinit.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    uint32_t words[NcmWmiInitWords];
    assert(NcmWmiBuildInit(words, NcmWmiInitWords, 2, 0, 1) == 0);
    assert(words[0] == 0x004a001c && words[7] == 0);
    assert(words[8] == 0x004b0120 && words[9] == 4);
    assert(words[16] == 3 && words[17] == 3);
    assert(words[52] == 0x20 && words[76] == 0x200);
    assert(words[77] == 0x10 && words[81] == 0x00120000);
    assert(NcmWmiBuildInit(words, NcmWmiInitWords - 1, 2, 0, 0) != 0);
    assert(NcmWmiBuildInit(words, NcmWmiInitWords, 2, 1, 0) != 0);
    assert(NcmWmiBuildInit(words, NcmWmiInitWords, 0, 0, 0) != 0);
    assert(NcmWmiBuildInit(words, NcmWmiInitWords, 9, 0, 0) != 0);
    puts("WMI init serialization tests passed");
    return 0;
}
