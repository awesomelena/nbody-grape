#include <math.h>
#include <stdlib.h>
#include "../include/nbody.h"

static uint64_t rs[4];

static uint64_t splitmix64(uint64_t *x) {
    uint64_t z = (*x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static inline uint64_t rotl(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }

void rng_seed(uint64_t seed) {
    for (int i = 0; i < 4; i++) rs[i] = splitmix64(&seed);
}

static uint64_t xoshiro256ss(void) {
    uint64_t r = rotl(rs[1] * 5, 7) * 9, t = rs[1] << 17;
    rs[2] ^= rs[0]; rs[3] ^= rs[1]; rs[1] ^= rs[2]; rs[0] ^= rs[3];
    rs[2] ^= t; rs[3] = rotl(rs[3], 45);
    return r;
}

double rng_uniform(void) {
    return (double)(xoshiro256ss() >> 11) * 0x1.0p-53;
}

void ic_plummer(system_t *s, int n, uint64_t seed) {
    const double pi = 3.14159265358979323846;
    rng_seed(seed);
    s->n = n;
    if (n <= 0) {
        s->b = NULL;
        return;
    }

    s->b = calloc((size_t)n, sizeof *s->b);
    if (!s->b) return;

    double m = 1.0 / (double)n;
    double cm[3] = {0.0, 0.0, 0.0};
    double cv[3] = {0.0, 0.0, 0.0};

    for (int i = 0; i < n; i++) {
        double r;
        for (;;) {
            double x1 = rng_uniform();
            if (x1 <= 0.0) continue;
            double denom = pow(x1, -2.0 / 3.0) - 1.0;
            if (denom <= 0.0) continue;
            r = 1.0 / sqrt(denom);
            if (r <= 10.0) break;
        }

        double z = 1.0 - 2.0 * rng_uniform();
        double sin_th = sqrt(fmax(0.0, 1.0 - z * z));
        double phi = 2.0 * pi * rng_uniform();

        s->b[i].x[0] = r * sin_th * cos(phi);
        s->b[i].x[1] = r * sin_th * sin(phi);
        s->b[i].x[2] = r * z;

        double q, g;
        do {
            q = rng_uniform();
            double q2 = q * q;
            double t = 1.0 - q2;
            g = q2 * t * t * t * sqrt(t);
        } while (0.1 * rng_uniform() > g);

        double v = q * sqrt(2.0) * pow(1.0 + r * r, -0.25);

        double vz = 1.0 - 2.0 * rng_uniform();
        double v_sin = sqrt(fmax(0.0, 1.0 - vz * vz));
        double v_phi = 2.0 * pi * rng_uniform();

        s->b[i].v[0] = v * v_sin * cos(v_phi);
        s->b[i].v[1] = v * v_sin * sin(v_phi);
        s->b[i].v[2] = v * vz;

        s->b[i].m = m;

        for (int k = 0; k < 3; k++) {
            cm[k] += m * s->b[i].x[k];
            cv[k] += m * s->b[i].v[k];
        }
    }

    const double scale_x = 3.0 * pi / 16.0;
    const double scale_v = 1.0 / sqrt(scale_x);

    for (int i = 0; i < n; i++) {
        for (int k = 0; k < 3; k++) {
            s->b[i].x[k] = (s->b[i].x[k] - cm[k]) * scale_x;
            s->b[i].v[k] = (s->b[i].v[k] - cv[k]) * scale_v;
        }
    }
}