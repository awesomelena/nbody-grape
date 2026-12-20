#include <math.h>
#include <string.h>
#include "../include/external.h"

static void radial_eval(const ext_comp_t *c, double r, double *phi, double *dphi, double *d2phi) {
    switch (c->kind) {
    case EXT_POINT: {
        double r2 = r * r;
        double r3 = r2 * r;
        *phi   = -c->M / r;
        *dphi  =  c->M / r2;
        *d2phi = -2.0 * c->M / r3;
        break;
    }
    case EXT_PLUMMER: {
        double s    = r * r + c->a * c->a;
        double sqs  = sqrt(s);
        double s32  = s * sqs;
        double s52  = s * s32;
        *phi   = -c->M / sqs;
        *dphi  =  c->M * r / s32;
        *d2phi =  c->M * (c->a * c->a - 2.0 * r * r) / s52;
        break;
    }
    case EXT_LOG: {
        double v02 = c->v0 * c->v0;
        double a2  = c->a * c->a;
        double r2  = r * r;
        double s   = r2 + a2;
        *phi   = 0.5 * v02 * log(s);
        *dphi  = v02 * r / s;
        *d2phi = v02 * (a2 - r2) / (s * s);
        break;
    }
    case EXT_NFW: {
        double a = c->a;
        double u = r / a;
        if (u < 2e-3) {                      
            double u2 = u * u;
            double u3 = u2 * u;
            double u4 = u3 * u;
            *phi   = -(c->M / a) * (1.0 - 0.5 * u + u2 / 3.0 - 0.25 * u3 + 0.2 * u4);
            *dphi  =  (c->M / (a * a)) * (0.5 - (2.0 / 3.0) * u + 0.75 * u2 - 0.8 * u3 + (5.0 / 6.0) * u4);
            *d2phi =  (c->M / (a * a * a)) * (-(2.0 / 3.0) + 1.5 * u - 2.4 * u2 + (10.0 / 3.0) * u3);
        } else {
            double L   = log1p(u);
            double r2  = r * r;
            double r3  = r2 * r;
            double rpa = r + a;
            *phi   = -c->M * L / r;
            *dphi  =  c->M * (L / r2 - 1.0 / (r * rpa));
            *d2phi =  c->M * ((3.0 * r + 2.0 * a) / (r2 * rpa * rpa) - 2.0 * L / r3);
        }
        break;
    }
    default:
        *phi = 0.0;
        *dphi = 0.0;
        *d2phi = 0.0;
        break;
    }
}

static void decay_factor(double t, double t_decay, double tau, double *f, double *dfdt) {
    if (tau > 0.0 && t > t_decay) {
        double val = exp(-(t - t_decay) / tau);
        *f = val;
        *dfdt = -val / tau;
    } else {
        *f = 1.0;
        *dfdt = 0.0;
    }
}

void ext_eval(const ext_t *e, const double x[3], double t, double *phi, double g[3], double H[3][3], double dgdt[3]) {
    if (phi)  *phi = 0.0;
    if (g)    memset(g, 0, 3 * sizeof *g);
    if (H)    memset(H, 0, 9 * sizeof **H);
    if (dgdt) memset(dgdt, 0, 3 * sizeof *dgdt);

    if (!e) return;

    for (int i = 0; i < e->n; i++) {
        const ext_comp_t *c = &e->c[i];

        double f, dfdt;
        decay_factor(t, c->t_decay, c->tau, &f, &dfdt);
        if (f == 0.0 && dfdt == 0.0) continue;

        double d[3] = {
            x[0] - c->c[0],            
            x[1] - c->c[1],                   
            x[2] - c->c[2]        
        };
        double r2 = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
        double r  = sqrt(r2);

        if (r == 0.0) {
            if (c->kind == EXT_PLUMMER && c->a > 0.0) {
                if (phi) *phi += f * (-c->M / c->a);
                if (H) {
                    double h0 = f * c->M / (c->a * c->a * c->a);
                    H[0][0] += h0; H[1][1] += h0; H[2][2] += h0;
                }
            } else if (c->kind == EXT_LOG && c->a > 0.0) {
                double a2 = c->a * c->a;
                if (phi) *phi += f * (0.5 * c->v0 * c->v0 * log(a2));
                if (H) {
                    double h0 = f * (c->v0 * c->v0 / a2);
                    H[0][0] += h0; H[1][1] += h0; H[2][2] += h0;
                }
            }
            continue;
        }

        double p, dp, d2p;
        radial_eval(c, r, &p, &dp, &d2p);

        if (phi) *phi += f * p;

        double dp_over_r = dp / r;

        if (g) {
            double fg = f * dp_over_r;
            for (int k = 0; k < 3; k++)
                g[k] += fg * d[k];
        }

        if (dgdt && dfdt != 0.0) {
            double fd = dfdt * dp_over_r;
            for (int k = 0; k < 3; k++)
                dgdt[k] += fd * d[k];
        }

        if (H) {
            double c_dd   = f * (d2p - dp_over_r) / r2;
            double c_diag = f * dp_over_r;
            for (int k = 0; k < 3; k++) {
                for (int l = 0; l < 3; l++) {
                    H[k][l] += c_dd * d[k] * d[l];
                }
                H[k][k] += c_diag;
            }
        }
    }
}

double ext_potential(const ext_t *e, const double x[3], double t) {
    double phi;
    ext_eval(e, x, t, &phi, NULL, NULL, NULL);
    return phi;
}

void ext_accel_jerk(const ext_t *e, const double x[3], const double v[3], double t, double a[3], double jk[3]) {
    double g[3], H[3][3], dgdt[3];
    ext_eval(e, x, t, NULL, g, H, dgdt);

    for (int k = 0; k < 3; k++) {
        a[k] = -g[k];
        double hv = 0.0;
        for (int l = 0; l < 3; l++) {
            hv += H[k][l] * v[l];
        }
        jk[k] = -hv - dgdt[k];
    }
}