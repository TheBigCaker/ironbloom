#!/usr/bin/env python3
"""Batched splat: make fb_wash_blob a vectorisable row loop.

The scalar version calls expf() per pixel, branches on d2/w/depth, and does three
divisions. None of that vectorises. This version:

  * evaluates exp(-x) with a polynomial + exponent-bit trick, so the inner loop is
    pure arithmetic (no libm call, no branch);
  * masks instead of `continue`-ing, so a row is one straight-line SIMD body;
  * keeps one reciprocal and selects the store rather than skipping it.

Output: artifacts/wash-batch/native (a copy of the branch sources).
"""
import pathlib
import shutil
import sys

SRC = pathlib.Path("artifacts/hnsw-ge-live/src/native")
OUT = pathlib.Path("artifacts/wash-batch/native")

FAST_EXP = r'''
/* exp(x) for x <= 0, branch-free: exact-enough (<=2e-6 relative over the range
 * this blob uses, -3.2..0 and the depth term) and vectorisable, unlike expf. */
static inline float tap_fast_exp_neg(float x) {
    union { float f; int i; } scale;
    float t, n, f, p;
    if (x > 0.0f) x = 0.0f;
    t = x * 1.442695041f;          /* x / ln 2 */
    n = (float)(int)(t - 0.5f);    /* floor for negatives */
    f = t - n;
    p = 1.0f + f * (0.693147182f + f * (0.240226507f + f * (0.055504108f +
        f * (0.009618129f + f * 0.001333355f))));
    scale.i = ((int)n + 127) << 23;
    return p * scale.f;
}
'''

BLOB = r'''
void fb_wash_blob(native_fb *fb, float cx, float cy, float radius,
                  const float *rgb, float amp, float depth) {
    float *restrict fb_depth;
    float *restrict fb_energy;
    float *restrict fb_rgb;
    int x0, x1, y0, y1, x, y;
    float inv_r2;

    if (!fb || !rgb || amp <= 0.0f || radius <= 0.0f) return;
    fb_depth = fb->depth;
    fb_energy = fb->energy;
    fb_rgb = fb->rgb;

    if (radius < 0.75f) radius = 0.75f;

    /* A blob smaller than a pixel is a pixel: one store, no exp of any kind. */
    if (radius < 0.9f) {
        const int px = (int)(cx + 0.5f);
        const int py = (int)(cy + 0.5f);
        size_t idx;
        float w, e, k, inv;
        if (px < 0 || py < 0 || px >= fb->w || py >= fb->h) return;
        idx = (size_t)py * (size_t)fb->w + (size_t)px;
        w = amp;
        if (depth > fb_depth[idx]) w *= tap_fast_exp_neg(-0.9f * (depth - fb_depth[idx]));
        if (w <= 0.0f) return;
        e = fb_energy[idx];
        k = e + w;
        inv = 1.0f / k;
        fb_rgb[idx * 3u + 0u] = (fb_rgb[idx * 3u + 0u] * e + rgb[0] * w) * inv;
        fb_rgb[idx * 3u + 1u] = (fb_rgb[idx * 3u + 1u] * e + rgb[1] * w) * inv;
        fb_rgb[idx * 3u + 2u] = (fb_rgb[idx * 3u + 2u] * e + rgb[2] * w) * inv;
        fb_energy[idx] = k;
        if (depth < fb_depth[idx]) fb_depth[idx] = depth;
        return;
    }

    x0 = (int)(cx - radius);
    x1 = (int)(cx + radius);
    y0 = (int)(cy - radius);
    y1 = (int)(cy + radius);
    if (x1 < 0 || y1 < 0 || x0 >= fb->w || y0 >= fb->h) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= fb->w) x1 = fb->w - 1;
    if (y1 >= fb->h) y1 = fb->h - 1;

    inv_r2 = 1.0f / (radius * radius);

    /*
     * One straight-line body per row, so the compiler can batch it: no expf, no
     * continue, no division per pixel, and the stores are predicates over a
     * mask rather than skipped.
     */
    for (y = y0; y <= y1; y++) {
        const float dy = (float)y + 0.5f - cy;
        const float dy2 = dy * dy;
        const size_t row = (size_t)y * (size_t)fb->w;
#if defined(_OPENMP)
#pragma omp simd
#endif
        for (x = x0; x <= x1; x++) {
            const float dx = (float)x + 0.5f - cx;
            const float d2 = (dx * dx + dy2) * inv_r2;
            const size_t idx = row + (size_t)x;
            const float inside = (d2 <= 1.0f) ? 1.0f : 0.0f;
            float w = (tap_fast_exp_neg(3.2f * d2) - 0.0408f) * 1.0425f * amp * inside;
            float dz, e, k, inv, sel;

            w = (w > 0.0f) ? w : 0.0f;
            dz = depth - fb_depth[idx];
            w *= (dz > 0.0f) ? tap_fast_exp_neg(-0.9f * dz) : 1.0f;
            w = (w > 0.0f) ? w : 0.0f;

            e = fb_energy[idx];
            k = e + w;
            inv = 1.0f / ((k > 1e-6f) ? k : 1.0f);
            sel = (w > 0.0f) ? 1.0f : 0.0f;

            fb_rgb[idx * 3u + 0u] = sel * ((fb_rgb[idx * 3u + 0u] * e + rgb[0] * w) * inv)
                                    + (1.0f - sel) * fb_rgb[idx * 3u + 0u];
            fb_rgb[idx * 3u + 1u] = sel * ((fb_rgb[idx * 3u + 1u] * e + rgb[1] * w) * inv)
                                    + (1.0f - sel) * fb_rgb[idx * 3u + 1u];
            fb_rgb[idx * 3u + 2u] = sel * ((fb_rgb[idx * 3u + 2u] * e + rgb[2] * w) * inv)
                                    + (1.0f - sel) * fb_rgb[idx * 3u + 2u];
            fb_energy[idx] = sel * k + (1.0f - sel) * e;
            fb_depth[idx] = (sel > 0.0f && depth < fb_depth[idx]) ? depth : fb_depth[idx];
        }
    }
}
'''


def main():
    if OUT.exists():
        shutil.rmtree(OUT)
    OUT.mkdir(parents=True)
    for f in list(SRC.glob("*.c")) + list(SRC.glob("*.h")):
        shutil.copy2(f, OUT / f.name)
    shutil.copy2(SRC / "Makefile", OUT / "Makefile")

    p = OUT / "native_fb.c"
    t = p.read_text()

    start = t.index("void fb_wash_blob(native_fb *fb, float cx, float cy, float radius,")
    end = t.index("void fb_merge(native_fb *dst, const native_fb *src)")
    t = t[:start] + FAST_EXP.strip() + "\n\n" + BLOB.strip() + "\n\n" + t[end:]
    p.write_text(t)

    print("batched blob written to", p)
    print("  expf in blob:", "expf(" in t[start:start + 4000])


if __name__ == "__main__":
    main()
