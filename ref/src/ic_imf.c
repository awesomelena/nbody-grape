#include <math.h>
#include "../include/nbody.h"

double imf_kroupa_sample(double m_lo, double m_hi) {
    static const double seg_lo[3] = { 0.01, 0.08, 0.5 };
    static const double seg_hi[3] = { 0.08, 0.5,  INFINITY };
    static const double alpha[3]  = { 0.3,  1.3,  2.3 };
    static const double kcoef[3]  = { 1.0,  0.08, 0.04 };

    double w[3]  = { 0.0, 0.0, 0.0 };
    double ap[3] = { 0.0, 0.0, 0.0 };
    double bp[3] = { 0.0, 0.0, 0.0 };
    double wtot  = 0.0;

    for (int i = 0; i < 3; i++) {
        double a = (m_lo > seg_lo[i]) ? m_lo : seg_lo[i];
        double b = (m_hi < seg_hi[i]) ? m_hi : seg_hi[i];
        if (b <= a) continue;

        double p = 1.0 - alpha[i];
        ap[i] = pow(a, p);
        bp[i] = pow(b, p);
        w[i]  = kcoef[i] * (bp[i] - ap[i]) / p;
        wtot += w[i];
    }

    if (wtot <= 0.0) return 0.0;

    double u = rng_uniform() * wtot;
    int sel = -1;
    for (int i = 0; i < 3; i++) {
        if (w[i] <= 0.0) continue;
        sel = i;
        if (u < w[i]) break;
        u -= w[i];
    }

    double x = rng_uniform();
    double p = 1.0 - alpha[sel];
    return pow(ap[sel] + x * (bp[sel] - ap[sel]), 1.0 / p);
}

double ic_assign_imf(system_t *s, double m_lo, double m_hi) {
    if (!s || s->n <= 0) return 0.0;

    double sum = 0.0;
    for (int i = 0; i < s->n; i++) {
        double m = imf_kroupa_sample(m_lo, m_hi);
        s->b[i].m = m;
        sum += m;
    }

    if (sum <= 0.0) return 0.0;

    for (int i = 0; i < s->n; i++) {
        s->b[i].m /= sum;
    }

    return sum / (double)s->n;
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