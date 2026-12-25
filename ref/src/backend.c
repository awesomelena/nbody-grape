#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>
#include "../include/nbody.h"
#include "../../model/include/nbm.h"

static int ref_init(backend_t *be, const system_t *s) { (void)be; (void)s; return 0; }
static int ref_load_j(backend_t *be, const system_t *s, const int *id, int cnt) { (void)be; (void)s; (void)id; (void)cnt; return 0; } 

static int ref_force(backend_t *be, const system_t *s, uint64_t t_now, const int *id, double (*xi)[3], double (*vi)[3], int n_act, force_out_t *out) {
    (void)be;
    if (n_act <= 0) return 0;

    int n = s->n;
    double eps2 = s->eps2;

    double (*xp)[3] = malloc((size_t)n * sizeof *xp);
    double (*vp)[3] = malloc((size_t)n * sizeof *vp);
    if (!xp || !vp) {
        free(xp);
        free(vp);
        return -1;
    }

    for (int j = 0; j < n; j++) {
        hermite_predict(&s->b[j], t_now, xp[j], vp[j]);
    }

    for (int a = 0; a < n_act; a++) {
        int jmbg = id[a];
        double xi0 = xi[a][0], xi1 = xi[a][1], xi2 = xi[a][2];
        double vi0 = vi[a][0], vi1 = vi[a][1], vi2 = vi[a][2];

        double ax = 0.0, ay = 0.0, az = 0.0;
        double jx = 0.0, jy = 0.0, jz = 0.0;
        double phi = 0.0;
        int nn = -1;
        double nn_r2 = 0.0;

        for (int j = 0; j < n; j++) {
            if (j == jmbg) continue;

            double rx = xp[j][0] - xi0;
            double ry = xp[j][1] - xi1;
            double rz = xp[j][2] - xi2;

            double vx = vp[j][0] - vi0;
            double vy = vp[j][1] - vi1;
            double vz = vp[j][2] - vi2;

            double r2 = rx * rx + ry * ry + rz * rz + eps2;
            double rinv = 1.0 / sqrt(r2);
            double rinv3 = rinv * rinv * rinv;
            double rv = (rx * vx + ry * vy + rz * vz) / r2;

            double mj = s->b[j].m;
            double mr3 = mj * rinv3;

            ax += mr3 * rx;
            ay += mr3 * ry;
            az += mr3 * rz;

            jx += mr3 * (vx - 3.0 * rv * rx);
            jy += mr3 * (vy - 3.0 * rv * ry);
            jz += mr3 * (vz - 3.0 * rv * rz);

            phi -= mj * rinv;

            if (nn < 0 || r2 < nn_r2) {
                nn_r2 = r2;
                nn = j;
            }
        }

        out[a].a[0] = ax;  out[a].a[1] = ay;  out[a].a[2] = az;
        out[a].jk[0] = jx; out[a].jk[1] = jy; out[a].jk[2] = jz;
        out[a].phi = phi;
        out[a].nn = nn;
        out[a].nn_r2 = nn_r2;
        out[a].ovf = 0;
    }

    free(xp);
    free(vp);
    return 0;
}

static void ref_fini(backend_t *be) { (void)be; }

backend_t *backend_ref(void) {
    static backend_t be = { "ref", ref_init, ref_load_j, ref_force, ref_fini, NULL };
    return &be;
}

static double max3_abs (const double v[3]) {
    double m  = fabs(v[0]);
    double m1 = fabs(v[1]);
    double m2 = fabs(v[2]);
    if (m1 > m) m = m1;
    if (m2 > m) m = m2;
    return m;
}

static int pick_scale(const nbm_cfg_t *c, double mag) {
    assert(isfinite(mag));
    if (mag == 0.0) return 40;
    int e;
    frexp(mag, &e);
    return 63 - c->acc_guard - e;
}

typedef struct {
    nbm_cfg_t cfg;
    nbm_jrec_t *jmem;  
    int n;
} model_priv_t;

