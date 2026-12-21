#include "rng.h"

void dgs_rng_seed(DgsRng *rng, uint32_t seed) {
    rng->state = seed ? seed : 0xA5A5F00Du;
}

uint32_t dgs_rng_next(DgsRng *rng) {
    uint32_t x = rng->state ? rng->state : 0xA5A5F00Du;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng->state = x;
    return x;
}

int dgs_rng_range(DgsRng *rng, int lo, int hi_inclusive) {
    if (hi_inclusive <= lo) return lo;
    uint32_t span = (uint32_t)(hi_inclusive - lo + 1);
    return lo + (int)(dgs_rng_next(rng) % span);
}
