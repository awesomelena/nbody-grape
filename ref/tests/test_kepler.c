#include "check.h"
#include "../include/nbody.h"

#define ECC 0.9

static void setup(system_t *s) {
    double r = 1.0 + ECC, v = sqrt((1.0 - ECC) / (1.0 + ECC));
    *s = (system_t){ 0 };
    s->n = 2;
    s->b = calloc(2, sizeof *s->b);
    s->eps2 = 0.0;
    s->eta = 0.02; s->eta_s = 0.01;
    s->dt_min = 1; s->dt_max = T_UNIT >> 2;
    s->b[0].m = s->b[1].m = 0.5;
    s->b[0].x[0] = -r / 2; s->b[1].x[0] = r / 2;
    s->b[0].v[1] = -v / 2; s->b[1].v[1] = v / 2;
}

static double run(int k, double rel[3], double *pmax) {
    system_t s; integ_t it; double kin, pot;
    setup(&s);
    double E0 = diag_energy(&s, &kin, &pot);
    if (integ_init(&it, &s, backend_ref(), NULL) != 0) { free(s.b); return NAN; }
    uint64_t dt = T_UNIT >> k;
    for (long n = 0; n < (8L << k); n++) integ_shared_step(&it, dt);
    double E = diag_energy(&s, &kin, &pot), p = 0;
    for (int d = 0; d < 3; d++) {
        p += fabs(s.b[0].m * s.b[0].v[d] + s.b[1].m * s.b[1].v[d]);
        rel[d] = s.b[1].x[d] - s.b[0].x[d];
    }
    *pmax = p;
    int ok_t = (s.t_now == 8 * T_UNIT);
    integ_free(&it); free(s.b);
    return ok_t ? fabs((E - E0) / E0) : NAN;
}

static double dist(const double a[3], const double b[3]) {
    return sqrt((a[0]-b[0])*(a[0]-b[0]) + (a[1]-b[1])*(a[1]-b[1]) + (a[2]-b[2])*(a[2]-b[2]));
}

int main(void) {
    test_name_ = "test_kepler";
    system_t s; integ_t it; double kin, pot;
    setup(&s);
    double r = 1.0 + ECC, v = sqrt((1.0 - ECC) / (1.0 + ECC));

    printf("-- diag_energy\n");
    double E0 = diag_energy(&s, &kin, &pot);
    CHECK_REL(E0, -0.125, 1e-12, "E0");
    CHECK_REL(pot, -0.25 / r, 1e-12, "W0");

    printf("-- integ_init: forces and jerk at apocenter\n");
    REQUIRE(integ_init(&it, &s, backend_ref(), NULL) == 0, "integ_init returns 0");
    double ax = 0.5 / (r * r), jy = 0.5 * v / (r * r * r);
    CHECK_REL(s.b[0].a[0], ax, 1e-12, "a0.x = m/r^2 (toward body 1)");
    CHECK_REL(s.b[1].a[0], -ax, 1e-12, "a1.x = -m/r^2");
    CHECK(fabs(s.b[0].a[1]) + fabs(s.b[0].a[2]) < 1e-15, "a0.y = a0.z = 0");
    CHECK_REL(s.b[0].jk[1], jy, 1e-12, "j0.y = m v_rel / r^3 (r.v = 0)");
    CHECK_REL(s.b[1].jk[1], -jy, 1e-12, "j1.y = -m v_rel / r^3");
    CHECK_REL(s.b[0].phi, -0.5 / r, 1e-12, "phi0 = -m/r");
    CHECK(s.b[0].t == 0 && s.b[1].t == 0, "t_i = 0 after integ_init");
    integ_free(&it); free(s.b);

    printf("-- shared timestep to t = 8: energy for step 2^-10 and 2^-11\n");
    double x10[3], x11[3], x12[3], x13[3], xr[3], p[5];
    double e10 = run(10, x10, &p[0]), e11 = run(11, x11, &p[1]);
    REQUIRE(!isnan(e10) && !isnan(e11), "integration reaches exactly t = 8 (s->t_now)");
    printf("        |dE/E|: %.3e  %.3e\n", e10, e11);
    CHECK(e10 > 0 && e10 < 1e-6, "energy error for step 2^-10 is small (%.2e < 1e-6)", e10);
    CHECK(e10 / e11 > 16, "energy error drops at least 16x when step is halved (%.1fx)", e10 / e11);

    printf("-- order of convergence on positions (reference: step 2^-16)\n");
    run(12, x12, &p[2]); run(13, x13, &p[3]); run(16, xr, &p[4]);
    double d12 = dist(x12, xr), d13 = dist(x13, xr);
    printf("        |x - x_ref|: 2^-12: %.3e  2^-13: %.3e\n", d12, d13);
    CHECK(d12 < 1e-8, "position error for step 2^-12 (%.2e < 1e-8)", d12);
    CHECK(d12 / d13 > 13 && d12 / d13 < 22, "order 4: position error ratio 2^-12 / 2^-13 = %.1f (expected ~16)", d12 / d13);
    double pm = 0;
    for (int k = 0; k < 5; k++) pm = fmax(pm, p[k]);
    CHECK(pm < 1e-12, "total momentum remains 0 (max |P| = %.2e)", pm);
    return check_done(test_name_);
}