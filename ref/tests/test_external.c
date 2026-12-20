#include <string.h>
#include "check.h"
#include "../include/nbody.h"
#include "../include/external.h"

static uint64_t lcg = 88172645463325252ULL;
static double urand(void) {
    lcg = lcg * 6364136223846793005ULL + 1442695040888963407ULL;
    return (double)(lcg >> 11) * 0x1.0p-53;
}

static ext_t one(ext_comp_t c) { ext_t e = { 0 }; e.n = 1; e.c[0] = c; return e; }

static void fd_check(const ext_t *e, const char *name, double t) {
    double eg = 0, eh = 0, esym = 0, eacc = 0, ephi = 0;
    for (int n = 0; n < 200; n++) {
        double x[3], v[3], g[3], H[3][3], dg[3], phi;
        for (int d = 0; d < 3; d++) { x[d] = 6 * urand() - 3; v[d] = 2 * urand() - 1; }
        ext_eval(e, x, t, &phi, g, H, dg);
        ephi = fmax(ephi, fabs(phi - ext_potential(e, x, t)));
        double gn = sqrt(g[0]*g[0] + g[1]*g[1] + g[2]*g[2]), Hn = 0;
        for (int k = 0; k < 3; k++) for (int l = 0; l < 3; l++) Hn = fmax(Hn, fabs(H[k][l]));
        for (int k = 0; k < 3; k++) {
            const double hx = 1e-5;
            double xp[3], xm[3], gp[3], gm[3];
            memcpy(xp, x, sizeof xp); memcpy(xm, x, sizeof xm);
            xp[k] += hx; xm[k] -= hx;
            double fd = (ext_potential(e, xp, t) - ext_potential(e, xm, t)) / (2 * hx);
            eg = fmax(eg, fabs(fd - g[k]) / (1 + gn));
            ext_eval(e, xp, t, NULL, gp, NULL, NULL);
            ext_eval(e, xm, t, NULL, gm, NULL, NULL);
            for (int l = 0; l < 3; l++) {
                eh = fmax(eh, fabs((gp[l] - gm[l]) / (2 * hx) - H[l][k]) / (1 + Hn));
                esym = fmax(esym, fabs(H[k][l] - H[l][k]) / (1 + Hn));
            }
        }
        double a[3], jk[3];
        ext_accel_jerk(e, x, v, t, a, jk);
        for (int k = 0; k < 3; k++) {
            double jw = -dg[k];
            for (int l = 0; l < 3; l++) jw -= H[k][l] * v[l];
            eacc = fmax(eacc, fabs(a[k] + g[k]) + fabs(jk[k] - jw));
        }
    }
    CHECK(ephi < 1e-15, "%s: ext_potential == phi from ext_eval", name);
    CHECK(eg < 1e-7, "%s: g against finite differences (max error %.1e < 1e-7)", name, eg);
    CHECK(eh < 1e-6, "%s: H against finite differences (max error %.1e < 1e-6)", name, eh);
    CHECK(esym < 1e-13, "%s: H is symmetric (%.1e)", name, esym);
    CHECK(eacc < 1e-13, "%s: a = -g, jk = -H v - dg/dt (%.1e)", name, eacc);
}

static void spot(ext_comp_t c, const char *name) {
    const double d[3] = { 0.4, -0.3, 0.2 };
    double x[3], r = sqrt(0.29), phi_w, dphi_w;
    for (int k = 0; k < 3; k++) x[k] = c.c[k] + d[k];
    switch (c.kind) {
    case EXT_POINT:   phi_w = -c.M / r;  dphi_w = c.M / (r * r); break;
    case EXT_PLUMMER: phi_w = -c.M / sqrt(r*r + c.a*c.a);
                      dphi_w = c.M * r / pow(r*r + c.a*c.a, 1.5); break;
    case EXT_LOG:     phi_w = 0.5 * c.v0 * c.v0 * log(r*r + c.a*c.a);
                      dphi_w = c.v0 * c.v0 * r / (r*r + c.a*c.a); break;
    default:          phi_w = -c.M * log1p(r / c.a) / r;
                      dphi_w = c.M * (log1p(r / c.a) / (r * r) - 1.0 / (r * (c.a + r))); break;
    }
    ext_t e = one(c);
    double phi, g[3];
    ext_eval(&e, x, 0, &phi, g, NULL, NULL);
    double gr = (g[0]*d[0] + g[1]*d[1] + g[2]*d[2]) / r;
    char buf[64];
    snprintf(buf, sizeof buf, "%s: Phi at point", name);   CHECK_REL(phi, phi_w, 1e-13, buf);
    snprintf(buf, sizeof buf, "%s: Phi'(r) = g . r/|r|", name); CHECK_REL(gr, dphi_w, 1e-12, buf);
}

