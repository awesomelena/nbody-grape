#include <math.h>
#include <string.h>
#include "../include/external.h"

void ext_eval(const ext_t *e, const double x[3], double t, double *phi, double g[3], double H[3][3], double dgdt[3]) {
    if (phi) *phi = 0;
    if (g) memset(g, 0, 3 * sizeof *g);
    if (H) memset(H, 0, 9 * sizeof **H);
    if (dgdt) memset(dgdt, 0, 3 * sizeof *dgdt);
    // todo
    (void)e; (void)x; (void)t;
}

double ext_potential(const ext_t *e, const double x[3], double t) {
    double phi;
    ext_eval(e, x, t, &phi, NULL, NULL, NULL);
    return phi;
}

void ext_accel_jerk(const ext_t *e, const double x[3], const double v[3], double t, double a[3], double jk[3]) {
    // todo
    (void)e; (void)x; (void)v; (void)t;
    for (int k = 0; k < 3; k++) { a[k] = 0; jk[k] = 0; }
}
