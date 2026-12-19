#include <math.h>
#include <stdlib.h>
#include "nbody.h"
#include "nbm_formats.h"

double t_to_double(uint64_t t) {
    return ldexp((double)t, -NBM_TIME_FRAC);
}

uint64_t t_from_double_floor_pow2(double dt) {
    // todo
    (void)dt;
    return 0;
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

void sched_update(sched_t *q, system_t *s, int i, double dt_wanted) {
    // todo
    (void)q; (void)s; (void)i; (void)dt_wanted;
}