static int model_init(backend_t *be, const system_t *s) {
    if (s->n >= 0xFFFF) return -1;
    model_priv_t *p = calloc(1, sizeof *p);
    if (!p) return -1;
    nbm_cfg_default(&p->cfg);
  
    const char *e = getenv("NBM_MAN_BITS");
    if (e) p->cfg.sf_man_bits = atoi(e);
    e = getenv("NBM_RSQRT_INDEX_BITS");
    if (e) p->cfg.rsqrt_index_bits = atoi(e);
    p->n = s->n;
    p->jmem = calloc((size_t)s->n, sizeof *p->jmem);
    if (!p->jmem) { free(p); return -1; }
    be->priv = p;
    return 0;
}

static int model_load_j(backend_t *be, const system_t *s, const int *id, int cnt) {
    model_priv_t *p = be->priv;
    const nbm_cfg_t *c = &p->cfg;

    for (int q = 0; q < cnt; q++) {
        int d = id[q];
        const body_t *b = &s->b[d];
        nbm_jrec_t *j = &p->jmem[d];

        for (int k = 0; k < 3; k++) {
            j->x[k]  = llrint(ldexp(b->x[k], c->pos_frac));
            j->v[k]  = sf_from_double(c, b->v[k]);
            j->a[k]  = sf_from_double(c, b->a[k]);
            j->jk[k] = sf_from_double(c, b->jk[k]);
        }
        j->m = sf_from_double(c, b->m);
        j->t = b->t;
    }
    return 0;
}

static int model_force(backend_t *be, const system_t *s, uint64_t t_now, const int *id, double (*xi)[3], double (*vi)[3], int n_act, force_out_t *out) {
    if (n_act <= 0) return 0;

    model_priv_t *p = be->priv;
    const nbm_cfg_t *c = &p->cfg;

    nbm_ipart_t  *ip  = malloc((size_t)n_act * sizeof *ip);
    nbm_result_t *res = malloc((size_t)n_act * sizeof *res);
    if (!ip || !res) {
        free(ip);
        free(res);
        return -1;
    }

    for (int q = 0; q < n_act; q++) {
        int i = id[q];
        const body_t *b = &s->b[i];

        for (int k = 0; k < 3; k++) {
            ip[q].x[k] = llrint(ldexp(xi[q][k], c->pos_frac));
            ip[q].v[k] = sf_from_double(c, vi[q][k]);
        }
        ip[q].id    = (uint16_t)i;
        ip[q].s_a   = pick_scale(c, max3_abs(b->a));
        ip[q].s_j   = pick_scale(c, max3_abs(b->jk));
        ip[q].s_phi = pick_scale(c, fabs(b->phi));
    }

    sf_t eps2_sf = sf_from_double(c, s->eps2);
    nbm_force_block(c, p->jmem, p->n, ip, n_act, t_now, eps2_sf, res);

    for (int q = 0; q < n_act; q++) {
        int tries = 0;
        while (res[q].ovf != 0) {
            if (++tries > 20) {
                free(ip);
                free(res);
                return -1;
            }
            if (res[q].ovf & 1) ip[q].s_a   -= 8;
            if (res[q].ovf & 2) ip[q].s_j   -= 8;
            if (res[q].ovf & 4) ip[q].s_phi -= 8;
            nbm_force_block(c, p->jmem, p->n, &ip[q], 1, t_now, eps2_sf, &res[q]);
        }

        for (int k = 0; k < 3; k++) {
            out[q].a[k]  = ldexp((double)res[q].a[k],  -ip[q].s_a);
            out[q].jk[k] = ldexp((double)res[q].jk[k], -ip[q].s_j);
        }
        out[q].phi = ldexp((double)res[q].phi, -ip[q].s_phi);
        if (res[q].nn_id == 0xFFFF) {
            out[q].nn    = -1;
            out[q].nn_r2 = 0.0;
        } else {
            out[q].nn    = (int)res[q].nn_id;
            out[q].nn_r2 = sf_to_double(c, res[q].nn_r2);
        }
        out[q].ovf = tries;
    }

    free(ip);
    free(res);
    return 0;
}

static void model_fini(backend_t *be) {
    model_priv_t *p = be->priv;
    if (p) { free(p->jmem); free(p); }
    be->priv = NULL;
}

backend_t *backend_model(void) {
    static backend_t be = { "model", model_init, model_load_j, model_force, model_fini, NULL };
    return &be;
}