#include <math.h>
#include "nbody.h"

void hermite_predict(const body_t *b, uint64_t t_now, double xp[3], double vp[3]) {
    double dt = t_to_double(t_now - b->t);
    // todo
    (void)dt;
    for (int k = 0; k < 3; k++) { xp[k] = b->x[k]; vp[k] = b->v[k]; }
}

void hermite_correct(body_t *b, uint64_t t_new, const double xp[3], const double vp[3], const double a1[3], const double j1[3]) {
    // todo
    (void)b; (void)t_new; (void)xp; (void)vp; (void)a1; (void)j1;
}

double aarseth_dt(const body_t *b, double dt_prev, const double a2_end[3], const double a3[3], double eta) {
    // todo
    (void)b; (void)a2_end; (void)a3; (void)eta;
    return dt_prev;
}

double initial_dt(const body_t *b, double eta_s) {
    // todo
    (void)b;
    return eta_s;
}
