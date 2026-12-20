// between N-body units (G = M = 1, r_vir = 1) and physical units.

#ifndef UNITS_H
#define UNITS_H

#define G_PC_KMS2_MSUN 4.300917e-3   
#define MYR_PER_PC_KMS 0.9777922  

typedef struct {
    double M_msun;   // unit of mass in M_sun (= total mass of the cluster)
    double r_pc;     // unit of length in pc (= virial radius)
    double v_kms;    // unit of velocity in km/s = sqrt(G M / r)
    double t_myr;    // unit of time in Myr = r / v 
} units_t;

void units_init(units_t *u, double M_total_msun, double r_vir_pc);
double units_t_to_myr(const units_t *u, double t_nbody);
double units_v_to_kms(const units_t *u, double v_nbody);

#endif