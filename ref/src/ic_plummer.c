#include <math.h>
#include <stdlib.h>
#include "../include/nbody.h"

static uint64_t rs[4];

static uint64_t splitmix64(uint64_t *x)
{
    uint64_t z = (*x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static inline uint64_t rotl(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }

void rng_seed(uint64_t seed) {
    for (int i = 0; i < 4; i++) rs[i] = splitmix64(&seed);
}

static uint64_t xoshiro256ss(void) {
    uint64_t r = rotl(rs[1] * 5, 7) * 9, t = rs[1] << 17;
    rs[2] ^= rs[0]; rs[3] ^= rs[1]; rs[1] ^= rs[2]; rs[0] ^= rs[3];
    rs[2] ^= t; rs[3] = rotl(rs[3], 45);
    return r;
}

double rng_uniform(void) {
    return (double)(xoshiro256ss() >> 11) * 0x1.0p-53;
}

void ic_plummer(system_t *s, int n, uint64_t seed)
{
    rng_seed(seed);
    s->n = n;
    s->b = calloc((size_t)n, sizeof *s->b);
    // todo
}
