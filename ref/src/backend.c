#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../include/nbody.h"
#include "../../model/include/nbm.h"

static int ref_init(backend_t *be, const system_t *s) { (void)be; (void)s; return 0; }
static int ref_load_j(backend_t *be, const system_t *s, const int *id, int cnt) { (void)be; (void)s; (void)id; (void)cnt; return 0; } 

static int ref_force(backend_t *be, const system_t *s, uint64_t t_now, const int *id, double (*xi)[3], double (*vi)[3], int n_act, force_out_t *out) {
    // todo
    (void)be; (void)s; (void)t_now; (void)id; (void)xi; (void)vi;
    memset(out, 0, sizeof(*out) * (size_t)n_act);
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
