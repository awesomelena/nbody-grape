#include <assert.h>
#include "../include/nbm.h"
#include "../include/rsqrt_table.h"

sf_t nbm_rsqrt(const nbm_cfg_t *c, sf_t r2) {
    unsigned s, e;
    uint32_t m;
    sf_unpack(c, r2, &s, &e, &m);
    assert(s == 0 && e != 0);
    assert(c->rsqrt_index_bits == NBM_RSQRT_INDEX_BITS);

    int I = c->sf_man_bits - c->rsqrt_index_bits;   // 16 - 9 = 7

    int E = (int)e - c->sf_bias;           
    int p = E & 1;           
    uint32_t id = ((uint32_t)p << c->rsqrt_index_bits) | (m >> I);
    uint32_t frac = m & ((1u << I) - 1u); 
    uint64_t y = ((uint64_t)rsqrt_y0[id] << I) - (uint64_t)rsqrt_d[id] * frac; 

    return norm_round(c, 0, y, -(E - p) / 2 - RSQRT_TAB_FRAC - I);
}