int main(void) {
    test_name_ = "test_external";
    ext_comp_t point = { .kind = EXT_POINT,   .M = 1.0, .c = { 5, 0, 0 } };
    ext_comp_t plum  = { .kind = EXT_PLUMMER, .M = 2.0, .a = 0.5, .c = { 0.3, -0.2, 0.1 } };
    ext_comp_t logp  = { .kind = EXT_LOG,     .v0 = 1.0, .a = 0.3 };
    ext_comp_t nfw   = { .kind = EXT_NFW,     .M = 5.0, .a = 2.0, .c = { 1, 1, 1 } };
    ext_comp_t gas   = { .kind = EXT_PLUMMER, .M = 0.7, .a = 0.8, .tau = 1.0, .t_decay = 0.5 };

    printf("-- values at a single point (independent formula)\n");
    spot(point, "POINT"); spot(plum, "PLUMMER"); spot(logp, "LOG"); spot(nfw, "NFW");

    printf("-- derivatives against finite differences (200 random points per type)\n");
    ext_t e;
    e = one(point); fd_check(&e, "POINT", 0);
    e = one(plum);  fd_check(&e, "PLUMMER", 0);
    e = one(logp);  fd_check(&e, "LOG", 0);
    e = one(nfw);   fd_check(&e, "NFW", 0);
    ext_t all = { .n = 4, .c = { point, plum, logp, nfw } };
    fd_check(&all, "sum of 4 components", 0);

    printf("-- gas: mass decays after t_decay\n");
    e = one(gas);
    fd_check(&e, "gas (t = 1.3)", 1.3);
    double x[3] = { 0.4, -0.3, 0.2 }, g[3], dg[3], gp[3], gm[3];
    ext_eval(&e, x, 0.2, NULL, g, NULL, dg);
    CHECK(dg[0] == 0 && dg[1] == 0 && dg[2] == 0, "before t_decay: dg/dt = 0");
    ext_comp_t st = gas; st.tau = 0;
    ext_t es = one(st);
    CHECK_REL(ext_potential(&e, x, 1.5), exp(-1.0) * ext_potential(&es, x, 0), 1e-14,
              "Phi_gas(t = t_decay + tau) = Phi_static / e");
    const double ht = 1e-5;
    ext_eval(&e, x, 1.3, NULL, g, NULL, dg);
    ext_eval(&e, x, 1.3 + ht, NULL, gp, NULL, NULL);
    ext_eval(&e, x, 1.3 - ht, NULL, gm, NULL, NULL);
    double edt = 0;
    for (int k = 0; k < 3; k++) edt = fmax(edt, fabs((gp[k] - gm[k]) / (2 * ht) - dg[k]));
    CHECK(edt < 1e-8, "dg/dt against time finite difference (%.1e < 1e-8)", edt);

    printf("-- orbit in logarithmic potential through integrator\n");
    system_t s = { 0 };
    s.n = 1; s.b = calloc(1, sizeof *s.b);
    s.eps2 = 0; s.eta = 0.02; s.eta_s = 0.01; s.dt_min = 1; s.dt_max = T_UNIT >> 2;
    s.b[0].m = 1.0;
    s.b[0].x[0] = 1.0; s.b[0].x[2] = 0.2;
    s.b[0].v[1] = 0.6; s.b[0].v[2] = 0.1;
    ext_t el = one(logp);
    double E0 = 0.5 * (0.36 + 0.01) + ext_potential(&el, s.b[0].x, 0);
    CHECK_REL(diag_ext_energy(&s, &el), ext_potential(&el, s.b[0].x, 0), 1e-15, "diag_ext_energy for a single body = m Phi(x)");
    integ_t it;
    REQUIRE(integ_init(&it, &s, backend_ref(), &el) == 0, "integ_init with external potential");
    double a0[3], j0[3];
    ext_accel_jerk(&el, s.b[0].x, s.b[0].v, 0, a0, j0);
    CHECK_REL(s.b[0].a[0], a0[0], 1e-14, "integ_init: a = external acceleration");
    CHECK_REL(s.b[0].jk[1], j0[1], 1e-14, "integ_init: jk = external jerk");
    for (int n = 0; n < (16 << 8); n++) integ_shared_step(&it, T_UNIT >> 8);
    const body_t *b = &s.b[0];
    double E = 0.5 * (b->v[0]*b->v[0] + b->v[1]*b->v[1] + b->v[2]*b->v[2]) + ext_potential(&el, b->x, 16);
    double r = sqrt(b->x[0]*b->x[0] + b->x[1]*b->x[1] + b->x[2]*b->x[2]);
    printf("        t = %g, r = %.3f, |dE/E| = %.2e\n", t_to_double(s.t_now), r, fabs((E - E0) / E0));
    CHECK(s.t_now == 16 * T_UNIT, "reaches t = 16");
    CHECK(fabs((E - E0) / E0) < 1e-9, "energy conservation in external potential (%.2e < 1e-9)",
          fabs((E - E0) / E0));
    integ_free(&it); free(s.b);
    return check_done(test_name_);
}