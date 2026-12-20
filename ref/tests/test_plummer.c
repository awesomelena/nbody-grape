#include "check.h"
#include "../include/nbody.h"

#define N 8192

static double plummer_r(double f) {
    double a = 3.0 * M_PI / 16.0;
    return a / sqrt(pow(f, -2.0 / 3.0) - 1.0);
}

static void com(const system_t *s, double *px, double *pv) {
    double X[3] = { 0 }, V[3] = { 0 };
    for (int i = 0; i < s->n; i++)
        for (int d = 0; d < 3; d++) { X[d] += s->b[i].m * s->b[i].x[d]; V[d] += s->b[i].m * s->b[i].v[d]; }
    *px = sqrt(X[0]*X[0] + X[1]*X[1] + X[2]*X[2]);
    *pv = sqrt(V[0]*V[0] + V[1]*V[1] + V[2]*V[2]);
}

int main(void)
{
    test_name_ = "test_plummer";
    system_t s = { 0 };
    s.eps2 = 0;
    ic_plummer(&s, N, 42);
    REQUIRE(s.n == N && s.b, "ic_plummer allocates N bodies");

    printf("-- masses and center of mass\n");
    double msum = 0, mdev = 0;
    for (int i = 0; i < N; i++) { msum += s.b[i].m; mdev = fmax(mdev, fabs(s.b[i].m - 1.0 / N)); }
    CHECK(fabs(msum - 1) < 1e-12 && mdev < 1e-15, "all masses are 1/N, sum is 1");
    double cx, cv; com(&s, &cx, &cv);
    CHECK(cx < 1e-12 && cv < 1e-12, "center of mass and momentum are 0 (|X| = %.1e, |P| = %.1e)", cx, cv);

    printf("-- energy and virial ratio (statistical, N = %d)\n", N);
    double kin, pot, E = diag_energy(&s, &kin, &pot);
    REQUIRE(pot < 0 && kin > 0, "diag_energy gives T > 0 and W < 0");
    CHECK(fabs(E + 0.25) < 0.03, "E = %.4f (expected -0.25 +- 0.03)", E);
    CHECK(fabs(2 * kin / -pot - 1) < 0.05, "2T/|W| = %.4f (expected 1 +- 0.05)", 2 * kin / -pot);

    printf("-- Lagrangian radii (by mass, around center of mass)\n");
    const double fr[3] = { 0.1, 0.5, 0.9 };
    double r[3];
    diag_lagrangian(&s, fr, 3, r);
    CHECK_REL(r[0], plummer_r(0.1), 0.06, "r10");
    CHECK_REL(r[1], plummer_r(0.5), 0.05, "r50");
    CHECK_REL(r[2], plummer_r(0.9), 0.13, "r90");

    printf("-- core radius (Casertano-Hut)\n");
    double c[3], rc = diag_core_radius(&s, c);
    double cd = sqrt(c[0]*c[0] + c[1]*c[1] + c[2]*c[2]);
    CHECK(rc > 0.15 && rc < 0.45, "r_c = %.3f (reasonable range 0.15 - 0.45)", rc);
    CHECK(cd < 0.1, "center of density close to center of mass (|c| = %.3f < 0.1)", cd);

    printf("-- ic_scale_standard\n");
    ic_scale_standard(&s);
    E = diag_energy(&s, &kin, &pot);
    CHECK_REL(E, -0.25, 1e-10, "E after scaling");
    CHECK_REL(2 * kin / -pot, 1.0, 1e-10, "2T/|W| after scaling");
    com(&s, &cx, &cv);
    CHECK(cx < 1e-12 && cv < 1e-12, "center of mass and momentum are still 0");
    free(s.b);
    return check_done(test_name_);
}