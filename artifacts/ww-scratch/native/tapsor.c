/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */
#include "tapsor.h"

#include <stdlib.h>
#include <string.h>

#define TAPSOR_CELL(ts, node, s, tap) \
    (((size_t)(node) * (size_t)(ts)->n_strings + (size_t)(s)) * (size_t)(ts)->n_taps + (size_t)(tap))

int tapsor_init(tapsor *ts, int n_nodes, int n_strings, int n_taps) {
    size_t cells;
    if (!ts || n_nodes <= 0 || n_strings <= 0 || n_taps <= 0) return -1;

    cells = (size_t)n_nodes * (size_t)n_strings * (size_t)n_taps;
    ts->amp = (float *)calloc(cells, sizeof(float));
    ts->phase = (float *)calloc(cells, sizeof(float));
    ts->weight = (float *)calloc((size_t)n_nodes * (size_t)n_taps, sizeof(float));
    if (!ts->amp || !ts->phase || !ts->weight) {
        tapsor_free(ts);
        return -1;
    }
    ts->n_nodes = n_nodes;
    ts->n_strings = n_strings;
    ts->n_taps = n_taps;
    ts->leak = 0.0f;
    return 0;
}

void tapsor_free(tapsor *ts) {
    if (!ts) return;
    free(ts->amp);
    free(ts->phase);
    free(ts->weight);
    ts->amp = NULL;
    ts->phase = NULL;
    ts->weight = NULL;
    ts->n_nodes = 0;
    ts->n_strings = 0;
    ts->n_taps = 0;
}

void tapsor_set_seed(tapsor *ts, int node, const wavector *seed) {
    float *ts_amp = ts->amp;
    float *ts_phase = ts->phase;
    float *ts_weight = ts->weight;



    int s, k;
    if (!ts || !seed || node < 0 || node >= ts->n_nodes) return;

    for (k = 0; k < ts->n_taps; k++) {
        ts_weight[(size_t)node * (size_t)ts->n_taps + (size_t)k] =
            (float)(tap_envelope((double)k, (double)ts->n_taps) *
                    tap_partition_weight(k, ts->n_taps));
    }

    for (s = 0; s < ts->n_strings && s < TAP_STRINGS; s++) {
        for (k = 0; k < ts->n_taps; k++) {
            const size_t idx = TAPSOR_CELL(ts, node, s, k);
            /* Golden-ratio phase ladder across the tap dimension. */
            const double ladder = TAP_TAU * TAP_INV_PHI * (double)k / (double)ts->n_taps;
            ts_amp[idx] = seed->amp[s] *
                           (float)tap_envelope((double)k, (double)ts->n_taps) *
                           (float)tap_partition_weight(k, ts->n_taps);
            ts_phase[idx] = (float)fmod((double)seed->phase[s] +
                                         (double)seed->omega[s] * (double)seed->time + ladder,
                                         TAP_TAU);
        }
    }
}

void tapsor_bind_field(tapsor *ts, const float *field, int n_nodes) {
    int node;
    if (!ts || !field) return;
    if (n_nodes > ts->n_nodes) n_nodes = ts->n_nodes;

    for (node = 0; node < n_nodes; node++) {
        wavector w;
        wavector_from_packed(&w, field + (size_t)node * (size_t)TAP_STRINGS);
        tapsor_set_seed(ts, node, &w);
    }
}

void tapsor_gather(const tapsor *ts, int node, int tap, wavector *out) {
    const float *ts_amp = ts->amp;
    const float *ts_phase = ts->phase;



    int s;
    if (!ts || !out) return;
    wavector_clear(out);
    if (node < 0 || node >= ts->n_nodes || tap < 0 || tap >= ts->n_taps) return;

    for (s = 0; s < ts->n_strings && s < TAP_STRINGS; s++) {
        const size_t idx = TAPSOR_CELL(ts, node, s, tap);
        out->amp[s] = ts_amp[idx];
        out->phase[s] = ts_phase[idx];
    }
}

void tapsor_flatten(const tapsor *ts, int node, float *out) {
    const float *ts_amp = ts->amp;


    int s, k;
    if (!ts || !out || node < 0 || node >= ts->n_nodes) return;
    for (k = 0; k < ts->n_taps; k++) {
        for (s = 0; s < ts->n_strings; s++) {
            out[(size_t)k * (size_t)ts->n_strings + (size_t)s] =
                ts_amp[TAPSOR_CELL(ts, node, s, k)];
        }
    }
}

float tapsor_tap_energy(const tapsor *ts, int node, int tap) {
    const float *ts_amp = ts->amp;



    double acc = 0.0;
    int s;
    if (!ts || node < 0 || node >= ts->n_nodes || tap < 0 || tap >= ts->n_taps) return 0.0f;
    for (s = 0; s < ts->n_strings; s++) {
        const double v = (double)ts_amp[TAPSOR_CELL(ts, node, s, tap)];
        acc += v * v;
    }
    return (float)acc;
}

float tapsor_node_energy(const tapsor *ts, int node) {
    double acc = 0.0;
    int k;
    if (!ts || node < 0 || node >= ts->n_nodes) return 0.0f;
    for (k = 0; k < ts->n_taps; k++) acc += (double)tapsor_tap_energy(ts, node, k);
    return (float)acc;
}

void tapsor_phi_leak(tapsor *ts, float leak) {
    float *ts_amp = ts->amp;



    int node, s, k;
    double ladder_sum = 0.0;
    if (!ts || leak <= 0.0f) return;
    if (leak > 0.95f) leak = 0.95f;
    ts->leak = leak;

    for (k = 0; k < ts->n_taps; k++) {
        ladder_sum += tap_envelope((double)k, (double)ts->n_taps);
    }
    if (ladder_sum <= 0.0) return;

    for (node = 0; node < ts->n_nodes; node++) {
        const float total = tapsor_node_energy(ts, node);
        if (total <= 0.0f) continue;
        for (s = 0; s < ts->n_strings; s++) {
            for (k = 0; k < ts->n_taps; k++) {
                const size_t idx = TAPSOR_CELL(ts, node, s, k);
                const double ladder =
                    tap_envelope((double)k, (double)ts->n_taps) / ladder_sum;
                const double keep = 1.0 - (double)leak;
                ts_amp[idx] = (float)sqrt(
                    (double)ts_amp[idx] * (double)ts_amp[idx] * keep +
                    (double)total * (double)leak * ladder / (double)ts->n_strings);
            }
        }
    }
}

void tapsor_advance(tapsor *ts, float dt) {
    float *ts_phase = ts->phase;



    int node, s, k;
    if (!ts) return;
    for (node = 0; node < ts->n_nodes; node++) {
        for (s = 0; s < ts->n_strings; s++) {
            const double omega = tap_string_omega(s);
            for (k = 0; k < ts->n_taps; k++) {
                const size_t idx = TAPSOR_CELL(ts, node, s, k);
                ts_phase[idx] = (float)fmod((double)ts_phase[idx] + omega * (double)dt,
                                             TAP_TAU);
            }
        }
    }
}
