#include <stdio.h>
#include "../include/nbm.h"

static int trace_i = -1, trace_j = -1;
void nbm_trace_set(int i_id, int j_id) { trace_i = i_id; trace_j = j_id; }

void nbm_pair(const nbm_cfg_t *c, const nbm_ipart_t *i, const nbm_jpred_t *j, sf_t eps2, nbm_contrib_t *out) {
    int tr = (i->id == trace_i && j->id == trace_j);

    out->masked = (i->id == j->id);
    if (out->masked) {
        for (int k = 0; k < 3; k++) {
            out->a[k]  = 0;
            out->jk[k] = 0;
        }
        out->mu = 0;
        out->r2 = 0;
        if (tr) printf("[trace %d<-%d] masked=1\n", i->id, j->id);
        return;
    }

    sf_t dx[3], dv[3];
    for (int k = 0; k < 3; k++) {
        int64_t dxi = (int64_t)((uint64_t)j->x[k] - (uint64_t)i->x[k]);
        dx[k] = sf_from_fixed(c, dxi, c->pos_frac);
        dv[k] = sf_add(c, j->v[k], sf_neg(c, i->v[k]));
    }

    sf_t dxx = sf_mul(c, dx[0], dx[0]);
    sf_t dyy = sf_mul(c, dx[1], dx[1]);
    sf_t dzz = sf_mul(c, dx[2], dx[2]);
    sf_t r2  = sf_add(c, sf_add(c, sf_add(c, dxx, dyy), dzz), eps2);

    sf_t y   = nbm_rsqrt(c, r2);
    sf_t y2  = sf_mul(c, y, y);

    sf_t mu  = sf_mul(c, j->m, y);
    sf_t mu3 = sf_mul(c, mu, y2);

    sf_t rv = sf_add(c,
                  sf_add(c, sf_mul(c, dx[0], dv[0]), sf_mul(c, dx[1], dv[1])),
                  sf_mul(c, dx[2], dv[2]));
    sf_t al = sf_mul(c, sf_from_double(c, 3.0), sf_mul(c, rv, y2));

    for (int k = 0; k < 3; k++) {
        out->a[k]  = sf_mul(c, mu3, dx[k]);
        sf_t aldx  = sf_mul(c, al, dx[k]);
        out->jk[k] = sf_mul(c, mu3, sf_add(c, dv[k], sf_neg(c, aldx)));
    }
    out->mu = mu;
    out->r2 = r2;

    if (tr) {
        printf("[trace %d<-%d]\n", i->id, j->id);
        printf("  dx  = 0x%07x 0x%07x 0x%07x  (%.9g %.9g %.9g)\n",
               dx[0], dx[1], dx[2],
               sf_to_double(c, dx[0]), sf_to_double(c, dx[1]), sf_to_double(c, dx[2]));
        printf("  dv  = 0x%07x 0x%07x 0x%07x  (%.9g %.9g %.9g)\n",
               dv[0], dv[1], dv[2],
               sf_to_double(c, dv[0]), sf_to_double(c, dv[1]), sf_to_double(c, dv[2]));
        printf("  r2  = 0x%07x (%.9g)  y = 0x%07x (%.9g)  y2 = 0x%07x (%.9g)\n",
               r2, sf_to_double(c, r2), y, sf_to_double(c, y), y2, sf_to_double(c, y2));
        printf("  mu  = 0x%07x (%.9g)  mu3 = 0x%07x (%.9g)\n",
               mu, sf_to_double(c, mu), mu3, sf_to_double(c, mu3));
        printf("  rv  = 0x%07x (%.9g)  al = 0x%07x (%.9g)\n",
               rv, sf_to_double(c, rv), al, sf_to_double(c, al));
        printf("  a   = 0x%07x 0x%07x 0x%07x\n", out->a[0], out->a[1], out->a[2]);
        printf("  jk  = 0x%07x 0x%07x 0x%07x\n", out->jk[0], out->jk[1], out->jk[2]);
        printf("  phi = 0x%07x (%.9g)\n", out->mu, sf_to_double(c, out->mu));
    }
}