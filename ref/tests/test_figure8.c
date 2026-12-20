#include <string.h>
#include "check.h"
#include "../include/nbody.h"

#define PERIOD 6.32591398

static const double X1[3] = { 0.97000436, -0.24308753, 0 };
static const double V3[3] = { -0.93240737, -0.86473146, 0 };

static void setup(system_t *s) {
    *s = (system_t){ 0 };
    s->n = 3;
    s->b = calloc(3, sizeof *s->b);
    s->eps2 = 0; s->eta = 0.02; s->eta_s = 0.01;
    s->dt_min = 1; s->dt_max = T_UNIT >> 2;
    for (int d = 0; d < 3; d++) {
        s->b[0].x[d] = X1[d];  s->b[1].x[d] = -X1[d];  s->b[2].x[d] = 0;
        s->b[0].v[d] = -V3[d] / 2;  s->b[1].v[d] = -V3[d] / 2;  s->b[2].v[d] = V3[d];
    }
    for (int i = 0; i < 3; i++) s->b[i].m = 1.0;
}

static double hermite_interp(double x0, double v0, double x1, double v1, double h, double u) {
    double h00 = 2*u*u*u - 3*u*u + 1, h10 = u*u*u - 2*u*u + u;
    double h01 = -2*u*u*u + 3*u*u,    h11 = u*u*u - u*u;
    return h00 * x0 + h10 * h * v0 + h01 * x1 + h11 * h * v1;
}

int main(void) {
    test_name_ = "test_figure8";
    system_t s; integ_t it; double kin, pot;
    setup(&s);
    double E0 = diag_energy(&s, &kin, &pot);
    REQUIRE(E0 < 0, "diag_energy: E0 < 0 (E0 = %g)", E0);
    REQUIRE(integ_init(&it, &s, backend_ref(), NULL) == 0, "integ_init returns 0");

    const uint64_t dt = T_UNIT >> 10;
    const double h = t_to_double(dt);
    body_t prev[3];
    long steps = 0;
    while (t_to_double(s.t_now) < PERIOD && steps < 100000) {
        memcpy(prev, s.b, sizeof prev);
        integ_shared_step(&it, dt);
        steps++;
    }
    REQUIRE(steps < 100000 && t_to_double(s.t_now) >= PERIOD, "integration advances (t_now increases)");

    double u = (PERIOD - t_to_double(prev[0].t)) / h, err = 0;
    for (int i = 0; i < 3; i++)
        for (int d = 0; d < 2; d++) {
            double x = hermite_interp(prev[i].x[d], prev[i].v[d], s.b[i].x[d], s.b[i].v[d], h, u);
            double x0 = (i == 0) ? X1[d] : (i == 1) ? -X1[d] : 0;
            err = fmax(err, fabs(x - x0));
        }
    double E = diag_energy(&s, &kin, &pot);
    printf("        %ld steps of 2^-10, max |x(T) - x(0)| = %.2e, |dE/E| = %.2e\n",
           steps, err, fabs((E - E0) / E0));
    CHECK(err < 2e-7, "bodies return to initial positions after one period (%.2e < 2e-7)", err);
    CHECK(fabs((E - E0) / E0) < 1e-9, "energy error after one period (%.2e < 1e-9)", fabs((E - E0) / E0));
    integ_free(&it); free(s.b);
    return check_done(test_name_);
}