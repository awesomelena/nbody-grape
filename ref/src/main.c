#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/nbody.h"

#ifndef GIT_HASH
#define GIT_HASH "unknown"
#endif
typedef struct {
    int n; uint64_t seed; 
    double t_end, eps, eta, eta_s, dt_out, dt_max, dt_min;
    double imf_lo, imf_hi;
    const char *backend, *out;
} opts_t;

static void usage(void) {
    fprintf(stderr,
        "options: --n N --seed S --tend T --eps E --eta H --dtout D --dtmax D --dtmin D\n"
        "        --imf MLO MHI --backend ref|model|hw --out fajl.csv\n");
    exit(2);
}

static void parse(int argc, char **argv, opts_t *o) {
    *o = (opts_t){ .n = 256, .seed = 1, .t_end = 1.0, .eps = 1.0 / 256, .eta = 0.02, .eta_s = 0.01, .dt_out = 0.125, .dt_max = 0.125, .dt_min = 0x1p-30, .backend = "ref", .out = NULL };
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (i + 1 >= argc) usage();
        if (!strcmp(a, "--n")) o->n = atoi(argv[++i]);
        else if (!strcmp(a, "--seed")) o->seed = strtoull(argv[++i], NULL, 0);
        else if (!strcmp(a, "--tend")) o->t_end = atof(argv[++i]);
        else if (!strcmp(a, "--eps")) o->eps = atof(argv[++i]);
        else if (!strcmp(a, "--eta")) o->eta = atof(argv[++i]);
        else if (!strcmp(a, "--dtout")) o->dt_out = atof(argv[++i]);
        else if (!strcmp(a, "--dtmax")) o->dt_max = atof(argv[++i]);
        else if (!strcmp(a, "--dtmin")) o->dt_min = atof(argv[++i]);
        else if (!strcmp(a, "--backend")) o->backend = argv[++i];
        else if (!strcmp(a, "--out")) o->out = argv[++i];
        else if (!strcmp(a, "--imf")) {
            if (i + 2 >= argc) usage();
            o->imf_lo = atof(argv[++i]); o->imf_hi = atof(argv[++i]);
        } else usage();
    }
}

int main(int argc, char **argv) {
    opts_t o;
    parse(argc, argv, &o);

    backend_t *be = backend_ref();
    if (!strcmp(o.backend, "model")) be = backend_model();
#ifdef NB_HAVE_HW
    if (!strcmp(o.backend, "hw")) be = backend_hw();
#endif

    system_t s = { 0 };
    s.eps2 = o.eps * o.eps;
    s.eta = o.eta;
    s.eta_s = o.eta_s;
    ic_plummer(&s, o.n, o.seed);
    double m_mean = 0;
    if (o.imf_hi > 0) {
        m_mean = ic_assign_imf(&s, o.imf_lo, o.imf_hi);
        ic_scale_standard(&s);
    }

    uint64_t dt_out = t_floor_pow2(o.dt_out);
    s.dt_max = t_floor_pow2(o.dt_max < o.dt_out ? o.dt_max : o.dt_out);
    s.dt_min = t_floor_pow2(o.dt_min);
    if (dt_out == 0 || s.dt_max == 0 || s.dt_min == 0 || s.dt_min > s.dt_max) {
        fprintf(stderr, "invalid steps (dtout/dtmax/dtmin) - is t_floor_pow2 implemented?\n");
        return 1;
    }

    FILE *f = o.out ? fopen(o.out, "w") : stdout;
    if (!f) { perror(o.out); return 1; }
    fprintf(f, "# backend=%s n=%d seed=%llu eps=%g eta=%g imf=%g..%g m_mean=%g git=%s\n",
            be->name, o.n, (unsigned long long)o.seed, o.eps, o.eta, o.imf_lo, o.imf_hi,
            m_mean, GIT_HASH);
    fprintf(f, "t,E,dE_rel,r10,r50,r90,rc,n_blocks,n_force,n_dtmin\n");

    integ_t it;
    if (integ_init(&it, &s, be, NULL) != 0) {
        fprintf(stderr, "integ_init didn't work\n");
        return 1;
    }

    const double fr[3] = { 0.1, 0.5, 0.9 };
    double r[3], c[3], kin, pot;
    double E0 = diag_energy(&s, &kin, &pot);
    uint64_t t_end = t_from_double(o.t_end);
    for (uint64_t t = s.t_now; ; t += dt_out) {
        if (t > s.t_now) integ_run(&it, t);
        if (s.t_now != t) {
            fprintf(stderr, "integ_run didn't reach t = %g (t_now = %g)\n",
                    t_to_double(t), t_to_double(s.t_now));
            break;
        }
        double E = diag_energy(&s, &kin, &pot);
        diag_lagrangian(&s, fr, 3, r);
        double rc = diag_core_radius(&s, c);
        fprintf(f, "%.6f,%.12e,%.6e,%.6f,%.6f,%.6f,%.6f,%llu,%llu,%llu\n",
                t_to_double(t), E, (E - E0) / fabs(E0), r[0], r[1], r[2], rc,
                (unsigned long long)it.n_blocks, (unsigned long long)it.n_force,
                (unsigned long long)it.n_dtmin);
        fflush(f);
        if (t >= t_end) break;
    }

    integ_free(&it);
    if (f != stdout) fclose(f);
    free(s.b);
    return 0;
}