// g = grad(Phi), pa je ubrzanje a = -g.
// a_ext  = -g(x, t)
// jk_ext = -H(x, t) v - dg/dt(x, t)
// calculated in inertial system

#ifndef EXTERNAL_H
#define EXTERNAL_H

typedef enum {
    EXT_POINT,      // Phi = -M / |r|
    EXT_PLUMMER,    // Phi = -M / sqrt(r^2 + a^2)
    EXT_LOG,        // Phi = v0^2/2 * ln(r^2 + a^2)
    EXT_NFW         // Phi = -M * ln(1 + r/a) / r
} ext_kind_t;

typedef struct {
    ext_kind_t kind;
    double M;          // mass / parameter mass (POINT, PLUMMER, NFW)
    double a;          // scale: Plummer a, LOG r_c, NFW r_s         
    double v0;         // LOG: asymptotic circular velocity             
    double c[3];       // component center                          
    double tau;        // > 0: mass decays after t_decay, M(t) = M exp(-(t - t_decay)/tau)
    double t_decay;
} ext_comp_t;

#define EXT_MAX 4

typedef struct ext {
    int n;
    ext_comp_t c[EXT_MAX];
} ext_t;

// Phi, g = grad Phi, H = grad grad Phi, dgdt = d(grad Phi)/dt at the point x and time t.
// any other output pointer can be null
void ext_eval(const ext_t *e, const double x[3], double t, double *phi, double g[3], double H[3][3], double dgdt[3]);
double ext_potential(const ext_t *e, const double x[3], double t);
void ext_accel_jerk(const ext_t *e, const double x[3], const double v[3], double t, double a[3], double jk[3]);

#endif