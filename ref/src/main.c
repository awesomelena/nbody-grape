#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nbody.h"

#ifndef GIT_HASH
#define GIT_HASH "unknown"
#endif

typedef struct {
    int n; uint64_t seed; double t_end, eps, eta, eta_s, dt_out;
    const char *backend, *out;
} opts_t;

static void parse(int argc, char **argv, opts_t *o)
{
    *o = (opts_t){ .n = 256, .seed = 1, .t_end = 1.0, .eps = 1.0 / 256, .eta = 0.02,
                   .eta_s = 0.01, .dt_out = 0.125, .backend = "ref", .out = NULL };
    for (int i = 1; i + 1 < argc; i += 2) {
        if      (!strcmp(argv[i], "--n"))       o->n = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--seed"))    o->seed = strtoull(argv[i + 1], NULL, 0);
        else if (!strcmp(argv[i], "--tend"))    o->t_end = atof(argv[i + 1]);
        else if (!strcmp(argv[i], "--eps"))     o->eps = atof(argv[i + 1]);
        else if (!strcmp(argv[i], "--eta"))     o->eta = atof(argv[i + 1]);
        else if (!strcmp(argv[i], "--dtout"))   o->dt_out = atof(argv[i + 1]);
        else if (!strcmp(argv[i], "--backend")) o->backend = argv[i + 1];
        else if (!strcmp(argv[i], "--out"))     o->out = argv[i + 1];
        else { fprintf(stderr, "unknown option %s\n", argv[i]); exit(2); }
    }
}

int main(int argc, char **argv)
{
    opts_t o;
    parse(argc, argv, &o);

    backend_t *be = !strcmp(o.backend, "model") ? backend_model() : backend_ref();
#ifdef NB_HAVE_HW
    if (!strcmp(o.backend, "hw")) be = backend_hw();
#endif
    system_t s = { 0 };
    s.eps2 = o.eps * o.eps;
    s.eta = o.eta;
    s.eta_s = o.eta_s;
    ic_plummer(&s, o.n, o.seed);

    FILE *f = o.out ? fopen(o.out, "w") : stdout;
    fprintf(f, "# backend=%s n=%d seed=%llu eps=%g eta=%g git=%s\n", be->name, o.n, (unsigned long long)o.seed, o.eps, o.eta, GIT_HASH);
    fprintf(f, "t,E,dE_rel,r10,r50,r90,rc,n_blocks,n_force\n");

    be->init(be, &s);
    // todo

    // todo

    be->fini(be);
    if (f != stdout) fclose(f);
    free(s.b);
    return 0;
}
