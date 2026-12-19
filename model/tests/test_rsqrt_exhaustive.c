#include <math.h>
#include <stdio.h>
#include "nbm.h"

int main(void)
{
    nbm_cfg_t c;
    nbm_cfg_default(&c);

    const double limit = ldexp(1.0, -c.sf_man_bits);   // TODO
    double worst = 0.0; sf_t worst_in = 0;
    unsigned exps[2] = { (unsigned)c.sf_bias, (unsigned)c.sf_bias + 1 };

    for (int p = 0; p < 2; p++) {
        for (uint32_t m = 0; m < (1u << c.sf_man_bits); m++) {
            sf_t in = sf_pack(&c, 0, exps[p], m);
            double x = sf_to_double(&c, in);
            double y = sf_to_double(&c, nbm_rsqrt(&c, in));
            double ref = 1.0 / sqrt(x);
            double rel = fabs(y - ref) / ref;
            if (rel > worst) { worst = rel; worst_in = in; }
        }
    }
    printf("rsqrt: max rel err = %.3e (2^%.2f) at input 0x%08x, limit %.3e\n",
           worst, log2(worst > 0 ? worst : 1e-300), worst_in, limit);
    if (worst > limit) { printf("FAIL\n"); return 1; }
    printf("PASS\n");
    return 0;
}
