#include <math.h>
#include <stdlib.h>
#include "../include/nbody.h"
#include "../include/external.h"

double diag_energy(const system_t *s, double *kin, double *pot) {
    // todo
    (void)s;
    *kin = 0; *pot = 0;
    return 0;
}

double diag_ext_energy(const system_t *s, const struct ext *e) {
    // todo
    (void)s; (void)e;
    return 0;
}

void diag_lagrangian(const system_t *s, const double *fracs, int nf, double *radii) {
    // todo
    (void)s; (void)fracs;
    for (int k = 0; k < nf; k++) radii[k] = 0;
}

double diag_core_radius(const system_t *s, double center[3]) {
    // todo
    (void)s;
    center[0] = center[1] = center[2] = 0;
    return 0;
}