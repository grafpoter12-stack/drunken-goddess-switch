#ifndef DGS_RNG_H
#define DGS_RNG_H

#include <stdint.h>

typedef struct {
    uint32_t state;
} DgsRng;

void dgs_rng_seed(DgsRng *rng, uint32_t seed);
uint32_t dgs_rng_next(DgsRng *rng);
int dgs_rng_range(DgsRng *rng, int lo, int hi_inclusive);

#endif
