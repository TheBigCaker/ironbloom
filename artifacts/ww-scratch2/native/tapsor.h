/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 *
 * tapsor.h -- the TAPSOR: a rank-3 TAP tensor of phase taps over the 12 strings.
 *
 * Layout: amp[node][string][tap] and phase[node][string][tap], row-major.
 * A tapsor is the shape-side counterpart to a wavector: instead of one wave
 * per node, every node carries `n_taps` phase-offset samples of its wave,
 * distributed by the golden-ratio envelope and the 3:1 TAP partition.
 *
 * The wash pipeline multiplies a tapsor slab (n_taps x 12) against the shape
 * operator (12 x 9) with tap_gemm_f32. That product is the "matmul over shape".
 */
#ifndef TAPSOR_H
#define TAPSOR_H

#include "tap_common.h"
#include "wavector.h"

typedef struct {
    int n_nodes;
    int n_strings;
    int n_taps;
    float *amp;   /* [n_nodes][n_strings][n_taps] */
    float *phase; /* [n_nodes][n_strings][n_taps] */
    float *weight;/* [n_nodes][n_taps]          */
    float leak;   /* phi-leakage fraction applied by tapsor_phi_leak */
} tapsor;

/* Allocate. Returns 0 on success, -1 on bad args or OOM. */
int tapsor_init(tapsor *ts, int n_nodes, int n_strings, int n_taps);
void tapsor_free(tapsor *ts);

/* Fill every node slab from a packed field of n_nodes * 12 floats. */
void tapsor_bind_field(tapsor *ts, const float *field, int n_nodes);

/* Fill one node slab from a single wavector. */
void tapsor_set_seed(tapsor *ts, int node, const wavector *seed);

/* Sample one tap back out as a wavector. */
void tapsor_gather(const tapsor *ts, int node, int tap, wavector *out);

/* Contiguous copy of one node's slab as n_taps rows of n_strings floats. */
void tapsor_flatten(const tapsor *ts, int node, float *out);

float tapsor_tap_energy(const tapsor *ts, int node, int tap);
float tapsor_node_energy(const tapsor *ts, int node);

/*
 * TAP phi-leakage: move `leak` of each node's tap energy into the minor
 * partition, weighted by the golden-ratio ladder. Keeps the wash from
 * collapsing onto a single tap.
 */
void tapsor_phi_leak(tapsor *ts, float leak);

/* Advance every tap phase by omega * dt (animated tapsors). */
void tapsor_advance(tapsor *ts, float dt);

#endif /* TAPSOR_H */
