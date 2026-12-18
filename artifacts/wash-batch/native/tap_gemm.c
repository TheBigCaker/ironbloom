/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */
#include "tap_gemm.h"
#include "tap_math.h"

#include <math.h>
#include <stddef.h>

/*
 * Straight blocked-i/k/j f32 GEMM. Shapes here are tiny (12x9, 12x12, 12x3),
 * so the goal is determinism and cache-friendly accumulation, not peak GFLOPs.
 */
void tap_gemm_f32(const float *a, const float *b, float *c, int m, int k, int n) {
    int i, j, kk;
    if (!a || !b || !c || m <= 0 || k <= 0 || n <= 0) return;

    for (i = 0; i < m; i++) {
        for (j = 0; j < n; j++) {
            c[(size_t)i * (size_t)n + (size_t)j] = 0.0f;
        }
    }

    for (i = 0; i < m; i++) {
        const float *a_row = a + (size_t)i * (size_t)k;
        float *c_row = c + (size_t)i * (size_t)n;
        for (kk = 0; kk < k; kk++) {
            const float av = a_row[kk];
            const float *b_row = b + (size_t)kk * (size_t)n;
            if (av == 0.0f) continue;
            for (j = 0; j < n; j++) {
                c_row[j] += av * b_row[j];
            }
        }
    }
}

void tap_softmax_f32(float *row, int n) {
    int i;
    float max_v, sum;
    if (!row || n <= 0) return;

    max_v = row[0];
    for (i = 1; i < n; i++) {
        if (row[i] > max_v) max_v = row[i];
    }

    sum = 0.0f;
    for (i = 0; i < n; i++) {
        row[i] = expf(row[i] - max_v);
        sum += row[i];
    }

    if (sum <= 0.0f || !tap_isfinite(sum)) {
        for (i = 0; i < n; i++) row[i] = 1.0f / (float)n;
        return;
    }
    for (i = 0; i < n; i++) row[i] /= sum;
}

float tap_row_norm(const float *row, int n) {
    double acc = 0.0;
    int i;
    if (!row || n <= 0) return 0.0f;
    for (i = 0; i < n; i++) acc += (double)row[i] * (double)row[i];
    return (float)sqrt(acc);
}

float tap_row_cosine(const float *a, const float *b, int n) {
    double dot = 0.0, na = 0.0, nb = 0.0;
    int i;
    if (!a || !b || n <= 0) return 0.0f;
    for (i = 0; i < n; i++) {
        dot += (double)a[i] * (double)b[i];
        na += (double)a[i] * (double)a[i];
        nb += (double)b[i] * (double)b[i];
    }
    if (na <= 0.0 || nb <= 0.0) return 0.0f;
    return (float)(dot / sqrt(na * nb));
}
