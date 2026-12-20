#include <math.h>
#include "../include/nbody.h"

void hermite_predict(const body_t *b, uint64_t t_now, double xp[3], double vp[3]) {
    double dt = t_to_double(t_now - b->t);
    // todo
    (void)dt;
    for (int k = 0; k < 3; k++) { xp[k] = b->x[k]; vp[k] = b->v[k]; }
}

void hermite_correct(body_t *b, uint64_t t_new, const double xp[3], const double vp[3], const double a1[3], const double j1[3], double a2_end[3], double a3[3]) {
    // todo
    (void)b; (void)t_new; (void)xp; (void)vp; (void)a1; (void)j1;
    for (int k = 0; k < 3; k++) { a2_end[k] = 0; a3[k] = 0; }
}

double aarseth_dt(const double a[3], const double jk[3], const double a2[3], const double a3[3], double eta) {
    // todo
    (void)a; (void)jk; (void)a2; (void)a3; (void)eta;
    return 0.0;
}

double initial_dt(const double a[3], const double jk[3], double eta_s) {
    // todo
    (void)a; (void)jk; (void)eta_s;
    return 0.0;
}