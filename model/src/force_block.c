#include <string.h>
#include "../include/nbm.h"

void nbm_force_block(const nbm_cfg_t *c, const nbm_jrec_t *jmem, int n, const nbm_ipart_t *ip, int n_act, uint64_t t_now, sf_t eps2, nbm_result_t *out)
{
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
            // todo
            (void)ct;
        }
    }
}
