#include <stdlib.h>
#include "check.h"
#include "../include/nbody.h"

static const double BR[4] = { 0.0, 0.08, 0.5, 1e30 };
static const double AL[3] = { 0.3, 1.3, 2.3 };
static double KF[3];

static void init_k(void) { KF[0] = 1.0; KF[1] = KF[0] * 0.08; KF[2] = KF[1] * 0.5; }

static double seg_int(double lo, double hi, int p) {
    double s = 0;
    for (int k = 0; k < 3; k++) {
        double a = fmax(lo, BR[k]), b = fmin(hi, BR[k + 1]);
        if (b <= a) continue;
        double e = 1.0 - AL[k] + p;
        s += KF[k] * (fabs(e) < 1e-12 ? log(b / a) : (pow(b, e) - pow(a, e)) / e);
    }
    return s;
}

static int cmp(const void *x, const void *y) {
    double a = *(const double *)x, b = *(const double *)y;
    return (a > b) - (a < b);
}

static void ks_case(double lo, double hi, int n) {
    double *m = malloc(n * sizeof *m);
    int out = 0;
    double mean = 0;
    for (int i = 0; i < n; i++) {
        m[i] = imf_kroupa_sample(lo, hi);
        if (!(m[i] >= lo && m[i] <= hi)) out++;
        mean += m[i] / n;
    }
    CHECK(out == 0, "[%g, %g]: all samples within range (%d out of range)", lo, hi, out);
    qsort(m, n, sizeof *m, cmp);
    double tot = seg_int(lo, hi, 0), D = 0;
    for (int i = 0; i < n; i++) {
        double F = seg_int(lo, m[i], 0) / tot;
        D = fmax(D, fmax(fabs(F - (double)i / n), fabs(F - (double)(i + 1) / n)));
    }
    double Dmax = 1.63 / sqrt((double)n);   /* 99% */
    CHECK(D < Dmax, "[%g, %g]: KS statistic D = %.4f < %.4f", lo, hi, D, Dmax);
    double mean_th = seg_int(lo, hi, 1) / tot;
    CHECK_REL(mean, mean_th, 0.03, "mean mass [M_sun]");
    free(m);
}

int main(void) {
    test_name_ = "test_imf";
    init_k();
    rng_seed(123);

    printf("-- sampling (KS test)\n");
    ks_case(0.08, 100.0, 200000);
    ks_case(0.1, 1.0, 200000);
    ks_case(0.01, 1.0, 200000);

    printf("-- ic_assign_imf + ic_scale_standard\n");
    system_t s = { 0 };
    s.eps2 = 0;
    ic_plummer(&s, 4096, 5);
    REQUIRE(s.n == 4096 && s.b, "ic_plummer allocates bodies");
    double mm = ic_assign_imf(&s, 0.1, 1.0), msum = 0, mmin = 1, mmax = 0;
    for (int i = 0; i < s.n; i++) { msum += s.b[i].m; mmin = fmin(mmin, s.b[i].m); mmax = fmax(mmax, s.b[i].m); }
    CHECK_REL(msum, 1.0, 1e-12, "sum of masses in N-body units");
    CHECK_REL(mm, seg_int(0.1, 1.0, 1) / seg_int(0.1, 1.0, 0), 0.03, "returned mean mass [M_sun]");
    CHECK(mmax / mmin > 5, "masses differ (max/min = %.1f)", mmax / mmin);
    ic_scale_standard(&s);
    double kin, pot, E = diag_energy(&s, &kin, &pot);
    CHECK_REL(E, -0.25, 1e-10, "E after scaling");
    CHECK_REL(2 * kin / -pot, 1.0, 1e-10, "2T/|W| after scaling");
    free(s.b);
    return check_done(test_name_);
}