#include <string.h>
#include "check.h"
#include "../include/nbody.h"

#define N 256

static void setup(system_t *s) {
    *s = (system_t){ 0 };
    s->eps2 = 1.0 / (128.0 * 128.0);
    s->eta = 0.02; s->eta_s = 0.01;
    s->dt_min = T_UNIT >> 30; s->dt_max = T_UNIT >> 4;
    ic_plummer(s, N, 7);
}

int main(void) {
    test_name_ = "test_cluster";
    system_t s; integ_t it; double kin, pot;
    setup(&s);
    REQUIRE(s.n == N && s.b, "ic_plummer allocates N bodies");
    double E0 = diag_energy(&s, &kin, &pot);
    REQUIRE(E0 < 0, "E0 < 0");
    REQUIRE(integ_init(&it, &s, backend_ref(), NULL) == 0, "integ_init returns 0");

    int bad_init = 0;
    for (int i = 0; i < N; i++) {
        uint64_t dt = s.b[i].dt;
        if (s.b[i].t != 0 || !dt || (dt & (dt - 1)) || dt < s.dt_min || dt > s.dt_max) bad_init++;
    }
    CHECK(bad_init == 0, "after integ_init: t_i = 0, dt_i power of 2 in [dt_min, dt_max] (%d invalid)", bad_init);

    printf("-- blocks up to t = 1, invariants after each block\n");
    long blocks = 0, viol = 0, nonmono = 0, total_act = 0;
    uint64_t tprev = s.t_now;
    while (s.t_now < T_UNIT && blocks < 2000000) {
        int n_act = integ_block(&it);
        REQUIRE(n_act > 0, "integ_block returns > 0 active (block %ld)", blocks);
        blocks++; total_act += n_act;
        if (s.t_now <= tprev) nonmono++;
        tprev = s.t_now;
        for (int i = 0; i < N; i++) {
            const body_t *b = &s.b[i];
            uint64_t dt = b->dt;
            if (!dt || (dt & (dt - 1)) || dt < s.dt_min || dt > s.dt_max) viol++;
            else if (b->t % dt) viol++;            
            else if (b->t > s.t_now || b->t + dt <= s.t_now) viol++; 
        }
    }
    printf("        %ld blocks, average %.1f active bodies per block\n", blocks, blocks ? (double)total_act / blocks : 0.0);
    CHECK(nonmono == 0, "t_now strictly increases from block to block");
    CHECK(viol == 0, "invariants of the arrangement (power of two, t_i divisible by dt_i, t_i <= t_now < t_i + dt_i): %ld violations", viol);
    CHECK(s.t_now == T_UNIT, "last block is exactly at t = 1");
    int unsync = 0;
    for (int i = 0; i < N; i++) unsync += (s.b[i].t != T_UNIT);
    CHECK(unsync == 0, "all bodies synchronized at t = 1 (%d are not)", unsync);
    CHECK(it.n_blocks == (uint64_t)blocks && it.n_force == (uint64_t)total_act, "statistics of integ_t (n_blocks, n_force) match");
    double E = diag_energy(&s, &kin, &pot), dE = fabs((E - E0) / E0);
    CHECK(dE < 1e-6, "energy error up to t = 1: %.2e (< 1e-6)", dE);

    printf("-- integ_run gives same bits as loop integ_block\n");
    system_t s2; integ_t it2;
    setup(&s2);
    REQUIRE(integ_init(&it2, &s2, backend_ref(), NULL) == 0, "integ_init (second call)");
    integ_run(&it2, T_UNIT);
    double dx = 0;
    for (int i = 0; i < N; i++)
        for (int d = 0; d < 3; d++) dx = fmax(dx, fabs(s2.b[i].x[d] - s.b[i].x[d]));
    CHECK(s2.t_now == T_UNIT, "integ_run reaches t = 1");
    CHECK(dx == 0.0, "same positions (max difference %.1e)", dx);
    CHECK(it2.n_blocks == it.n_blocks, "same number of blocks (%llu i %llu)", (unsigned long long)it2.n_blocks, (unsigned long long)it.n_blocks);

    integ_free(&it); integ_free(&it2); free(s.b); free(s2.b);
    return check_done(test_name_);
}