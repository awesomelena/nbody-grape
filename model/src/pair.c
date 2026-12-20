#include <stdio.h>
#include "../include/nbm.h"

static int trace_i = -1, trace_j = -1;
void nbm_trace_set(int i_id, int j_id) { trace_i = i_id; trace_j = j_id; }

void nbm_pair(const nbm_cfg_t *c, const nbm_ipart_t *i, const nbm_jpred_t *j, sf_t eps2, nbm_contrib_t *out) {
    int tr = (i->id == trace_i && j->id == trace_j);

    out->masked = (i->id == j->id); 
    if (out->masked) {
        // todo
    }

    //todo
	
    (void)c; (void)eps2; (void)tr;
}
