#include <assert.h>
#include <math.h>
#include <stdlib.h>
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
    uint64_t dt_max;
    int *head;
    int *next;
    int *prev;
    int *lvl;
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

static void list_add(sched_t *q, int k, int i) {
    q->prev[i] = -1;
    q->next[i] = q->head[k];
    if (q->head[k] != -1) q->prev[q->head[k]] = i;
    q->head[k] = i;
    q->lvl[i] = k;
}

static void list_remove(sched_t *q, int i) {
    int k = q->lvl[i];
    if (q->prev[i] != -1) q->next[q->prev[i]] = q->next[i];
    else                  q->head[k] = q->next[i];
    if (q->next[i] != -1) q->prev[q->next[i]] = q->prev[i];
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
    q->dt_max = s->dt_max;

    q->head = malloc((size_t)levels * sizeof *q->head);
    q->next = malloc((size_t)s->n * sizeof *q->next);
    q->prev = malloc((size_t)s->n * sizeof *q->prev);
    q->lvl  = malloc((size_t)s->n * sizeof *q->lvl);
    if (!q->head || !q->next || !q->prev || !q->lvl) {
        sched_destroy(q);
        return NULL;
    }

    for (int k = 0; k < levels; k++)
        q->head[k] = -1;

    for (int i = 0; i < s->n; i++)
        list_add(q, dt_to_level(q, s->b[i].dt), i);

    return q;
}

void sched_destroy(sched_t *q) {
    if (!q) return;
    free(q->head);
    free(q->next);
    free(q->prev);
    free(q->lvl);
    free(q);
}

int sched_next(sched_t *q, const system_t *s, uint64_t *t_next, int *active) {
    uint64_t best = UINT64_MAX;
    for (int k = 0; k < q->levels; k++) {
        if (q->head[k] == -1) continue;
        uint64_t end = next_multiple(s->t_now, q->dt_max >> k);
        if (end < best) best = end;
    }
    if (best == UINT64_MAX) {
        *t_next = s->t_now;
        return 0;
    }

    int count = 0;
    for (int k = 0; k < q->levels; k++) {
        if (q->head[k] == -1) continue;
        if (next_multiple(s->t_now, q->dt_max >> k) != best) continue;
        for (int i = q->head[k]; i != -1; i = q->next[i])
            active[count++] = i;
    }
    *t_next = best;
    return count;
}

void sched_update(sched_t *q, const system_t *s, int i) {
    int new_lvl = dt_to_level(q, s->b[i].dt);
    if (q->lvl[i] == new_lvl) return;
    list_remove(q, i);
    list_add(q, new_lvl, i);
}