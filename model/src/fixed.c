#include "../include/nbm.h"

void nbm_cfg_default(nbm_cfg_t *c) {
    c->sf_exp_bits = NBM_SF_EXP_BITS;
    c->sf_man_bits = NBM_SF_MAN_BITS;
    c->sf_bias = NBM_SF_BIAS;
    c->pos_frac = NBM_POS_FRAC;
    c->time_frac = NBM_TIME_FRAC;
    c->acc_guard = NBM_ACC_GUARD_BITS;
    c->rsqrt_index_bits = NBM_RSQRT_INDEX_BITS;
}

int64_t fx_shr_floor (int64_t x, int s) {
    if (s <= 0) return x;
    if (s >= 64) return (x < 0) ? -1 : 0;
    if (x >= 0) return (int64_t)((uint64_t)x >> s);
    return -(int64_t)((~(uint64_t)x) >> s) - 1;
}

int64_t fx_shr_rne (int64_t x, int s) {
    if (s <= 0) return x;
    if (s >= 64) return 0;

    int64_t q = fx_shr_floor(x, s);
    uint64_t mask = (UINT64_C(1) << s) - 1;
    uint64_t r = (uint64_t)x & mask;
    uint64_t h = UINT64_C(1) << (s - 1);

    if (r > h || (r == h && ((uint64_t)q & 1))) q++;

    return q;
}

uint64_t fx_add_wrap(uint64_t a, uint64_t b) {
    return a + b; 
}

int fx_clz64(uint64_t x) {
    if (x == 0) return 64;
    return __builtin_clzll(x);
}
