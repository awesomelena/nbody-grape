#include <stdlib.h>
#include <string.h>
#include <math.h>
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

typedef struct {
    nbm_cfg_t cfg;
    nbm_jrec_t *jmem;  
    int n;
} model_priv_t;

static int model_init(backend_t *be, const system_t *s) {
    model_priv_t *p = calloc(1, sizeof *p);
    nbm_cfg_default(&p->cfg);
  
    const char *e = getenv("NBM_MAN_BITS");
    if (e) p->cfg.sf_man_bits = atoi(e);
    e = getenv("NBM_RSQRT_INDEX_BITS");
    if (e) p->cfg.rsqrt_index_bits = atoi(e);
    p->n = s->n;
    p->jmem = calloc((size_t)s->n, sizeof *p->jmem);
    be->priv = p;
    return 0;
}

static int model_load_j(backend_t *be, const system_t *s, const int *id, int cnt) {
    // todo
    (void)be; (void)s; (void)id; (void)cnt;
    return 0;
}

static int model_force(backend_t *be, const system_t *s, uint64_t t_now, const int *id, double (*xi)[3], double (*vi)[3], int n_act, force_out_t *out) {
    // todo
    (void)be; (void)s; (void)t_now; (void)id; (void)xi; (void)vi;
    memset(out, 0, sizeof(*out) * (size_t)n_act);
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