/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */
#include "native_fb.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

int fb_init(native_fb *fb, int w, int h) {
    float *fb_depth;

    if (!fb || w <= 0 || h <= 0) return -1;
    fb->rgb = (float *)calloc((size_t)w * (size_t)h * 3u, sizeof(float));
    fb->energy = (float *)calloc((size_t)w * (size_t)h, sizeof(float));
    fb->depth = (float *)malloc((size_t)w * (size_t)h * sizeof(float));
    if (!fb->rgb || !fb->energy || !fb->depth) {
        fb_free(fb);
        return -1;
    }
    fb->w = w;
    fb->h = h;
    fb->sink = NULL;
    fb->sink_ctx = NULL;
    fb_depth = fb->depth;
    {
        size_t i, n = (size_t)w * (size_t)h;
        for (i = 0; i < n; i++) fb_depth[i] = 1e30f;
    }
    return 0;
}

void fb_free(native_fb *fb) {
    if (!fb) return;
    free(fb->rgb);
    free(fb->energy);
    free(fb->depth);
    fb->rgb = NULL;
    fb->energy = NULL;
    fb->depth = NULL;
    fb->w = 0;
    fb->h = 0;
}

void fb_clear(native_fb *fb, const float *sky) {
    float *fb_depth = fb->depth;
    float *fb_energy = fb->energy;
    float *fb_rgb = fb->rgb;



    size_t i, n;
    if (!fb) return;
    n = (size_t)fb->w * (size_t)fb->h;
    for (i = 0; i < n; i++) {
        fb_rgb[i * 3u + 0u] = sky ? sky[0] : 0.0f;
        fb_rgb[i * 3u + 1u] = sky ? sky[1] : 0.0f;
        fb_rgb[i * 3u + 2u] = sky ? sky[2] : 0.0f;
        fb_energy[i] = 0.0f;
        fb_depth[i] = 1e30f;
    }
}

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

void fb_wash_blob(native_fb *fb, float cx, float cy, float radius,
                  const float *rgb, float amp, float depth) {
    float *restrict fb_depth;
    float *restrict fb_energy;
    float *restrict fb_rgb;
    int x0, x1, y0, y1, x, y;
    float inv_r2;

    if (!fb || !rgb || amp <= 0.0f || radius <= 0.0f) return;
    if (fb->sink) {
        fb->sink(fb->sink_ctx, cx, cy, radius, rgb, amp, depth);
        return;
    }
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

void fb_set_sink(native_fb *fb, fb_sink_fn fn, void *ctx) {
    if (!fb) return;
    fb->sink = fn;
    fb->sink_ctx = ctx;
}

void fb_merge(native_fb *dst, const native_fb *src) {
    size_t i, n;
    if (!dst || !src || !dst->rgb || !src->rgb) return;
    if (dst->w != src->w || dst->h != src->h) return;
    n = (size_t)dst->w * (size_t)dst->h;
    for (i = 0; i < n; i++) {
        const float e = src->energy[i];
        float d, k, inv;
        if (e <= 0.0f) continue;
        d = dst->energy[i];
        k = d + e;
        inv = 1.0f / k;
        dst->rgb[i * 3u + 0u] = (dst->rgb[i * 3u + 0u] * d + src->rgb[i * 3u + 0u] * e) * inv;
        dst->rgb[i * 3u + 1u] = (dst->rgb[i * 3u + 1u] * d + src->rgb[i * 3u + 1u] * e) * inv;
        dst->rgb[i * 3u + 2u] = (dst->rgb[i * 3u + 2u] * d + src->rgb[i * 3u + 2u] * e) * inv;
        dst->energy[i] = k;
        if (src->depth[i] < dst->depth[i]) dst->depth[i] = src->depth[i];
    }
}

void fb_resolve_rgba(const native_fb *fb, unsigned char *out_rgb) {
    const float *fb_energy = fb->energy;
    const float *fb_rgb = fb->rgb;



    size_t i, n;
    if (!fb || !out_rgb) return;
    n = (size_t)fb->w * (size_t)fb->h;
    for (i = 0; i < n; i++) {
        int c;
        const float e = fb_energy[i];
        /* Energy gates visibility: an untouched pixel is pure sky. */
        const float gate = (e > 0.0f) ? (e / (1.0f + e)) : 0.0f;
        for (c = 0; c < 3; c++) {
            float v = fb_rgb[i * 3u + (size_t)c] * (0.35f + 0.65f * (1.0f - expf(-e)));
            v = v / (1.0f + v);
            v = powf(v < 0.0f ? 0.0f : v, 1.0f / 2.2f);
            if (v > 1.0f) v = 1.0f;
            out_rgb[i * 3u + (size_t)c] = (unsigned char)(v * 255.0f + 0.5f);
        }
        (void)gate;
    }
}

double fb_total_energy(const native_fb *fb) {
    const float *fb_energy = fb->energy;


    double acc = 0.0;
    size_t i, n;
    if (!fb) return 0.0;
    n = (size_t)fb->w * (size_t)fb->h;
    for (i = 0; i < n; i++) acc += (double)fb_energy[i];
    return acc;
}

int fb_write_ppm(const native_fb *fb, const char *path) {
    FILE *f;
    unsigned char *buf;
    size_t n;
    int ok;
    if (!fb || !path) return -1;

    n = (size_t)fb->w * (size_t)fb->h;
    buf = (unsigned char *)malloc(n * 3u);
    if (!buf) return -1;
    fb_resolve_rgba(fb, buf);

    f = fopen(path, "wb");
    if (!f) {
        free(buf);
        return -1;
    }
    fprintf(f, "P6\n%d %d\n255\n", fb->w, fb->h);
    ok = (fwrite(buf, 1, n * 3u, f) == n * 3u) ? 0 : -1;
    fclose(f);
    free(buf);
    return ok;
}

int fb_write_ansi(const native_fb *fb, FILE *out) {
    unsigned char *buf;
    size_t n;
    int x, y;
    if (!fb || !out) return -1;

    n = (size_t)fb->w * (size_t)fb->h;
    buf = (unsigned char *)malloc(n * 3u);
    if (!buf) return -1;
    fb_resolve_rgba(fb, buf);

    fputs("\x1b[H", out);
    for (y = 0; y < fb->h; y += 2) {
        for (x = 0; x < fb->w; x++) {
            const size_t top = ((size_t)y * (size_t)fb->w + (size_t)x) * 3u;
            size_t bot = top;
            if (y + 1 < fb->h) {
                bot = ((size_t)(y + 1) * (size_t)fb->w + (size_t)x) * 3u;
            }
            fprintf(out, "\x1b[38;2;%u;%u;%um\x1b[48;2;%u;%u;%um\xe2\x96\x80",
                    (unsigned)buf[top], (unsigned)buf[top + 1], (unsigned)buf[top + 2],
                    (unsigned)buf[bot], (unsigned)buf[bot + 1], (unsigned)buf[bot + 2]);
        }
        fputs("\x1b[0m\n", out);
    }
    fflush(out);
    free(buf);
    return 0;
}
