#include "rddmassert.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    const char text[] = "prefix Asserted in:0x1234:0xABCDE, line#2137 suffix";
    const char bad[] = "Asserted in:0x100000000:0x2, line#1";
    NcmRddmAssert a = {0};
    assert(!NcmRddmFindAssert((const uint8_t *)text, sizeof(text), &a));
    assert(a.function == 0x1234 && a.caller == 0xabcde && a.line == 2137);
    assert(NcmRddmFindAssert((const uint8_t *)bad, sizeof(bad), &a) != 0);
    assert(NcmRddmFindAssert((const uint8_t *)text, 25, &a) != 0);
    assert(NcmRddmFindAssert(NULL, 0, &a) != 0);
    puts("RDDM numeric assertion extraction tests passed");
    return 0;
}
