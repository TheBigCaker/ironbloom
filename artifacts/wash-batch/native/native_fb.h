/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 *
 * native_fb.h -- the native framebuffer the wave washer paints into.
 *
 * The buffer keeps floating-point radiance plus an energy channel: the wash
 * does not z-test in the raytracer sense, it accumulates wave energy and
 * blends by energy weight, which is what makes the pass order-independent.
 */
#ifndef NATIVE_FB_H
#define NATIVE_FB_H

#include <stdio.h>

/* Collect mode: when set, fb_wash_blob hands the splat to the sink instead
 * of rasterising it. Lets a caller batch all splats before touching pixels. */
typedef void (*fb_sink_fn)(void *ctx, float cx, float cy, float radius,
                           const float *rgb, float amp, float depth);

typedef struct {
    int w;
    int h;
    float *rgb;    /* w*h*3 radiance */
    float *energy; /* w*h   accumulated wave energy */
    float *depth;  /* w*h   nearest wash depth (view-space z) */
    fb_sink_fn sink; /* NULL = rasterise normally */
    void *sink_ctx;
} native_fb;

int fb_init(native_fb *fb, int w, int h);
void fb_set_sink(native_fb *fb, fb_sink_fn fn, void *ctx);
void fb_free(native_fb *fb);
void fb_clear(native_fb *fb, const float *sky);

/*
 * Additive energy-weighted wash blob. `amp` is wave amplitude, `depth` is
 * view-space z used only to favour nearer energy.
 */
void fb_wash_blob(native_fb *fb, float cx, float cy, float radius,
                  const float *rgb, float amp, float depth);

/*
 * Energy-weighted merge of `src` into `dst`: the same blend fb_wash_blob applies
 * per pixel (rgb = sum(rgb_i e_i) / sum e_i, depth = min). Used to composite
 * per-thread framebuffers, and by the self test to check that path against the
 * single-framebuffer frame.
 */
void fb_merge(native_fb *dst, const native_fb *src);

/* Energy-weighted resolve to 8-bit RGB (Reinhard + gamma 2.2). */
void fb_resolve_rgba(const native_fb *fb, unsigned char *out_rgb);

/* Resolve and write a binary PPM (P6). Returns 0 on success. */
int fb_write_ppm(const native_fb *fb, const char *path);

/* Resolve and write one ANSI truecolor frame (2 source rows per text row). */
int fb_write_ansi(const native_fb *fb, FILE *out);

/* Total accumulated energy, for tests and stats. */
double fb_total_energy(const native_fb *fb);

#endif /* NATIVE_FB_H */
