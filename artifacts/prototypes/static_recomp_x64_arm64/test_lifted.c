#include <assert.h>
#include <stdint.h>
#include <string.h>

uint8_t lifted_fn_1411560e0(void *rcx);

int main(void) {
    uint8_t buf[0x40];
    memset(buf, 0, sizeof(buf));
    /* Case 1: slot+0x24 == 0 -> ZF=1 -> returns 1, sets 0x80000001 */
    uint8_t r1 = lifted_fn_1411560e0(buf);
    uint32_t val = 0;
    memcpy(&val, buf + 0x24, sizeof(val));
    assert(r1 == 1);
    assert(val == 0x80000001u);

    /* Case 2: slot+0x24 already locked (0x80000001) -> ZF=0 -> returns 0, unchanged */
    uint8_t r2 = lifted_fn_1411560e0(buf);
    memcpy(&val, buf + 0x24, sizeof(val));
    assert(r2 == 0);
    assert(val == 0x80000001u);
    return 0;
}
