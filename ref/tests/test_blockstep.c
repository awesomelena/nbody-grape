#include "check.h"
#include "../include/nbody.h"

static double lg2(uint64_t x) { return x ? log2((double)x / (double)T_UNIT) : -999; }

int main(void) {
    test_name_ = "test_blockstep";
    const uint64_t T = T_UNIT;

    printf("-- integer time\n");
    CHECK(t_from_double(1.0) == T, "t_from_double(1.0) == T_UNIT");
    CHECK(t_from_double(0.375) == 3 * (T >> 3), "t_from_double(0.375) == 3/8 T_UNIT");
    CHECK(fabs(t_to_double(t_from_double(2.71828)) - 2.71828) < 1e-12,
          "t_to_double(t_from_double(2.71828)) returns 2.71828");
    CHECK(t_floor_pow2(1.0) == T, "t_floor_pow2(1.0) == T_UNIT");
    CHECK(t_floor_pow2(0.75) == T / 2, "t_floor_pow2(0.75) == T_UNIT/2");
    CHECK(t_floor_pow2(0.0625) == (T >> 4), "t_floor_pow2(0.0625) == 2^-4");
    CHECK(t_floor_pow2(0.0624) == (T >> 5), "t_floor_pow2(0.0624) == 2^-5 (rounded down)");
    CHECK(t_floor_pow2(3.0) == 2 * T, "t_floor_pow2(3.0) == 2");
    CHECK(t_floor_pow2(ldexp(1.0, -NBM_TIME_FRAC - 1)) == 0,
          "t_floor_pow2(half time unit) == 0");

    printf("-- blk_quantize (dt_min = 2^-30, dt_max = 2^-3)\n");
    const uint64_t mn = T >> 30, mx = T >> 3;
    struct { uint64_t t, old; double want; uint64_t expect; const char *what; } c[] = {
        { 0,           0,       0.3,   T >> 3, "beginning: 0.3 -> 0.25, clamped to dt_max" },
        { 0,           0,       0.01,  T >> 7, "beginning: 0.01 -> 2^-7" },
        { 3 * (T >> 4), T >> 4, 0.01,  T >> 7, "decreasing is always allowed" },
        { 2 * (T >> 4), T >> 4, 1.0,   T >> 3, "2x increase when t is divisible by 2*dt_old" },
        { 3 * (T >> 4), T >> 4, 1.0,   T >> 4, "increase forbidden: t is not divisible by 2*dt_old" },
        { T,           T >> 6,  1.0,   T >> 5, "increase at most 2x per step" },
        { T,           T >> 3,  10.0,  T >> 3, "never above dt_max" },
        { 0,           0,       1e-30, mn,     "below dt_min -> dt_min" },
        { 5 * (T >> 4), T >> 4, 0.0625, T >> 4, "same step remains" },
        { 5 * (T >> 4), T >> 4, 0.09,  T >> 4, "0.09 -> 2^-4 (rounded down), same step" },
    };
    for (size_t k = 0; k < sizeof c / sizeof c[0]; k++) {
        uint64_t got = blk_quantize(c[k].t, c[k].old, c[k].want, mn, mx);
        CHECK(got == c[k].expect, "%s (got 2^%.0f, expected 2^%.0f)",
              c[k].what, lg2(got), lg2(c[k].expect));
    }
    return check_done(test_name_);
}