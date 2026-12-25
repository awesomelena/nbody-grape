#include <string.h>
#include "../include/nbm.h"

static int acc_add (const nbm_cfg_t *c, int64_t *acc, sf_t val, int scale) {
    int conv_ovf = 0;
    int64_t d    = sf_to_fixed(c, val, scale, &conv_ovf);
    int64_t prev = *acc;
    int64_t sum  = fx_add_wrap(prev, d);
    *acc = sum;

    int add_ovf = ((prev ^ sum) & (d ^ sum)) < 0;
    return conv_ovf || add_ovf;
}

void nbm_force_block(const nbm_cfg_t *c, const nbm_jrec_t *jmem, int n, const nbm_ipart_t *ip, int n_act, uint64_t t_now, sf_t eps2, nbm_result_t *out) {
    for (int a = 0; a < n_act; a++) {
        memset(&out[a], 0, sizeof out[a]);
        out[a].nn_id = 0xFFFF;
    }
    for (int jj = 0; jj < n; jj++) {
        nbm_jpred_t jp;
        nbm_predict_j(c, &jmem[jj], (uint16_t)jj, t_now, &jp);
        for (int a = 0; a < n_act; a++) {
            nbm_contrib_t ct;
            nbm_pair(c, &ip[a], &jp, eps2, &ct);
            if (ct.masked)
                continue;

            for (int k = 0; k < 3; k++) {
                if (acc_add(c, &out[a].a[k],  ct.a[k],  ip[a].s_a))
                    out[a].ovf |= 1;
                if (acc_add(c, &out[a].jk[k], ct.jk[k], ip[a].s_j))
                    out[a].ovf |= 2;
            }
            if (acc_add(c, &out[a].phi, sf_neg(c, ct.mu), ip[a].s_phi))
                out[a].ovf |= 4;

            if (out[a].nn_id == 0xFFFF || ct.r2 < out[a].nn_r2) {
                out[a].nn_id = jp.id;
                out[a].nn_r2 = ct.r2;
            }
        }
    }
}
