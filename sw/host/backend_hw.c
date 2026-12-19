#include <stdlib.h>
#include <string.h>
#include "nbody.h"
#include "nbhw.h"

typedef struct {
    nbhw_t hw;
    // todo
} hw_priv_t;

static int hw_init(backend_t *be, const system_t *s)
{
    hw_priv_t *p = calloc(1, sizeof *p);
    be->priv = p;
    if (nbhw_open(&p->hw, "/dev/uio0", 0x1000) || nbhw_check(&p->hw)) return -1;
    (void)s;
    return 0;
}

static int hw_load_j(backend_t *be, const system_t *s, const int *id, int cnt) {
    // todo
    (void)be; (void)s; (void)id; (void)cnt;
    return 0;
}

static int hw_force(backend_t *be, const system_t *s, uint64_t t_now, const int *id, double (*xi)[3], double (*vi)[3], int n_act, force_out_t *out) {
    // todo
    (void)be; (void)s; (void)t_now; (void)id; (void)xi; (void)vi;
    memset(out, 0, sizeof(*out) * (size_t)n_act);
    return 0;
}

static void hw_fini(backend_t *be) {
    hw_priv_t *p = be->priv;
    if (p) { nbhw_close(&p->hw); free(p); }
    be->priv = NULL;
}

backend_t *backend_hw(void) {
    static backend_t be = { "hw", hw_init, hw_load_j, hw_force, hw_fini, NULL };
    return &be;
}