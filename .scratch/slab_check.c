/* Exactness check: new slab builder vs tapsor_set_seed + phi_leak + flatten. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "tap_common.h"
#include "tap_math.h"
#include "tapsor.h"
#include "wavector.h"

#define N 10

int main(void) {
    tapsor ts_old, ts_new;
    wavector seed;
    float env[256], part[256];
    double ladder[256];
    float slab_new[N * TAP_STRINGS], slab_old[N * TAP_STRINGS];
    float pre[N * TAP_STRINGS];
    int i, s, k, bad = 0;
    double sum = 0.0, total = 0.0;

    tapsor_init(&ts_old, 1, TAP_STRINGS, N);
    tapsor_init(&ts_new, 1, TAP_STRINGS, N);
    wavector_clear(&seed);
    for (i = 0; i < TAP_STRINGS; i++) {
        seed.amp[i] = 0.30f + 0.05f * (float)i;
        seed.phase[i] = 0.1f * (float)i;
    }

    ts_old.n_taps = N;
    ts_new.n_taps = N;
    ts_new.leak = 0.20f;  /* what tapsor_phi_leak(&ts, 0.20f) leaves behind */
    tapsor_set_seed(&ts_old, 0, &seed);
    tapsor_set_seed(&ts_new, 0, &seed);
    for (s = 0; s < TAP_STRINGS; s++)
        for (k = 0; k < N; k++)
            pre[k * TAP_STRINGS + s] = ts_old.amp[s * N + k];

    tapsor_phi_leak(&ts_old, 0.20f);
    tapsor_flatten(&ts_old, 0, slab_old);

    tapsor_ladder(N, env, part, ladder);
    tapsor_slab_wash(&ts_new, &seed, env, part, ladder, slab_new);

    for (i = 0; i < N * TAP_STRINGS; i++) {
        if (memcmp(&slab_old[i], &slab_new[i], sizeof(float)) != 0) bad++;
    }
    /* the seed slab alone: same builder with leakage off */
    {
        tapsor ts_pre;
        float slab_pre_new[N * TAP_STRINGS];
        int pdiff = 0;
        tapsor_init(&ts_pre, 1, TAP_STRINGS, N);
        ts_pre.n_taps = N;
        ts_pre.leak = 0.0f;
        tapsor_slab_wash(&ts_pre, &seed, env, part, ladder, slab_pre_new);
        for (i = 0; i < N * TAP_STRINGS; i++) {
            if (memcmp(&pre[i], &slab_pre_new[i], sizeof(float)) != 0) pdiff++;
        }
        printf("seed slab (before leak): %d of %d differ\n", pdiff, N * TAP_STRINGS);
        tapsor_free(&ts_pre);
    }
    printf("slab: %d of %d cells differ\n", bad, N * TAP_STRINGS);

    /* recompute the terms for one differing cell, both ways */
    for (k = 0; k < N; k++) sum += tap_envelope((double)k, (double)N);
    for (k = 0; k < N; k++) {
        double acc = 0.0;
        for (s = 0; s < TAP_STRINGS; s++) {
            const double v = (double)pre[k * TAP_STRINGS + s];
            acc += v * v;
        }
        total += (double)(float)acc;
    }
    printf("ladder_sum %.17g  total %.17g\n", sum, total);
    for (i = 0; i < N * TAP_STRINGS; i++) {
        if (memcmp(&slab_old[i], &slab_new[i], sizeof(float)) != 0) {
            const int kk = i / TAP_STRINGS;
            const double e = tap_envelope((double)kk, (double)N);
            const double lad = e / sum;
            const double keep = 1.0 - (double)0.20f;
            const double a = (double)pre[i];
            const double t1 = (double)total * (double)0.20f * lad / (double)TAP_STRINGS;
            const double t2 = (total * (double)0.20f) * ladder[kk] / (double)TAP_STRINGS;
            const double t3 = (total * (double)0.20f) * lad / (double)TAP_STRINGS;
            printf("cell %3d k%2d s%2d pre %.9g old %.9g new %.9g formula %.9g\n"
                   "   orig-term %.17g  mine-term %.17g  direct %.17g\n",
                   i, kk, i % TAP_STRINGS, pre[i], slab_old[i], slab_new[i],
                   (float)sqrt(a * a * keep + t1),
                   t1, t2, t3);
        }
    }
    return bad != 0;
}
