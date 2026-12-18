/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 *
 * tap_gemm.h -- native f32 GEMM. This is the only matmul in the wave-wash
 * pipeline: no BLAS, no numpy, no cygemm.
 */
#ifndef TAP_GEMM_H
#define TAP_GEMM_H

/* C[M,N] = A[M,K] * B[K,N], row-major, no padding, no transposes. */
void tap_gemm_f32(const float *a, const float *b, float *c, int m, int k, int n);

/* In-place softmax over a row of length n (numerically stable). */
void tap_softmax_f32(float *row, int n);

/* L2 norm of a row. */
float tap_row_norm(const float *row, int n);

/* Cosine similarity of two rows of length n. */
float tap_row_cosine(const float *a, const float *b, int n);

#endif /* TAP_GEMM_H */
