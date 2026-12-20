#include <math.h>
#include "../include/units.h"

void units_init(units_t *u, double M_total_msun, double r_vir_pc) {
    // todo
    u->M_msun = M_total_msun;
    u->r_pc = r_vir_pc;
    u->v_kms = sqrt(G_PC_KMS2_MSUN * M_total_msun / r_vir_pc);
    u->t_myr = (r_vir_pc / u->v_kms) * MYR_PER_PC_KMS;
}

double units_t_to_myr(const units_t *u, double t_nbody) { return t_nbody * u->t_myr; }
double units_v_to_kms(const units_t *u, double v_nbody) { return v_nbody * u->v_kms; }
