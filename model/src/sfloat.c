#include <math.h>
#include "../include/nbm.h"

static inline uint32_t mask(int bits) { return (bits >= 32) ? 0xFFFFFFFFu : ((1u << bits) - 1u); }

sf_t sf_pack(const nbm_cfg_t *c, unsigned sign, unsigned exp, uint32_t man) {
    return ((sf_t)(sign & 1u) << (c->sf_exp_bits + c->sf_man_bits)) | ((sf_t)(exp & mask(c->sf_exp_bits)) << c->sf_man_bits) | (man & mask(c->sf_man_bits));
}

void sf_unpack(const nbm_cfg_t *c, sf_t a, unsigned *sign, unsigned *exp, uint32_t *man) {
    *man = a & mask(c->sf_man_bits);
    *exp = (a >> c->sf_man_bits) & mask(c->sf_exp_bits);
    *sign = (a >> (c->sf_exp_bits + c->sf_man_bits)) & 1u;
}

double sf_to_double(const nbm_cfg_t *c, sf_t a) {
    unsigned s, e; uint32_t m;
    sf_unpack(c, a, &s, &e, &m);
    if (e == 0) return s ? -0.0 : 0.0;      
    double sig = 1.0 + ldexp((double)m, -c->sf_man_bits);
    double v = ldexp(sig, (int)e - c->sf_bias);
    return s ? -v : v;
}

sf_t sf_from_double(const nbm_cfg_t *c, double x) {
    // todo
    (void)c; (void)x;
    return NBM_TODO_SF;
}

sf_t sf_neg(const nbm_cfg_t *c, sf_t a) {
    return a ^ ((sf_t)1u << (c->sf_exp_bits + c->sf_man_bits));
}

sf_t sf_mul(const nbm_cfg_t *c, sf_t a, sf_t b) {
    (void)c; (void)a; (void)b;
    return NBM_TODO_SF;
}

sf_t sf_add(const nbm_cfg_t *c, sf_t a, sf_t b) {
    // todo
    (void)c; (void)a; (void)b;
    return NBM_TODO_SF;
}

sf_t sf_from_fixed(const nbm_cfg_t *c, int64_t x, int frac) {
    // todo
    (void)c; (void)x; (void)frac;
    return NBM_TODO_SF;
}

int64_t sf_to_fixed(const nbm_cfg_t *c, sf_t a, int scale, int *ovf) {
    // todo
    (void)c; (void)a; (void)scale;
    if (ovf) *ovf = 1;  
    return 0;
}
