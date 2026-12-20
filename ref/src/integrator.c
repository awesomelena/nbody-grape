#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "../include/nbody.h"
#include "../include/external.h"

static int compute_forces(integ_t *it, uint64_t t, int n) {
    if (it->be->force(it->be, it->s, t, it->active,
                      it->xi, it->vi, n, it->out) != 0)
        return -1;

    if (it->ext) {
        double td = t_to_double(t);
        for (int a = 0; a < n; a++) {
            double ae[3], je[3];
            ext_accel_jerk(it->ext, it->xi[a], it->vi[a], td, ae, je);
            for (int k = 0; k < 3; k++) {
                it->out[a].a[k]  += ae[k];
                it->out[a].jk[k] += je[k];
            }
        }
    }

    return 0;
}

int integ_init(integ_t *it, system_t *s, backend_t *be, const struct ext *ext) {
    memset(it, 0, sizeof *it);
    it->s = s;
    it->be = be;
    it->ext = ext;

    int n = s->n;
    if (n > 0) {
        it->active = calloc((size_t)n, sizeof *it->active);
        it->xi     = calloc((size_t)n, sizeof *it->xi);
        it->vi     = calloc((size_t)n, sizeof *it->vi);
        it->out    = calloc((size_t)n, sizeof *it->out);
        if (!it->active || !it->xi || !it->vi || !it->out) {
            free(it->active);
            free(it->xi);
            free(it->vi);
            free(it->out);
            memset(it, 0, sizeof *it);
            return -1;
        }
    }

    for (int i = 0; i < n; i++) {
        s->b[i].t = s->t_now;
        it->active[i] = i;
        for (int k = 0; k < 3; k++) {
            it->xi[i][k] = s->b[i].x[k];
            it->vi[i][k] = s->b[i].v[k];
        }
    }

    if (be->init && be->init(be, s) != 0) {
        free(it->active);
        free(it->xi);
        free(it->vi);
        free(it->out);
        memset(it, 0, sizeof *it);
        return -1;
    }

    if (be->load_j && be->load_j(be, s, it->active, n) != 0) {
        integ_free(it);
        return -1;
    }

    if (compute_forces(it, s->t_now, n) != 0) {
        integ_free(it);
        return -1;
    }

    for (int i = 0; i < n; i++) {
        for (int k = 0; k < 3; k++) {
            s->b[i].a[k]  = it->out[i].a[k];
            s->b[i].jk[k] = it->out[i].jk[k];
        }
        s->b[i].phi = it->out[i].phi;
        s->b[i].nn  = it->out[i].nn;

        double dt_want = initial_dt(s->b[i].a, s->b[i].jk, s->eta_s);
        s->b[i].dt = blk_quantize(s->t_now, 0, dt_want, s->dt_min, s->dt_max);
    }

    if (be->load_j && be->load_j(be, s, it->active, n) != 0) {
        integ_free(it);
        return -1;
    }

    it->q = sched_create(s);
    if (!it->q) {
        integ_free(it);
        return -1;
    }

    return 0;
}

int integ_block(integ_t *it) {
    system_t *s = it->s;
    backend_t *be = it->be;
    uint64_t tn = 0;

    int n = sched_next(it->q, s, &tn, it->active);
    if (n <= 0) return 0;

    for (int a = 0; a < n; a++) {
        int i = it->active[a];
        hermite_predict(&s->b[i], tn, it->xi[a], it->vi[a]);
    }

    if (compute_forces(it, tn, n) != 0)
        return -1;

    double dt_min_d = t_to_double(s->dt_min);
    for (int a = 0; a < n; a++) {
        int i = it->active[a];
        body_t *b = &s->b[i];
        double a2_end[3], a3[3];

        hermite_correct(b, tn, it->xi[a], it->vi[a],
                        it->out[a].a, it->out[a].jk, a2_end, a3);
        b->phi = it->out[a].phi;
        b->nn  = it->out[a].nn;

        double want = aarseth_dt(b->a, b->jk, a2_end, a3, s->eta);
        if (want < dt_min_d)
            it->n_dtmin++;

        b->dt = blk_quantize(tn, b->dt, want, s->dt_min, s->dt_max);
    }

    s->t_now = tn;

    for (int a = 0; a < n; a++) {
        sched_update(it->q, s, it->active[a]);
    }

    if (be->load_j)
        be->load_j(be, s, it->active, n);

    it->n_blocks++;
    it->n_force += n;
    return n;
}

int integ_run(integ_t *it, uint64_t t_end) {
    int blocks = 0;

    for (;;) {
        uint64_t tn = 0;
        int n = sched_next(it->q, it->s, &tn, it->active);
        if (n <= 0 || tn > t_end)
            break;
        if (integ_block(it) < 0)
            return -1;
        blocks++;
    }

    return blocks;
}

void integ_shared_step(integ_t *it, uint64_t dt) {
    system_t *s = it->s;
    int n = s->n;
    uint64_t tn = s->t_now + dt;

    if (n <= 0) {
        s->t_now = tn;
        return;
    }

    for (int i = 0; i < n; i++) {
        hermite_predict(&s->b[i], tn, it->xi[i], it->vi[i]);
        it->active[i] = i;
    }

    if (compute_forces(it, tn, n) != 0) {
        fprintf(stderr, "integ_shared_step: force computation failed\n");
        abort();
    }

    for (int i = 0; i < n; i++) {
        double a2_end[3], a3[3];
        hermite_correct(&s->b[i], tn, it->xi[i], it->vi[i],
                        it->out[i].a, it->out[i].jk, a2_end, a3);
        s->b[i].phi = it->out[i].phi;
        s->b[i].nn  = it->out[i].nn;
    }

    if (it->be->load_j)
        it->be->load_j(it->be, s, it->active, n);

    s->t_now = tn;
}

void integ_free(integ_t *it) {
    if (it->q) sched_destroy(it->q);
    if (it->be && it->be->fini) it->be->fini(it->be);
    free(it->active); free(it->xi); free(it->vi); free(it->out);
    memset(it, 0, sizeof *it);
}