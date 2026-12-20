#include <stdlib.h>
#include <string.h>
#include "../include/nbody.h"
#include "../include/external.h"

int integ_init(integ_t *it, system_t *s, backend_t *be, const struct ext *ext) {
    memset(it, 0, sizeof *it);
    it->s = s; it->be = be; it->ext = ext;
    // todo
    return -1;
}

int integ_block(integ_t *it) {
    // todo
    (void)it;
    return 0;
}

int integ_run(integ_t *it, uint64_t t_end) {
    // todo
    (void)it; (void)t_end;
    return 0;
}

void integ_shared_step(integ_t *it, uint64_t dt) {
    // todo
    (void)it; (void)dt;
}

void integ_free(integ_t *it) {
    if (it->q) sched_destroy(it->q);
    if (it->be && it->be->fini) it->be->fini(it->be);
    free(it->active); free(it->xi); free(it->vi); free(it->out);
    memset(it, 0, sizeof *it);
}