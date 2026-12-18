/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 *
 * tap_common.h -- shared constants for the native TAP/wavector core.
 *
 * Everything in src/native is freestanding C99: libc, libm and pthreads only.
 * No Python, no numpy, no cygemm, no Vulkan/OpenGL, no raytracing.
 */
#ifndef TAP_COMMON_H
#define TAP_COMMON_H

#include <math.h>
#include <stddef.h>

/* 12-string resonance layout: 0-5 spatial 6DoF, 6-11 energy fields. */
#define TAP_STRINGS 12

/* TAP partition constants: golden ratio, 3:1 energy partition. */
#define TAP_PHI 1.61803398874989484820
#define TAP_INV_PHI 0.61803398874989484820
#define TAP_PARTITION_MAJOR 0.75
#define TAP_PARTITION_MINOR 0.25

#define TAP_PI 3.14159265358979323846
#define TAP_TAU 6.28318530717958647692

typedef struct {
    double r;
    double i;
} tap_complex;

static inline tap_complex tap_cmake(double r, double i) {
    tap_complex c;
    c.r = r;
    c.i = i;
    return c;
}

static inline tap_complex tap_cadd(tap_complex a, tap_complex b) {
    return tap_cmake(a.r + b.r, a.i + b.i);
}

static inline tap_complex tap_cmul(tap_complex a, tap_complex b) {
    return tap_cmake(a.r * b.r - a.i * b.i, a.r * b.i + a.i * b.r);
}

static inline tap_complex tap_cpolar(double amp, double phase) {
    return tap_cmake(amp * cos(phase), amp * sin(phase));
}

static inline double tap_cabs(tap_complex a) {
    return sqrt(a.r * a.r + a.i * a.i);
}

static inline double tap_carg(tap_complex a) {
    return atan2(a.i, a.r);
}

/* Golden-ratio tap envelope: the soliton profile used by the TAP solvers. */
static inline double tap_envelope(double k, double n) {
    double x = TAP_PHI * k / (n > 0.0 ? n : 1.0);
    return 1.0 / (1.0 + x * x);
}

/* 3:1 partition weight: three quarters of the energy stays in the major taps. */
static inline double tap_partition_weight(int tap, int n_taps) {
    if (n_taps <= 0) return 1.0;
    if ((double)tap < (double)n_taps * TAP_PARTITION_MAJOR) return 1.0;
    return TAP_PARTITION_MINOR / TAP_PARTITION_MAJOR;
}

/* Deterministic angular direction for string s (spiral over the 12 strings). */
static inline void tap_string_direction(int s, double *out) {
    double theta = TAP_PI * ((double)s + 0.5) / (double)TAP_STRINGS;
    double phi = TAP_TAU * ((double)s * TAP_INV_PHI);
    double st = sin(theta);
    out[0] = st * cos(phi);
    out[1] = st * sin(phi);
    out[2] = cos(theta);
}

/* Per-string angular rate: harmonic series detuned by the golden ratio. */
static inline double tap_string_omega(int s) {
    return TAP_TAU * ((double)s + 1.0) / ((double)TAP_STRINGS * TAP_PHI);
}

#endif /* TAP_COMMON_H */
