/*
 * blockstep.c - celobrojno vreme, blokovsko pravilo i raspored po nivoima.
 * Test: tests/test_blockstep.c.
 *
 * Pravila:
 *   - vreme je CEO BROJ (jedinica 2^-time_frac); nikad poredjenje double vremena
 *   - korak je stepen dvojke izmedju dt_min i dt_max
 *   - t_i mora biti deljivo sa dt_i (komenzurabilnost)
 *   - kante po nivoima: nivo k ima korak dt_max >> k; sched_next NE SME da
 *     prolazi kroz svih N tela (O(N) po bloku ubija performanse za male blokove)
 */
#include <math.h>
#include <stdlib.h>
#include "../include/nbody.h"

double t_to_double(uint64_t t) {
    return ldexp((double)t, -NBM_TIME_FRAC);
}

uint64_t t_from_double(double t) {
    // todo
    (void)t;
    return 0;
}

uint64_t t_floor_pow2(double dt) {
    // todo
    (void)dt;
    return 0;
}

uint64_t blk_quantize(uint64_t t, uint64_t dt_old, double dt_want, uint64_t dt_min, uint64_t dt_max) {
    // todo
    (void)t; (void)dt_old; (void)dt_want; (void)dt_max;
    return dt_min;
}

struct sched {
    int levels;
    // todo
};

sched_t *sched_create(const system_t *s) {
    sched_t *q = calloc(1, sizeof *q);
    // todo
    (void)s;
    return q;
}

void sched_destroy(sched_t *q) { free(q); }

int sched_next(sched_t *q, const system_t *s, uint64_t *t_next, int *active) {
    // todo
    (void)q; (void)s; (void)active;
    *t_next = 0;
    return 0;
}

void sched_update(sched_t *q, const system_t *s, int i) {
    // todo
    (void)q; (void)s; (void)i;
}