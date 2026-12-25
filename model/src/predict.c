#include "../include/nbm.h"

void nbm_predict_j(const nbm_cfg_t *c, const nbm_jrec_t *j, uint16_t id, uint64_t t_now, nbm_jpred_t *out) {
    out->m = j->m;
    out->id = id;

    int64_t dt_fx = (int64_t)(t_now - j->t);
    if (dt_fx == 0) {
        for (int i = 0; i < 3; i++) {
            out->x[i] = j->x[i];
            out->v[i] = j->v[i];
        }
        return;
    }

    sf_t dt    = sf_from_fixed(c, dt_fx, c->time_frac);
    sf_t half  = sf_from_double(c, 0.5);
    sf_t sixth = sf_from_double(c, 1.0 / 6.0);

    for (int i = 0; i < 3; i++) {
        sf_t vk = j->v[i];
        sf_t ak = j->a[i];
        sf_t jk = j->jk[i];

        sf_t a_half  = sf_mul(c, ak, half);
        sf_t jk_half = sf_mul(c, jk, half);
        sf_t jk_six  = sf_mul(c, jk, sixth);

        sf_t dx = sf_add(c, a_half, sf_mul(c, dt, jk_six));
        dx = sf_add(c, vk, sf_mul(c, dt, dx));
        dx = sf_mul(c, dt, dx);

        sf_t dv = sf_add(c, ak, sf_mul(c, dt, jk_half));
        dv = sf_mul(c, dt, dv);

        int ovf = 0;
        int64_t dx_fx = sf_to_fixed(c, dx, c->pos_frac, &ovf);
        (void)ovf;

        out->x[i] = (int64_t)((uint64_t)j->x[i] + (uint64_t)dx_fx);
        out->v[i] = sf_add(c, vk, dv);
    }
}