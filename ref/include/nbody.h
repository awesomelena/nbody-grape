#ifndef NBODY_H
#define NBODY_H

#include <stdint.h>
#include <stdio.h>
#include "../../model/include/nbm_formats.h"

#define T_UNIT (UINT64_C(1) << NBM_TIME_FRAC)   // 1.0 N-body time unit

typedef struct {
    double x[3], v[3];   
    double a[3], jk[3];
    double m;
    double phi; 
    uint64_t t; 
    uint64_t dt; 
    int nn; 
} body_t;

typedef struct {
    int n;
    body_t *b;
    double eps2;     
    double eta;  
    double eta_s; 
    uint64_t dt_min, dt_max; 
    uint64_t t_now;
} system_t;

double t_to_double(uint64_t t);
uint64_t t_from_double(double t);
uint64_t t_floor_pow2(double dt);

uint64_t blk_quantize(uint64_t t, uint64_t dt_old, double dt_want, uint64_t dt_min, uint64_t dt_max);

// hermite.c
void hermite_predict(const body_t *b, uint64_t t_now, double xp[3], double vp[3]);
void hermite_correct(body_t *b, uint64_t t_new, const double xp[3], const double vp[3], const double a1[3], const double j1[3], double a2_end[3], double a3[3]);
double aarseth_dt(const double a[3], const double jk[3], const double a2[3], const double a3[3], double eta);
double initial_dt(const double a[3], const double jk[3], double eta_s);

// blockstep.c
typedef struct sched sched_t;
sched_t *sched_create(const system_t *s);
void sched_destroy(sched_t *q);
int sched_next(sched_t *q, const system_t *s, uint64_t *t_next, int *active);
void sched_update(sched_t *q, const system_t *s, int i);

// backend
typedef struct {
    double a[3], jk[3], phi;
    int nn;
    double nn_r2;
    int ovf;   
} force_out_t;

typedef struct backend {
    const char *name;
    int  (*init)(struct backend *be, const system_t *s);
    int  (*load_j)(struct backend *be, const system_t *s, const int *id, int cnt);
    int  (*force)(struct backend *be, const system_t *s, uint64_t t_now, const int *id, double (*xi)[3], double (*vi)[3], int n_act,force_out_t *out);
    void (*fini)(struct backend *be);
    void *priv;
} backend_t;

backend_t *backend_ref(void);     // backend.c
backend_t *backend_model(void);   // backend.c
backend_t *backend_hw(void);      // sw/host/backend_hw.c

// integrator.c
struct ext;  // external.h

typedef struct {
    system_t *s;
    backend_t *be;
    const struct ext *ext; 
    sched_t *q;
    int *active;  
    double (*xi)[3], (*vi)[3];
    force_out_t *out;
    uint64_t n_blocks; 
    uint64_t n_force;  
    uint64_t n_dtmin;  
} integ_t;

int integ_init(integ_t *it, system_t *s, backend_t *be, const struct ext *ext);
int integ_block(integ_t *it);
int integ_run(integ_t *it, uint64_t t_end);
void integ_shared_step(integ_t *it, uint64_t dt);
void integ_free(integ_t *it);


void rng_seed(uint64_t seed);
double rng_uniform(void);  
void ic_plummer(system_t *s, int n, uint64_t seed); 
double imf_kroupa_sample(double m_lo, double m_hi);
double ic_assign_imf(system_t *s, double m_lo, double m_hi);
void ic_scale_standard(system_t *s);

// diag.c
double diag_energy(const system_t *s, double *kin, double *pot);
double diag_ext_energy(const system_t *s, const struct ext *e);
void diag_lagrangian(const system_t *s, const double *fracs, int nf, double *radii);
double diag_core_radius(const system_t *s, double center[3]);  

#endif