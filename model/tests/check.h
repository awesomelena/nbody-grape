// right now used for begginer tests
#ifndef CHECK_H
#define CHECK_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int check_fails = 0, check_total = 0;

#define CHECK(cond, ...) do {                                   \
        check_total++;                                          \
        int ok_ = (cond);                                       \
        printf("  %s  ", ok_ ? "pass" : "fail");                \
        printf(__VA_ARGS__);                                    \
        printf("\n");                                           \
        if (!ok_) check_fails++;                                \
    } while (0)

#define CHECK_REL(got, want, tol, name) do {                    \
        double g_ = (got), w_ = (want);                         \
        double r_ = fabs(g_ - w_) / (fabs(w_) > 0 ? fabs(w_) : 1.0); \
        CHECK(r_ <= (tol), "%s: got %.10g, expected %.10g (relative error %.2e, allowed %.0e)", \
              (name), g_, w_, r_, (double)(tol));               \
    } while (0)


#define REQUIRE(cond, ...) do {                                 \
        if (!(cond)) {                                          \
            check_total++; check_fails++;                       \
            printf("  fail  ");                                 \
            printf(__VA_ARGS__);                                \
            printf("  (it's not continuing)\n");              \
            return check_done(test_name_);                      \
        }                                                       \
    } while (0)

static const char *test_name_ = "?";

static int check_done(const char *name) {
    printf("%s: %d/%d checks pass%s\n", name, check_total - check_fails, check_total,
           check_fails ? "" : "  -> ok");
    return check_fails ? 1 : 0;
}

#endif