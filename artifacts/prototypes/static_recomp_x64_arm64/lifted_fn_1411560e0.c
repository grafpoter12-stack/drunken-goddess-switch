/* Auto-lifted by tools/research/static_recomp_proto.py from RVA 0x11560e0 (SHA-256: e57032a4610c270507f623f9c4ffc425bbd4b436accd2c7b5d882927b52bbdff) */
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

/* MS x64 ABI: rcx = obj_ptr; compares *(uint32_t*)(obj_ptr + 0x24) == 0 -> stores 0x80000001u, returns ZF as uint8_t */
uint8_t lifted_fn_1411560e0(void *rcx) {
    _Atomic uint32_t *slot = (_Atomic uint32_t *)((uint8_t *)rcx + 0x24);
    uint32_t eax_expected = 0u;
    const uint32_t ecx_desired = 0x80000001u;
    bool zf = atomic_compare_exchange_strong_explicit(
        slot, &eax_expected, ecx_desired, memory_order_seq_cst, memory_order_seq_cst
    );
    return zf ? 1u : 0u;
}
