#include <math.h>
#include <stdlib.h>
#include "../include/nbody.h"
#include "../include/external.h"

double diag_energy(const system_t *s, double *kin, double *pot) {
    double T = 0.0;
    double W = 0.0;
    double eps2 = s->eps2;

    for (int i = 0; i < s->n; i++) {
        const body_t *bi = &s->b[i];
        double vx = bi->v[0], vy = bi->v[1], vz = bi->v[2];
        T += 0.5 * bi->m * (vx * vx + vy * vy + vz * vz);

        double xi = bi->x[0], yi = bi->x[1], zi = bi->x[2];
        double mi = bi->m;
        for (int j = i + 1; j < s->n; j++) {
            const body_t *bj = &s->b[j];
            double dx = xi - bj->x[0];
            double dy = yi - bj->x[1];
            double dz = zi - bj->x[2];
            double r2 = dx * dx + dy * dy + dz * dz + eps2;
            W -= (mi * bj->m) / sqrt(r2);
        }
    }

    *kin = T;
    *pot = W;
    return T + W;
}

double diag_ext_energy(const system_t *s, const struct ext *e) {
    if (!e || !s || s->n <= 0) return 0.0;

    double t = t_to_double(s->t_now);
    double w_ext = 0.0;
    for (int i = 0; i < s->n; i++) {
        w_ext += s->b[i].m * ext_potential(e, s->b[i].x, t);
    }
    return w_ext;
}

typedef struct {
    double r2;
    double m;
} rm_t;

static int cmp_rm(const void *pa, const void *pb)
{
    const rm_t *a = (const rm_t *)pa;
    const rm_t *b = (const rm_t *)pb;
    if (a->r2 < b->r2) return -1;
    if (a->r2 > b->r2) return 1;
    return 0;
}

void diag_lagrangian(const system_t *s, const double *fracs, int nf, double *radii) {
    if (!radii || nf <= 0) return;
    if (!s || !fracs || s->n <= 0) {
        for (int k = 0; k < nf; k++) radii[k] = 0.0;
        return;
    }

    int n = s->n;
    double mtot = 0.0;
    double cm[3] = {0.0, 0.0, 0.0};
    for (int i = 0; i < n; i++) {
        double m = s->b[i].m;
        mtot += m;
        for (int k = 0; k < 3; k++) cm[k] += m * s->b[i].x[k];
    }
    if (mtot <= 0.0) {
        for (int k = 0; k < nf; k++) radii[k] = 0.0;
        return;
    }
    for (int k = 0; k < 3; k++) cm[k] /= mtot;

    rm_t *rm = malloc((size_t)n * sizeof *rm);
    if (!rm) {
        for (int k = 0; k < nf; k++) radii[k] = 0.0;
        return;
    }

    for (int i = 0; i < n; i++) {
        double dx = s->b[i].x[0] - cm[0];
        double dy = s->b[i].x[1] - cm[1];
        double dz = s->b[i].x[2] - cm[2];
        rm[i].r2 = dx * dx + dy * dy + dz * dz;
        rm[i].m  = s->b[i].m;
    }

    qsort(rm, (size_t)n, sizeof *rm, cmp_rm);

    double acc = 0.0;
    for (int i = 0; i < n; i++) {
        acc += rm[i].m;
        rm[i].m = acc;
    }

    for (int k = 0; k < nf; k++) {
        double target = fracs[k] * mtot;
        if (target <= 0.0) {
            radii[k] = 0.0;
            continue;
        }
        int lo = 0, hi = n - 1;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (rm[mid].m >= target) hi = mid;
            else lo = mid + 1;
        }
        radii[k] = sqrt(rm[lo].r2);
    }

    free(rm);
}

double diag_core_radius(const system_t *s, double center[3]) {
    enum { K_NN = 6 };
    const double pi = 3.14159265358979323846;
    center[0] = center[1] = center[2] = 0.0;
    if (!s || s->n <= K_NN) return 0.0;

    int n = s->n;
    double *rho = malloc((size_t)n * sizeof *rho);
    if (!rho) return 0.0;

    double rho_max = 0.0;
    for (int i = 0; i < n; i++) {
        double xi = s->b[i].x[0];
        double yi = s->b[i].x[1];
        double zi = s->b[i].x[2];

        double d2[K_NN];
        double mm[K_NN];
        int cnt = 0;

        for (int j = 0; j < n; j++) {
            if (j == i) continue;
            double dx = s->b[j].x[0] - xi;
            double dy = s->b[j].x[1] - yi;
            double dz = s->b[j].x[2] - zi;
            double r2 = dx * dx + dy * dy + dz * dz;

            if (cnt == K_NN && r2 >= d2[K_NN - 1]) continue;

            int pos = (cnt < K_NN) ? cnt++ : (K_NN - 1);
            while (pos > 0 && r2 < d2[pos - 1]) {
                d2[pos] = d2[pos - 1];
                mm[pos] = mm[pos - 1];
                pos--;
            }
            d2[pos] = r2;
            mm[pos] = s->b[j].m;
        }

        if (d2[K_NN - 1] > 0.0) {
            double m5 = 0.0;
            for (int l = 0; l < K_NN - 1; l++) m5 += mm[l];
            double r6 = sqrt(d2[K_NN - 1]);
            double vol = (4.0 / 3.0) * pi * r6 * r6 * r6;
            rho[i] = m5 / vol;
            if (rho[i] > rho_max) rho_max = rho[i];
        } else {
            rho[i] = 0.0;
        }
    }

    if (rho_max <= 0.0) {
        free(rho);
        return 0.0;
    }

    double sum_w = 0.0;
    double cx = 0.0, cy = 0.0, cz = 0.0;
    for (int i = 0; i < n; i++) {
        double w = rho[i] / rho_max;
        sum_w += w;
        cx += w * s->b[i].x[0];
        cy += w * s->b[i].x[1];
        cz += w * s->b[i].x[2];
    }
    cx /= sum_w;
    cy /= sum_w;
    cz /= sum_w;
    center[0] = cx;
    center[1] = cy;
    center[2] = cz;

    double sum_w2 = 0.0;
    double num = 0.0;
    for (int i = 0; i < n; i++) {
        double w = rho[i] / rho_max;
        double w2 = w * w;
        double dx = s->b[i].x[0] - cx;
        double dy = s->b[i].x[1] - cy;
        double dz = s->b[i].x[2] - cz;
        sum_w2 += w2;
        num += w2 * (dx * dx + dy * dy + dz * dz);
    }

    free(rho);
    return (sum_w2 > 0.0) ? sqrt(num / sum_w2) : 0.0;
}