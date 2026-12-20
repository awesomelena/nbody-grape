#include <math.h>
#include <assert.h>
#include "../include/nbody.h"

void hermite_predict(const body_t *b, uint64_t t_now, double xp[3], double vp[3]) {
    assert(t_now >= b->t);
    double dt = t_to_double(t_now - b->t);
    for (int k = 0; k < 3; k++) {
        xp[k] = b->x[k] + dt * (b->v[k] + dt * (0.5 * b->a[k] + dt * (b->jk[k] / 6.0)));
        vp[k] = b->v[k] + dt * (b->a[k] + dt * (0.5 * b->jk[k]));
    }
}

void hermite_correct(body_t *b, uint64_t t_new, const double xp[3], const double vp[3], const double a1[3], const double j1[3], double a2_end[3], double a3[3]) {
    double dt  = t_to_double(t_new - b->t);
    double dt2 = dt * dt;
    double dt3 = dt2 * dt;
    double dt4 = dt3 * dt;
    double dt5 = dt4 * dt;

    for (int k = 0; k < 3; k++) {
        double a0 = b->a[k];
        double j0 = b->jk[k];
        double da = a0 - a1[k];

        double c2 = (-6.0 * da - dt * (4.0 * j0 + 2.0 * j1[k])) / dt2;
        double c3 = (12.0 * da + 6.0 * dt * (j0 + j1[k])) / dt3;

        b->x[k]  = xp[k] + (dt4 / 24.0) * c2 + (dt5 / 120.0) * c3;
        b->v[k]  = vp[k] + (dt3 / 6.0) * c2 + (dt4 / 24.0) * c3;
        b->a[k]  = a1[k];
        b->jk[k] = j1[k];

        if (a2_end) a2_end[k] = c2 + dt * c3;
        if (a3)     a3[k]     = c3;
    }

    b->t = t_new;
}

double aarseth_dt(const double a[3], const double jk[3], const double a2[3], const double a3[3], double eta) {
    double a_norm  = sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    double j2      = jk[0] * jk[0] + jk[1] * jk[1] + jk[2] * jk[2];
    double j_norm  = sqrt(j2);
    double a2_sq   = a2[0] * a2[0] + a2[1] * a2[1] + a2[2] * a2[2];
    double a2_norm = sqrt(a2_sq);
    double a3_norm = sqrt(a3[0] * a3[0] + a3[1] * a3[1] + a3[2] * a3[2]);

    double num = a_norm * a2_norm + j2;
    double den = j_norm * a3_norm + a2_sq;
    if (den <= 0.0) return 1e30;

    return sqrt(eta * num / den);
}

double initial_dt(const double a[3], const double jk[3], double eta_s) {
    double a2 = a[0] * a[0] + a[1] * a[1] + a[2] * a[2];
    double j2 = jk[0] * jk[0] + jk[1] * jk[1] + jk[2] * jk[2];
    if (j2 == 0.0) return 1e30;
    return eta_s * sqrt(a2) / sqrt(j2);
}