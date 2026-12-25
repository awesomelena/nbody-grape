#include "check.h"
#include "../include/nbm.h"

int main(void) {
    test_name_ = "test_rsqrt";
    nbm_cfg_t c;
    nbm_cfg_default(&c);
    int B = c.sf_bias, EM = (1 << c.sf_exp_bits) - 1;

    printf("-- exact powers of 4\n");
    int bad = 0;
    for (int k = -60; k <= 60; k++)
        bad += nbm_rsqrt(&c, sf_pack(&c, 0, (unsigned)(B + 2 * k), 0)) != sf_pack(&c, 0, (unsigned)(B - k), 0);
    CHECK(bad == 0, "rsqrt(4^k) == 2^-k, k = -60..60 (%d wrong)", bad);

    printf("-- all mantissas, both parities\n");
    double limit = ldexp(1.0, -c.sf_man_bits), worst = 0; sf_t win = 0;
    int up = 0;
    for (int p = 0; p < 2; p++) {
        sf_t prev = 0;
        for (uint32_t m = 0; m < (1u << c.sf_man_bits); m++) {
            sf_t in = sf_pack(&c, 0, (unsigned)(B + p), m), y = nbm_rsqrt(&c, in);
            double ref = 1 / sqrt(sf_to_double(&c, in)), r = fabs(sf_to_double(&c, y) - ref) / ref;
            if (r > worst) { worst = r; win = in; }
            if (m && y > prev) up++;
            prev = y;
        }
    }
    CHECK(worst <= limit, "max relative error %.3e at 0x%07x (allowed 2^-%d = %.3e)", worst, win, c.sf_man_bits, limit);
    CHECK(up == 0, "result never grows when the input grows (%d times)", up);

    printf("-- all exponents (parity of a negative exponent!)\n");
    worst = 0; win = 0;
    for (int e = 1; e <= EM; e++)
        for (uint32_t m = 0; m < (1u << c.sf_man_bits); m += 997) {
            sf_t in = sf_pack(&c, 0, (unsigned)e, m);
            double ref = 1 / sqrt(sf_to_double(&c, in)), r = fabs(sf_to_double(&c, nbm_rsqrt(&c, in)) - ref) / ref;
            if (r > worst) { worst = r; win = in; }
        }
    CHECK(worst <= limit, "max relative error %.3e at 0x%07x (allowed %.3e)", worst, win, limit);
    return check_done(test_name_);
}