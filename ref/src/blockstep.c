#include <math.h>
#include <stdlib.h>
#include <assert.h>
#include "../include/nbody.h"

double t_to_double(uint64_t t) {
    return ldexp((double)t, -NBM_TIME_FRAC);
}

uint64_t t_from_double(double t) {
    if (!(t > 0.0)) return 0;
    return (uint64_t)llround(ldexp(t, NBM_TIME_FRAC));
}

uint64_t t_floor_pow2(double dt) {
    double u = ldexp(dt, NBM_TIME_FRAC);
    if (!(u >= 1.0)) return 0;
    if (u >= 0x1p63) return UINT64_C(1) << 63;
    int e;
    frexp(u, &e);
    return UINT64_C(1) << (e - 1);
}

uint64_t blk_quantize(uint64_t t, uint64_t dt_old, double dt_want, uint64_t dt_min, uint64_t dt_max) {
    uint64_t d = t_floor_pow2(dt_want);

    if (d < dt_min) d = dt_min;
    if (d > dt_max) d = dt_max;

    if (dt_old == 0) return d;
    if (d <= dt_old) return d;

    uint64_t d2 = 2 * dt_old;
    if (t % d2 == 0) return d2;
    return dt_old;
}

struct sched {
    int levels;
    int n;
    uint64_t dt_max;
    int **bucket;
    int *len;
    int *lvl;
    int *pos;
};

static uint64_t next_multiple(uint64_t t, uint64_t step) {
    return (t & ~(step - 1)) + step;
}

static int dt_to_level(const sched_t *q, uint64_t dt) {
    int k = 0;
    uint64_t step = q->dt_max;
    while (step > dt && k < q->levels - 1) {
        step >>= 1;
        k++;
    }
    assert((q->dt_max >> k) == dt);
    return k;
}

static void bucket_add(sched_t *q, int k, int i) {
    int pos = q->len[k]++;
    q->bucket[k][pos] = i;
    q->lvl[i] = k;
    q->pos[i] = pos;
}

static void bucket_remove(sched_t *q, int i) {
    int k = q->lvl[i];
    int pos = q->pos[i];
    int last_body = q->bucket[k][--q->len[k]];

    q->bucket[k][pos] = last_body;
    q->pos[last_body] = pos;
}

sched_t *sched_create(const system_t *s) {
    if (!s || s->n < 1 || s->dt_min == 0 || s->dt_max < s->dt_min)
        return NULL;

    sched_t *q = calloc(1, sizeof *q);
    if (!q) return NULL;

    int levels = 1;
    for (uint64_t d = s->dt_max; d > s->dt_min; d >>= 1)
        levels++;

    q->levels = levels;
    q->n = s->n;
    q->dt_max = s->dt_max;

    q->bucket = calloc((size_t)levels, sizeof *q->bucket);
    q->len    = calloc((size_t)levels, sizeof *q->len);
    q->lvl    = malloc((size_t)q->n * sizeof *q->lvl);
    q->pos    = malloc((size_t)q->n * sizeof *q->pos);
    if (!q->bucket || !q->len || !q->lvl || !q->pos) {
        sched_destroy(q);
        return NULL;
    }

    for (int k = 0; k < levels; k++) {
        q->bucket[k] = malloc((size_t)q->n * sizeof *q->bucket[k]);
        if (!q->bucket[k]) {
            sched_destroy(q);
            return NULL;
        }
    }

    for (int i = 0; i < q->n; i++)
        bucket_add(q, dt_to_level(q, s->b[i].dt), i);

    return q;
}

void sched_destroy(sched_t *q) {
    if (!q) return;
    if (q->bucket) {
        for (int k = 0; k < q->levels; k++)
            free(q->bucket[k]);
        free(q->bucket);
    }
    free(q->len);
    free(q->lvl);
    free(q->pos);
    free(q);
}

int sched_next(sched_t *q, const system_t *s, uint64_t *t_next, int *active) {
    uint64_t best = UINT64_MAX;
    for (int k = 0; k < q->levels; k++) {
        if (q->len[k] == 0) continue;
        uint64_t end = next_multiple(s->t_now, q->dt_max >> k);
        if (end < best) best = end;
    }
    if (best == UINT64_MAX) {
        *t_next = s->t_now;
        return 0;
    }

    int count = 0;
    for (int k = 0; k < q->levels; k++) {
        if (q->len[k] == 0) continue;
        if (next_multiple(s->t_now, q->dt_max >> k) != best) continue;
        for (int j = 0; j < q->len[k]; j++)
            active[count++] = q->bucket[k][j];
    }
    *t_next = best;
    return count;
}

void sched_update(sched_t *q, const system_t *s, int i) {
    int new_lvl = dt_to_level(q, s->b[i].dt);
    if (q->lvl[i] == new_lvl) return;
    bucket_remove(q, i);
    bucket_add(q, new_lvl, i);
}