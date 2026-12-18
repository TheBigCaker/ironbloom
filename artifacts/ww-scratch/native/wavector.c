/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */
#include "wavector.h"

#include <string.h>

void wavector_clear(wavector *w) {
    int i;
    if (!w) return;
    memset(w, 0, sizeof(*w));
    for (i = 0; i < TAP_STRINGS; i++) {
        w->omega[i] = (float)tap_string_omega(i);
    }
}

void wavector_from_packed(wavector *w, const float *row) {



    int i;
    if (!w) return;
    wavector_clear(w);
    if (!row) return;
    for (i = 0; i < TAP_STRINGS; i++) {
        const float v = row[i];
        w->amp[i] = fabsf(v);
        /* A negative sample is a half-turn: the wave is pi out of phase. */
        w->phase[i] = (v < 0.0f) ? (float)TAP_PI : 0.0f;
    }
}

void wavector_superpose(wavector *dst, const wavector *src) {



    int i;
    if (!dst || !src) return;
    for (i = 0; i < TAP_STRINGS; i++) {
        tap_complex a = wavector_sample(dst, i);
        tap_complex b = wavector_sample(src, i);
        tap_complex s = tap_cadd(a, b);
        dst->amp[i] = (float)tap_cabs(s);
        dst->phase[i] = (float)tap_carg(s);
    }
}

void wavector_advance(wavector *w, float dt) {



    int i;
    if (!w) return;
    w->time += dt;
    for (i = 0; i < TAP_STRINGS; i++) {
        w->phase[i] = (float)fmod((double)w->phase[i] + (double)w->omega[i] * (double)dt,
                                  TAP_TAU);
    }
}

tap_complex wavector_sample(const wavector *w, int s) {


    double phase;
    if (!w || s < 0 || s >= TAP_STRINGS) return tap_cmake(0.0, 0.0);
    phase = (double)w->phase[s] + (double)w->omega[s] * (double)w->time;
    return tap_cpolar((double)w->amp[s], phase);
}

float wavector_energy(const wavector *w) {


    double acc = 0.0;
    int i;
    if (!w) return 0.0f;
    for (i = 0; i < TAP_STRINGS; i++) acc += (double)w->amp[i] * (double)w->amp[i];
    return (float)acc;
}

float wavector_coherence(const wavector *a, const wavector *b) {
    double num = 0.0, den = 0.0;
    int i;
    if (!a || !b) return 0.0f;
    for (i = 0; i < TAP_STRINGS; i++) {
        tap_complex ca = wavector_sample(a, i);
        tap_complex cb = wavector_sample(b, i);
        const double ma = tap_cabs(ca);
        const double mb = tap_cabs(cb);
        num += ca.r * cb.r + ca.i * cb.i;
        den += ma * mb;
    }
    if (den <= 0.0) return 0.0f;
    return (float)(num / den);
}

void wavector_to_rgb(const wavector *w, float *rgb) {



    double band[3];
    double peak;
    int i;
    if (!w || !rgb) return;

    band[0] = 0.0;
    band[1] = 0.0;
    band[2] = 0.0;
    for (i = 0; i < TAP_STRINGS; i++) {
        band[i / 4] += (double)w->amp[i] * (double)w->amp[i];
    }

    peak = band[0];
    if (band[1] > peak) peak = band[1];
    if (band[2] > peak) peak = band[2];
    if (peak <= 0.0) {
        rgb[0] = 0.0f;
        rgb[1] = 0.0f;
        rgb[2] = 0.0f;
        return;
    }
    for (i = 0; i < 3; i++) rgb[i] = (float)sqrt(band[i] / peak);
}

void wavector_to_packed(const wavector *w, float *row) {


    int i;
    if (!w || !row) return;
    for (i = 0; i < TAP_STRINGS; i++) {
        row[i] = w->amp[i] * (float)cos((double)w->phase[i] +
                                        (double)w->omega[i] * (double)w->time);
    }
}
