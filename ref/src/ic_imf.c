#include <math.h>
#include "../include/nbody.h"

double imf_kroupa_sample(double m_lo, double m_hi) {
    // todo
    (void)m_lo; (void)m_hi;
    return 0.0;
}

double ic_assign_imf(system_t *s, double m_lo, double m_hi) {
    // todo
    (void)s; (void)m_lo; (void)m_hi;
    return 0.0;
}

void ic_scale_standard(system_t *s) {
    if (!s || s->n < 2) return;
    int n = s->n;

    double mtot = 0.0;
    double cm[3] = {0.0, 0.0, 0.0};
    double cv[3] = {0.0, 0.0, 0.0};
    for (int i = 0; i < n; i++) {
        double m = s->b[i].m;
        mtot += m;
        for (int k = 0; k < 3; k++) {
            cm[k] += m * s->b[i].x[k];
            cv[k] += m * s->b[i].v[k];
        }
    }
    if (mtot <= 0.0) return;
    for (int k = 0; k < 3; k++) {
        cm[k] /= mtot;
        cv[k] /= mtot;
    }
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < 3; k++) {
            s->b[i].x[k] -= cm[k];
            s->b[i].v[k] -= cv[k];
        }
    }

    for (int iter = 0; iter < 32; iter++) {
        double T, W;
        diag_energy(s, &T, &W);
        if (T <= 0.0 || W >= 0.0) break;

        double absW = -W;
        double vfac = sqrt(0.5 * absW / T);
        for (int i = 0; i < n; i++) {
            for (int k = 0; k < 3; k++) {
                s->b[i].v[k] *= vfac;
            }
        }

        if (fabs(absW - 0.5) < 1e-13) break;

        double beta = 2.0 * absW;
        double inv_sqrt_beta = 1.0 / sqrt(beta);
        for (int i = 0; i < n; i++) {
            for (int k = 0; k < 3; k++) {
                s->b[i].x[k] *= beta;
                s->b[i].v[k] *= inv_sqrt_beta;
            }
        }
    }
}