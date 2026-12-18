/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 *
 * tap_math.h -- the four math helpers the engine needs that drygon's inline
 * libc does not provide (fmaxf, fminf, copysignf, isfinite).
 *
 * They are written here rather than pulled from a system libm so the same
 * source builds with the vendored drygon compiler and with a host cc.
 */
#ifndef TAP_MATH_H
#define TAP_MATH_H

#include "tap_common.h"

#include <math.h>

static inline float tap_fmax(float a, float b) {
    return a > b ? a : b;
}

static inline float tap_fmin(float a, float b) {
    return a < b ? a : b;
}

static inline float tap_copysign(float magnitude, float sign) {
    return sign >= 0.0f ? fabsf(magnitude) : -fabsf(magnitude);
}

/* inf - inf is NaN and NaN - NaN is NaN, so this is finite iff the result is 0. */
static inline int tap_isfinite(double v) {
    return (v - v) == 0.0;
}

static inline double tap_abs(double v) {
    return v < 0.0 ? -v : v;
}

#endif /* TAP_MATH_H */
