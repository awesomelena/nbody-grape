#include "check.h"
#include "../include/nbm.h"

static uint64_t st = 1;
static uint64_t rnd(void) {
    uint64_t z = (st += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

static nbm_cfg_t c;

// independent oracle: exact value (double) -> correctly rounded sf_t
// rules: RNE, result below min normal -> 0, too big -> biggest number, every zero is +0
static sf_t want_sf(double x) {
    if (x == 0) return 0;
    int M = c.sf_man_bits, emax = (1 << c.sf_exp_bits) - 1, e;
    frexp(fabs(x), &e);
    double q = nearbyint(ldexp(fabs(x), M + 1 - e));      // integer in [2^M, 2^(M+1)]
    if (q == ldexp(1.0, M + 1)) { q /= 2; e++; }
    int ex = e - 1 + c.sf_bias;
    if (ex <= 0) return 0;
    if (ex > emax) return sf_pack(&c, x < 0, (unsigned)emax, (1u << M) - 1);
    return sf_pack(&c, x < 0, (unsigned)ex, (uint32_t)(q - ldexp(1.0, M)));
}

static sf_t rnd_sf(int elo, int ehi) {
    return sf_pack(&c, rnd() & 1, (unsigned)(elo + (int)(rnd() % (uint64_t)(ehi - elo + 1))), (uint32_t)rnd());
}
static double D(sf_t a) { return sf_to_double(&c, a); }

// counts differences, prints only the first one
typedef struct { const char *name; long n, bad; } cnt_t;
static void cmp(cnt_t *k, sf_t got, sf_t want, sf_t a, sf_t b) {
    k->n++;
    if (got == want) return;
    if (k->bad++ == 0)
        printf("     first difference in %s: a=0x%07x (%.9g) b=0x%07x (%.9g)\n"
               "       got 0x%07x (%.9g), expected 0x%07x (%.9g)\n",
               k->name, a, D(a), b, D(b), got, D(got), want, D(want));
}
#define REPORT(k) CHECK((k).bad == 0, "%s: %ld of %ld differ", (k).name, (k).bad, (k).n)

static void run(int man) {
    nbm_cfg_default(&c);
    c.sf_man_bits = man;
    int EM = (1 << c.sf_exp_bits) - 1, B = c.sf_bias;
    uint32_t MM = (1u << man) - 1;
    printf("mantissa %d bits\n", man);

    // corners
    sf_t cor[64]; int nc = 0;
    unsigned es[] = { 0, 1, 2, (unsigned)B - 1, (unsigned)B, (unsigned)B + 1, (unsigned)EM - 1, (unsigned)EM };
    for (unsigned i = 0; i < 8; i++)
        for (unsigned s = 0; s < 2; s++) {
            if (es[i] == 0) { cor[nc++] = sf_pack(&c, s, 0, 0); continue; }
            cor[nc++] = sf_pack(&c, s, es[i], 0);
            cor[nc++] = sf_pack(&c, s, es[i], 1);
            cor[nc++] = sf_pack(&c, s, es[i], MM);
        }

    cnt_t fd = { "sf_from_double", 0, 0 };
    for (int i = 0; i < nc; i++) cmp(&fd, sf_from_double(&c, D(cor[i])), want_sf(D(cor[i])), cor[i], 0);
    for (int i = 0; i < 300000; i++) {
        double x = ldexp((double)(int64_t)rnd(), (int)(rnd() % 300) - 210);
        cmp(&fd, sf_from_double(&c, x), want_sf(x), 0, 0);
        sf_t a = rnd_sf(1, EM - 1);                              // exact half between two neighbours
        double h = D(a) + (D(a) > 0 ? 1 : -1) * 0.5 * (D(sf_pack(&c, 0, (a >> man) & (unsigned)EM, 1)) - D(sf_pack(&c, 0, (a >> man) & (unsigned)EM, 0)));
        cmp(&fd, sf_from_double(&c, h), want_sf(h), a, 0);
    }
    REPORT(fd);

    cnt_t mu = { "sf_mul", 0, 0 };
    for (int i = 0; i < nc; i++) for (int j = 0; j < nc; j++)
        cmp(&mu, sf_mul(&c, cor[i], cor[j]), want_sf(D(cor[i]) * D(cor[j])), cor[i], cor[j]);
    for (int i = 0; i < 1000000; i++) {
        sf_t a = rnd_sf(1, EM), b = rnd_sf(1, EM);
        if (i & 1) { a = rnd_sf(B - 8, B + 8); b = rnd_sf(B - 8, B + 8); }
        if (i % 5 == 0) { a &= ~((1u << (man / 2 + 1)) - 1); b &= ~((1u << (man / 2)) - 1); }  // makes exact halves
        cmp(&mu, sf_mul(&c, a, b), want_sf(D(a) * D(b)), a, b);
    }
    REPORT(mu);

    cnt_t ad = { "sf_add", 0, 0 };
    for (int i = 0; i < nc; i++) for (int j = 0; j < nc; j++)
        cmp(&ad, sf_add(&c, cor[i], cor[j]), want_sf(D(cor[i]) + D(cor[j])), cor[i], cor[j]);
    for (int i = 0; i < 1000000; i++) {
        int e = 30 + (int)(rnd() % (uint64_t)(EM - 60));
        sf_t a = rnd_sf(e, e), b = rnd_sf(e - 3 * (i % 10), e);  // exponents close enough to interact
        if (i % 7 == 0) b = sf_neg(&c, a) ^ (sf_t)(rnd() & 3);   // almost total cancellation
        if (i & 1) { sf_t t = a; a = b; b = t; }
        cmp(&ad, sf_add(&c, a, b), want_sf(D(a) + D(b)), a, b);
    }
    REPORT(ad);

    int nz = 0;
    for (int i = 0; i < 1000; i++) { sf_t a = rnd_sf(1, EM); nz += sf_add(&c, a, sf_neg(&c, a)) != 0; }
    CHECK(nz == 0, "a + (-a) == +0 (all bits zero)");

    cnt_t ff = { "sf_from_fixed", 0, 0 };
    int64_t sp[] = { 0, 1, -1, INT64_MAX, INT64_MIN, INT64_MIN + 1, INT64_C(1) << 48, -(INT64_C(1) << 48) };
    for (int i = 0; i < 500008; i++) {
        int64_t x = i < 8 ? sp[i] : (int64_t)rnd() >> (rnd() % 63);
        uint64_t u = x < 0 ? 0 - (uint64_t)x : (uint64_t)x;
        double d = u < (UINT64_C(1) << 53) ? (double)u          // exact, else keep sticky bit
                 : ldexp((double)((u >> 11) | ((u & 0x7FF) != 0)), 11);
        d = ldexp(x < 0 ? -d : d, -c.pos_frac);
        ff.n++;
        sf_t g = sf_from_fixed(&c, x, c.pos_frac), w = want_sf(d);
        if (g != w && ff.bad++ == 0)
            printf("     first difference in sf_from_fixed: x=%lld got 0x%07x, expected 0x%07x\n", (long long)x, g, w);
    }
    REPORT(ff);

    cnt_t tf = { "sf_to_fixed", 0, 0 };
    for (int i = 0; i < 500000; i++) {
        sf_t a = i < nc ? cor[i] : rnd_sf(B - 40, B + 40);
        int sc = i % 3 ? (int)(rnd() % 90) - 20 : 62 - (int)((a >> man) & (unsigned)EM) + B + (int)(rnd() % 4) - 1;
        double v = nearbyint(ldexp(D(a), sc)), L = ldexp(1.0, 63);
        int wo = v >= L || v < -L, go = -1;
        int64_t w = v >= L ? INT64_MAX : v < -L ? INT64_MIN : (int64_t)v;
        int64_t g = sf_to_fixed(&c, a, sc, &go);
        tf.n++;
        if ((g != w || go != wo) && tf.bad++ == 0)
            printf("     first difference in sf_to_fixed: a=0x%07x (%.9g) scale=%d\n"
                   "       got %lld ovf=%d, expected %lld ovf=%d\n", a, D(a), sc, (long long)g, go, (long long)w, wo);
    }
    REPORT(tf);
}

int main(void) {
    test_name_ = "test_sfloat";
    run(16);
    run(12);     // DSE changes mantissa at run time, so nothing can be hard-coded to 16
    run(23);
    return check_done(test_name_);
}