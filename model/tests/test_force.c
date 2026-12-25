// predict.c, pair.c and force_block.c against plain double formulas
#include "check.h"
#include "../include/nbm.h"
#include <string.h>

#define N 64

static uint64_t st = 7;
static double U(void) {                       // uniform in (-1, 1)
    uint64_t z = (st += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return ldexp((double)((z ^ (z >> 31)) >> 11), -52) - 1.0;
}

static nbm_cfg_t c;
static sf_t S(double x) { return sf_from_double(&c, x); }
static double D(sf_t a) { return sf_to_double(&c, a); }
static double X(int64_t x) { return ldexp((double)x, -c.pos_frac); }

static double err3(const double g[3], const double w[3]) {   // |g - w| / |w|
    double e = 0, n = 0;
    for (int k = 0; k < 3; k++) { e += (g[k] - w[k]) * (g[k] - w[k]); n += w[k] * w[k]; }
    return sqrt(e / n);
}

static nbm_ipart_t ip_of(const nbm_jpred_t *p) {
    nbm_ipart_t i;
    memset(&i, 0, sizeof i);
    for (int k = 0; k < 3; k++) { i.x[k] = p->x[k]; i.v[k] = p->v[k]; }
    i.s_a = i.s_j = i.s_phi = 40;
    i.id = p->id;
    return i;
}

int main(void) {
    test_name_ = "test_force";
    nbm_cfg_default(&c);
    const uint64_t T = UINT64_C(1) << c.time_frac;
    const double eps2 = 1.0 / 4096;
    nbm_jrec_t J[N];
    memset(J, 0, sizeof J);
    for (int i = 0; i < N; i++) {
        for (int k = 0; k < 3; k++) {
            J[i].x[k] = llrint(ldexp(U(), c.pos_frac));
            J[i].v[k] = S(U()); J[i].a[k] = S(U()); J[i].jk[k] = S(4 * U());
        }
        J[i].m = S((1.5 + U()) / N);
        J[i].t = 3 * T;
    }

    printf("-- nbm_predict_j\n");
    int bad = 0;
    for (int i = 0; i < N; i++) {
        nbm_jpred_t p;
        nbm_predict_j(&c, &J[i], (uint16_t)i, 3 * T, &p);
        bad += memcmp(p.x, J[i].x, sizeof p.x) || memcmp(p.v, J[i].v, sizeof p.v) || p.m != J[i].m || p.id != i;
    }
    CHECK(bad == 0, "dt = 0: output is bit-exactly the input (%d wrong)", bad);
    double ex = 0, ev = 0;
    for (int i = 0; i < N; i++) {
        double h = ldexp(1.0, -3 - i % 8);
        nbm_jpred_t p;
        nbm_predict_j(&c, &J[i], (uint16_t)i, 3 * T + (T >> (3 + i % 8)), &p);
        for (int k = 0; k < 3; k++) {
            double v = D(J[i].v[k]), a = D(J[i].a[k]), j = D(J[i].jk[k]);
            ex = fmax(ex, fabs(X(p.x[k] - J[i].x[k]) - h * (v + h * (a / 2 + h * j / 6))) / h);
            ev = fmax(ev, fabs(D(p.v[k]) - (v + h * (a + h * j / 2))));
        }
    }
    CHECK(ex < 4e-5, "x_p - x against double: max error/dt = %.1e < 4e-5", ex);
    CHECK(ev < 4e-5, "v_p against double: max error = %.1e < 4e-5", ev);

    printf("-- nbm_pair\n");
    nbm_jpred_t P[N];
    for (int i = 0; i < N; i++) nbm_predict_j(&c, &J[i], (uint16_t)i, 3 * T, &P[i]);
    double wa = 0, wj = 0, wp = 0, wr = 0; int mb = 0, anti = 0, shift = 0;
    for (int i = 0; i < N; i++) {
        nbm_ipart_t I = ip_of(&P[i]);
        for (int j = 0; j < N; j++) {
            nbm_contrib_t o;
            memset(&o, 0xAA, sizeof o);
            nbm_pair(&c, &I, &P[j], S(eps2), &o);
            if (i == j) {
                mb += !o.masked || o.mu || o.a[0] || o.a[1] || o.a[2] || o.jk[0] || o.jk[1] || o.jk[2];
                continue;
            }
            mb += o.masked != 0;
            double r[3], v[3], r2 = eps2, rv = 0, m = D(P[j].m), ga[3], gj[3], ra[3], rj[3];
            for (int k = 0; k < 3; k++) { r[k] = X(P[j].x[k] - P[i].x[k]); v[k] = D(P[j].v[k]) - D(P[i].v[k]); r2 += r[k] * r[k]; rv += r[k] * v[k]; }
            double r3 = r2 * sqrt(r2);
            for (int k = 0; k < 3; k++) {
                ra[k] = m * r[k] / r3; rj[k] = m * (v[k] - 3 * rv / r2 * r[k]) / r3;
                ga[k] = D(o.a[k]); gj[k] = D(o.jk[k]);
            }
            wa = fmax(wa, err3(ga, ra)); wj = fmax(wj, err3(gj, rj));
            wp = fmax(wp, fabs(D(o.mu) * sqrt(r2) / m - 1)); wr = fmax(wr, fabs(D(o.r2) / r2 - 1));

            nbm_jpred_t Q = P[i]; Q.m = P[j].m;              // same pair from the other side
            nbm_ipart_t K = ip_of(&P[j]); nbm_contrib_t q;
            nbm_pair(&c, &K, &Q, S(eps2), &q);
            for (int k = 0; k < 3; k++) anti += D(q.a[k]) != -D(o.a[k]) || D(q.jk[k]) != -D(o.jk[k]);

            nbm_ipart_t I2 = I; nbm_jpred_t P2 = P[j];       // both moved by the same vector
            for (int k = 0; k < 3; k++) { I2.x[k] += INT64_C(123456789012345) * (k + 1); P2.x[k] += INT64_C(123456789012345) * (k + 1); }
            nbm_pair(&c, &I2, &P2, S(eps2), &q);
            shift += memcmp(q.a, o.a, sizeof q.a) || q.r2 != o.r2;
        }
    }
    CHECK(mb == 0, "self pair: masked = 1 and all contributions 0 (%d wrong)", mb);
    CHECK(wr < 1e-4, "r2: max relative error %.1e < 1e-4", wr);
    CHECK(wp < 1e-4, "mu = m/r: max relative error %.1e < 1e-4", wp);
    CHECK(wa < 2e-4, "acceleration: max relative error %.1e < 2e-4", wa);
    CHECK(wj < 1e-3, "jerk: max relative error %.1e < 1e-3", wj);
    CHECK(anti == 0, "pair (j,i) gives exactly the opposite sign of (i,j) (%d wrong)", anti);
    CHECK(shift == 0, "same bits when both bodies are moved by the same vector (%d wrong)", shift);

    printf("-- nbm_force_block\n");
    nbm_ipart_t I[N]; nbm_result_t R[N];
    for (int i = 0; i < N; i++) I[i] = ip_of(&P[i]);
    nbm_force_block(&c, J, N, I, N, 3 * T, S(eps2), R);
    double fa = 0, fj = 0, fp = 0; int nnbad = 0, ovf = 0;
    for (int i = 0; i < N; i++) {
        double A[3] = { 0 }, Jk[3] = { 0 }, phi = 0, best = 1e300, ga[3], gj[3]; int nn = -1;
        for (int j = 0; j < N; j++) {
            if (j == i) continue;
            double r[3], v[3], r2 = eps2, rv = 0, m = D(P[j].m);
            for (int k = 0; k < 3; k++) { r[k] = X(P[j].x[k] - P[i].x[k]); v[k] = D(P[j].v[k]) - D(P[i].v[k]); r2 += r[k] * r[k]; rv += r[k] * v[k]; }
            for (int k = 0; k < 3; k++) { A[k] += m * r[k] / (r2 * sqrt(r2)); Jk[k] += m * (v[k] - 3 * rv / r2 * r[k]) / (r2 * sqrt(r2)); }
            phi -= m / sqrt(r2);
            if (r2 < best) { best = r2; nn = j; }
        }
        for (int k = 0; k < 3; k++) { ga[k] = ldexp((double)R[i].a[k], -40); gj[k] = ldexp((double)R[i].jk[k], -40); }
        fa = fmax(fa, err3(ga, A)); fj = fmax(fj, err3(gj, Jk));
        fp = fmax(fp, fabs(ldexp((double)R[i].phi, -40) / phi - 1));
        nnbad += R[i].nn_id != nn; ovf |= R[i].ovf;
    }
    CHECK(fa < 5e-4, "sum of accelerations: max relative error %.1e < 5e-4", fa);
    CHECK(fj < 5e-3, "sum of jerks: max relative error %.1e < 5e-3", fj);
    CHECK(fp < 1e-4, "potential (negative!): max relative error %.1e < 1e-4", fp);
    CHECK(nnbad == 0 && ovf == 0, "nearest neighbour ok, no overflow flags");

    nbm_jrec_t Jr[N]; nbm_ipart_t Ir[N]; nbm_result_t Rr[N];  // reversed order of bodies j
    for (int i = 0; i < N; i++) { Jr[i] = J[N - 1 - i]; Ir[i] = I[N - 1 - i]; Ir[i].id = (uint16_t)i; }
    nbm_force_block(&c, Jr, N, Ir, N, 3 * T, S(eps2), Rr);
    int perm = 0;
    for (int i = 0; i < N; i++)
        perm += memcmp(Rr[i].a, R[N - 1 - i].a, sizeof R[0].a) || memcmp(Rr[i].jk, R[N - 1 - i].jk, sizeof R[0].jk) || Rr[i].phi != R[N - 1 - i].phi;
    CHECK(perm == 0, "sums do not depend on the order of bodies j, to the bit (%d wrong)", perm);
    CHECK(R[0].a[0] != 0 && R[0].phi != 0, "sums are not zero");

    nbm_force_block(&c, J, 1, I, 1, 3 * T, S(eps2), Rr);
    CHECK(!Rr[0].a[0] && !Rr[0].phi && !Rr[0].ovf && Rr[0].nn_id == 0xFFFF, "N = 1: everything is 0, no neighbour (0xFFFF)");

    // every contribution fits, but the sum of N-1 of them does not
    nbm_jrec_t H[N]; memset(H, 0, sizeof H);
    for (int i = 1; i < N; i++) { H[i].x[0] = INT64_C(1) << c.pos_frac; H[i].m = S(1.0); }
    nbm_ipart_t h; memset(&h, 0, sizeof h); h.s_a = 61; h.s_j = 40; h.s_phi = 40;
    nbm_force_block(&c, H, N, &h, 1, 0, 0, Rr);
    CHECK(Rr[0].ovf == 1, "scale of a too big: ovf = %d (expected 1: only the bit for a)", Rr[0].ovf);
    h.s_a = 40; h.s_phi = 61;
    nbm_force_block(&c, H, N, &h, 1, 0, 0, Rr);
    CHECK(Rr[0].ovf == 4, "scale of phi too big: ovf = %d (expected 4)", Rr[0].ovf);
    h.s_a = 80; h.s_phi = 40;
    nbm_force_block(&c, H, N, &h, 1, 0, 0, Rr);
    CHECK(Rr[0].ovf == 1, "one contribution alone does not fit: ovf = %d (expected 1)", Rr[0].ovf);
    return check_done(test_name_);
}