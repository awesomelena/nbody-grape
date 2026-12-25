// backend "model" against backend "ref" on a small cluster
#include "check.h"
#include "../include/nbody.h"

#define N 256

static int cmp(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }

static void setup(system_t *s) {
    ic_plummer(s, N, 5);
    s->eps2 = 1.0 / 4096; s->eta = 0.02; s->eta_s = 0.01;
    s->dt_min = T_UNIT >> 24; s->dt_max = T_UNIT >> 3; s->t_now = 0;
}

static double rel(const double g[3], const double w[3]) {
    double e = 0, n = 0;
    for (int k = 0; k < 3; k++) { e += (g[k] - w[k]) * (g[k] - w[k]); n += w[k] * w[k]; }
    return sqrt(e / n);
}

int main(void) {
    test_name_ = "test_model";
    system_t r = { 0 }, m = { 0 };
    setup(&r); setup(&m);
    integ_t ir, im;
    REQUIRE(integ_init(&ir, &r, backend_ref(), NULL) == 0, "integ_init with backend ref");
    REQUIRE(integ_init(&im, &m, backend_model(), NULL) == 0, "integ_init with backend model");

    printf("-- forces at t = 0\n");
    double ea[N], ej[N], ep = 0; int nn = 0;
    for (int i = 0; i < N; i++) {
        ea[i] = rel(m.b[i].a, r.b[i].a); ej[i] = rel(m.b[i].jk, r.b[i].jk);
        ep = fmax(ep, fabs(m.b[i].phi / r.b[i].phi - 1)); nn += m.b[i].nn != r.b[i].nn;
    }
    qsort(ea, N, sizeof *ea, cmp); qsort(ej, N, sizeof *ej, cmp);
    CHECK(ea[N / 2] < 5e-5 && ea[N - 1] < 1e-2, "a: median error %.1e < 5e-5, max %.1e < 1e-2", ea[N / 2], ea[N - 1]);
    CHECK(ej[N / 2] < 1e-4 && ej[N - 1] < 1e-1, "jerk: median error %.1e < 1e-4, max %.1e < 1e-1", ej[N / 2], ej[N - 1]);
    CHECK(ep < 1e-4, "phi: max error %.1e < 1e-4", ep);
    CHECK(nn == 0, "same nearest neighbour (%d differ)", nn);

    printf("-- integration up to t = 1\n");
    double k, p, e0 = diag_energy(&m, &k, &p);
    int blocks = integ_run(&im, T_UNIT);
    CHECK(blocks > 0 && m.t_now == T_UNIT, "integ_run reaches t = 1 (%d blocks)", blocks);
    double de = fabs(diag_energy(&m, &k, &p) / e0 - 1);
    CHECK(blocks > 0 && de < 1e-5, "|dE/E0| = %.1e < 1e-5", de);
    integ_free(&ir); integ_free(&im); free(r.b); free(m.b);
    return check_done(test_name_);
}