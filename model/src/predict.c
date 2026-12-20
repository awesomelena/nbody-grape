#include "../include/nbm.h"

void nbm_predict_j(const nbm_cfg_t *c, const nbm_jrec_t *j, uint16_t id, uint64_t t_now, nbm_jpred_t *out) {
    // todo
    (void)c; (void)t_now;
    for (int k = 0; k < 3; k++) { out->x[k] = j->x[k]; out->v[k] = j->v[k]; }
    out->m = j->m;
    out->id = id;
}
