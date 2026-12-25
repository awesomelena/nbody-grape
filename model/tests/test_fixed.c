#include "check.h"
#include "../include/nbm.h"

// deterministic 64-bit generator (splitmix64)
static uint64_t st = 1;
static uint64_t rnd(void) {
    uint64_t z = (st += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

int64_t fx_shr_floor (int64_t x, int s) {
    if (s <= 0) return x;
    if (s >= 64) return (x < 0) ? -1 : 0;
    if (x >= 0) return (int64_t)((uint64_t)x >> s);
    return -(int64_t)((~(uint64_t)x) >> s) - 1;
}

int64_t fx_shr_rne (int64_t x, int s) {
    if (s <= 0) return x;
    if (s >= 64) return 0;

    int64_t q = fx_shr_floor(x, s);
    uint64_t mask = (UINT64_C(1) << s) - 1;
    uint64_t r = (uint64_t)x & mask;
    uint64_t h = UINT64_C(1) << (s - 1);

    if (r > h || (r == h && ((uint64_t)q & 1))) q++;

    return q;
}

#define EQ(expr, want) do { long long g = (expr), w = (want); \
    CHECK(g == w, "%s = %lld (expected %lld)", #expr, g, w); } while (0)

int main(void) {
    test_name_ = "test_fixed";

    printf("-- fx_shr_floor\n");
    EQ(fx_shr_floor(7, 1), 3);
    EQ(fx_shr_floor(-7, 1), -4);
    EQ(fx_shr_floor(-1, 63), -1);
    EQ(fx_shr_floor(12345, 0), 12345);
    EQ(fx_shr_floor(INT64_MIN, 63), -1);

    printf("-- fx_shr_rne: halves go to even\n");
    EQ(fx_shr_rne(1, 1), 0);      // 0.5
    EQ(fx_shr_rne(3, 1), 2);      // 1.5
    EQ(fx_shr_rne(5, 1), 2);      // 2.5
    EQ(fx_shr_rne(-1, 1), 0);
    EQ(fx_shr_rne(-3, 1), -2);
    EQ(fx_shr_rne(-5, 1), -2);
    EQ(fx_shr_rne(11, 2), 3);     // 2.75
    EQ(fx_shr_rne(-11, 2), -3);
    EQ(fx_shr_rne(-12345, 0), -12345);
    EQ(fx_shr_rne(INT64_MAX, 1), INT64_C(1) << 62);

    printf("-- random against 'double' (|x| < 2^50, exact)\n");
    int bad_f = 0, bad_r = 0;
    for (int k = 0; k < 1000000; k++) {
        int64_t x = (int64_t)(rnd() >> 13) - (INT64_C(1) << 50);
        int s = (int)(rnd() % 52);
        double v = ldexp((double)x, -s);
        bad_f += fx_shr_floor(x, s) != (int64_t)floor(v);
        bad_r += fx_shr_rne(x, s) != (int64_t)nearbyint(v);
    }
    CHECK(bad_f == 0, "fx_shr_floor: %d of 1000000 differ", bad_f);
    CHECK(bad_r == 0, "fx_shr_rne: %d of 1000000 differ", bad_r);
    return check_done(test_name_);
}