#include <math.h>
#include "../include/nbm.h"

static inline uint32_t mask(int bits) { return (bits >= 32) ? 0xFFFFFFFFu : ((1u << bits) - 1u); }

static sf_t norm_round(const nbm_cfg_t *c, unsigned sign, uint64_t mag, int e) {
    if (mag == 0) return 0;

    int M = c->sf_man_bits;
    int p = 63 - fx_clz64(mag);
    int s = p - M;
    uint64_t q;

    if (s > 0) {
        q = mag >> s;
        uint64_t r = mag & ((UINT64_C(1) << s) - 1);
        uint64_t h = UINT64_C(1) << (s - 1);
        if (r > h || (r == h && (q & 1)))
            q++;
        if (q >> (M + 1)) {
            p++;
        }
    } else {
        q = mag << (-s);
    }

    int ex = p + e + c->sf_bias;
    unsigned emax = mask(c->sf_exp_bits);
    if (ex <= 0) return 0;
    if (ex > (int)emax) return sf_pack(c, sign, emax, mask(M));

    return sf_pack(c, sign, (unsigned)ex, (uint32_t)(q & mask(M)));
}

sf_t sf_pack(const nbm_cfg_t *c, unsigned sign, unsigned exp, uint32_t man) {
    return ((sf_t)(sign & 1u) << (c->sf_exp_bits + c->sf_man_bits)) | ((sf_t)(exp & mask(c->sf_exp_bits)) << c->sf_man_bits) | (man & mask(c->sf_man_bits));
}

void sf_unpack(const nbm_cfg_t *c, sf_t a, unsigned *sign, unsigned *exp, uint32_t *man) {
    *man = a & mask(c->sf_man_bits);
    *exp = (a >> c->sf_man_bits) & mask(c->sf_exp_bits);
    *sign = (a >> (c->sf_exp_bits + c->sf_man_bits)) & 1u;
}

double sf_to_double(const nbm_cfg_t *c, sf_t a) {
    unsigned s, e; 
    uint32_t m;
    sf_unpack(c, a, &s, &e, &m);
    if (e == 0) return s ? -0.0 : 0.0;      
    double sig = 1.0 + ldexp((double)m, -c->sf_man_bits);
    double v = ldexp(sig, (int)e - c->sf_bias);
    return s ? -v : v;
}

sf_t sf_from_double(const nbm_cfg_t *c, double x) {
    if (x == 0.0 || isnan(x)) return 0;

    unsigned sign = (x < 0.0) ? 1u : 0u;
    double ax = fabs(x);
    if (isinf(ax))
        return sf_pack(c, sign, mask(c->sf_exp_bits), mask(c->sf_man_bits));

    int ef;
    double f = frexp(ax, &ef);
    uint64_t mag = (uint64_t)ldexp(f, 53);
    return norm_round(c, sign, mag, ef - 53);
}

sf_t sf_neg(const nbm_cfg_t *c, sf_t a) {
    return a ^ ((sf_t)1u << (c->sf_exp_bits + c->sf_man_bits));
}

sf_t sf_mul(const nbm_cfg_t *c, sf_t a, sf_t b) {
    unsigned sa, ea, sb, eb;
    uint32_t ma, mb;
    sf_unpack(c, a, &sa, &ea, &ma);
    sf_unpack(c, b, &sb, &eb, &mb);

    if (ea == 0 || eb == 0) return 0;

    int M = c->sf_man_bits;
    uint64_t siga = (UINT64_C(1) << M) | ma;
    uint64_t sigb = (UINT64_C(1) << M) | mb;
    int e = (int)ea + (int)eb - 2 * c->sf_bias - 2 * M;
    return norm_round(c, sa ^ sb, siga * sigb, e);
}

sf_t sf_add(const nbm_cfg_t *c, sf_t a, sf_t b) {
    uint32_t abs_mask = mask(c->sf_exp_bits + c->sf_man_bits);
    if ((a & abs_mask) < (b & abs_mask)) { sf_t t = a; a = b; b = t; }
    
    unsigned sa, ea, sb, eb;
    uint32_t ma, mb;
    sf_unpack(c, a, &sa, &ea, &ma);
    sf_unpack(c, b, &sb, &eb, &mb);

    if (ea == 0) return 0;
    if (eb == 0) return a;

    int M = c->sf_man_bits;
    int g = M + 3;

    uint64_t A = ((UINT64_C(1) << M) | ma) << g;
    uint64_t B = ((UINT64_C(1) << M) | mb) << g;

    int d = (int)ea - (int)eb;
    if (d > 63) {
        B = 1;
    } else if (d > 0) {
        uint64_t lost = B & ((UINT64_C(1) << d) - 1);
        B = (B >> d) | (lost != 0);
    }

    uint64_t mag = (sa == sb) ? A + B : A - B;

    int e = (int)ea - c->sf_bias - M - g;
    return norm_round(c, sa, mag, e);
}

sf_t sf_from_fixed(const nbm_cfg_t *c, int64_t x, int frac) {
    if (x == 0) return 0;
    unsigned sign = (x < 0) ? 1u : 0u;
    uint64_t mag  = (x < 0) ? (UINT64_C(0) - (uint64_t)x) : (uint64_t)x;
    return norm_round(c, sign, mag, -frac);
}

int64_t sf_to_fixed(const nbm_cfg_t *c, sf_t a, int scale, int *ovf) {
    if (ovf) *ovf = 0;

    unsigned s, e;
    uint32_t m;
    sf_unpack(c, a, &s, &e, &m);
    if (e == 0) return 0;

    int M = c->sf_man_bits;
    uint64_t sig = (UINT64_C(1) << M) | m;
    int sh = (int)e - c->sf_bias - M + scale;

    if (sh <= 0) {
        if (sh <= -64) return 0;
        int64_t q = fx_shr_rne((int64_t)sig, -sh);
        return s ? -q : q;
    }

    int top = M + sh;
    if (top < 63) {
        int64_t q = (int64_t)(sig << sh);
        return s ? -q : q;
    }
    if (top == 63 && s && m == 0) {
        return INT64_MIN;
    }

    if (ovf) *ovf = 1;
    return s ? INT64_MIN : INT64_MAX;
}
