/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 *
 * wavector.h -- the WAVECTOR: a 12-string complex wave vector.
 *
 * The engine's ResonanceField stores a flat row of 12 floats per node. A
 * wavector lifts that real row into amplitude/phase form so the field can be
 * superposed, advanced and sampled as a wave instead of as a scalar vector.
 */
#ifndef WAVECTOR_H
#define WAVECTOR_H

#include "tap_common.h"

typedef struct {
    float amp[TAP_STRINGS];
    float phase[TAP_STRINGS];
    float omega[TAP_STRINGS];
    float time;
} wavector;

/* Zero the wavector and install the golden-ratio omega ladder. */
void wavector_clear(wavector *w);

/* Lift a packed float[TAP_STRINGS] field row into amplitude/phase form. */
void wavector_from_packed(wavector *w, const float *row);

/* Add another wavector into this one (linear superposition of amplitudes). */
void wavector_superpose(wavector *dst, const wavector *src);

/* Advance every string phase by omega * dt. */
void wavector_advance(wavector *w, float dt);

/* Sample string s at the wavector's local time. */
tap_complex wavector_sample(const wavector *w, int s);

/* Sum of squared amplitudes (wave energy). */
float wavector_energy(const wavector *w);

/* Phase-aware coherence in [0,1]; 1.0 means fully phase-locked. */
float wavector_coherence(const wavector *a, const wavector *b);

/* Radiometric split: strings 0-3 / 4-7 / 8-11 -> RGB, normalised to peak 1. */
void wavector_to_rgb(const wavector *w, float *rgb);

/* Pack back down to a real float[TAP_STRINGS] row. */
void wavector_to_packed(const wavector *w, float *row);

#endif /* WAVECTOR_H */
