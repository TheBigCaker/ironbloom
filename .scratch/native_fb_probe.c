/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */
#include "native_fb.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/*
 * Two tables instead of the transcendentals that used to run per pixel:
 *
 *   glow     1 - exp(-energy) -- was one expf per pixel at resolve
 *   gamma    v^(1/2.2) to 8 bits -- was THREE powf per pixel at resolve
 *
 * At 1280x720 the old resolve alone issued 3.7M transcendentals a frame, which
 * is the same order as the whole wash.  A table lookup is one cache line.
 *
 * The tap envelope used to be a third table, indexed per PIXEL by d2. It is
 * now separable (see fb_sep_factors below): the falloff is a Gaussian, so one
 * expf per column and one per row replace one lookup and one integer index per
 * pixel, and the weights come out exact instead of quantised to 1/1024.
 */
#define FB_GLOW_N 1024
#define FB_GLOW_MAX 20.0f

#define FB_FILM_N 8192
#define FB_FILM_MAX 16.0f

/* film[] maps linear radiance to DISPLAY-ENCODED [0,1]: the ACES filmic curve
 * and gamma 2.2 in one lookup, so the resolve needs neither the rational
 * highlight rolloff nor a pow per channel. */
static float fb_film[FB_FILM_N];
static float fb_glow[FB_GLOW_N];
static int fb_lut_ready = 0;

static void fb_out_init(void);

static void fb_build_luts(void) {
    int i;
    if (fb_lut_ready) return;
    fb_out_init();
    for (i = 0; i < FB_FILM_N; i++) {
        const float x = (float)i / (float)(FB_FILM_N - 1) * FB_FILM_MAX;
        /* ACES filmic (Narkowicz fit): a rational rolloff, toe that keeps the
         * shadows off zero, and a shoulder that never clips -- the shape that
         * reads as film rather than as a display clamp. */
        float v = (x * (2.51f * x + 0.03f)) / (x * (2.43f * x + 0.59f) + 0.14f);
        if (!(v > 0.0f)) v = 0.0f;
        if (v > 1.0f) v = 1.0f;
        fb_film[i] = powf(v, 1.0f / 2.2f);
    }
    for (i = 0; i < FB_GLOW_N; i++) {
        const float e = (float)i / (float)(FB_GLOW_N - 1) * FB_GLOW_MAX;
        fb_glow[i] = 1.0f - expf(-e);
    }
    fb_lut_ready = 1;
}

int fb_init(native_fb *fb, int w, int h) {
    float *fb_depth;

    if (!fb || w <= 0 || h <= 0) return -1;
    fb_build_luts();
    fb->rgb = (float *)calloc((size_t)w * (size_t)h * 3u, sizeof(float));
    fb->energy = (float *)calloc((size_t)w * (size_t)h, sizeof(float));
    fb->depth = (float *)malloc((size_t)w * (size_t)h * sizeof(float));
    fb->owner = (int *)malloc((size_t)w * (size_t)h * sizeof(int));
    fb->osize = (float *)malloc((size_t)w * (size_t)h * sizeof(float));
    if (!fb->rgb || !fb->energy || !fb->depth || !fb->owner || !fb->osize) {
        fb_free(fb);
        return -1;
    }
    fb->w = w;
    fb->h = h;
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
    free(fb->owner);
    free(fb->osize);
    fb->rgb = NULL;
    fb->energy = NULL;
    fb->depth = NULL;
    fb->owner = NULL;
    fb->osize = NULL;
    fb->w = 0;
    fb->h = 0;
}

void fb_clear(native_fb *fb, const float *sky) {
    float *fb_depth;
    float *fb_energy;
    float *fb_rgb;
    int *fb_owner;
    float *fb_osize;
    size_t i, n;
    int c;
    if (!fb) return;
    fb->clears = 0;
    /* The background is no longer smeared into the radiance: the sums start at
     * zero and the sky is shown wherever the energy sum stayed at zero. */
    for (c = 0; c < 3; c++) fb->sky[c] = sky ? sky[c] : 0.0f;
    fb_depth = fb->depth;
    fb_energy = fb->energy;
    fb_rgb = fb->rgb;
    fb_owner = fb->owner;
    fb_osize = fb->osize;
    n = (size_t)fb->w * (size_t)fb->h;
    for (i = 0; i < n; i++) {
        fb_rgb[i * 3u + 0u] = 0.0f;
        fb_rgb[i * 3u + 1u] = 0.0f;
        fb_rgb[i * 3u + 2u] = 0.0f;
        fb_energy[i] = 0.0f;
        fb_depth[i] = 1e30f;
        fb_owner[i] = -1;
        fb_osize[i] = 0.0f;
    }
}

void fb_wash_blob(native_fb *fb, float cx, float cy, float radius,
                  const float *rgb, float amp, float depth, int prim_id,
                  float prim_size) {
    fb_wash_blob_rows(fb, cx, cy, radius, rgb, amp, depth, prim_id, prim_size,
                      0, fb ? fb->h - 1 : -1);
}

/*
 * THE ENVELOPE IS SEPARABLE. exp(-3.2*(dx^2+dy^2)/r^2) is
 * exp(-3.2*dx^2/r^2) * exp(-3.2*dy^2/r^2), so one expf per column and one per row
 * replace one expf per pixel: 41 + 41 calls on a 4K body splat of radius 20
 * instead of 1,681. The product is the same curve the profile table held, minus
 * the table's 1/1024 quantisation.
 *
 * The shift below (product - 0.0408, scaled by 1.0425) is the table's own curve:
 * it moves the rim to zero at d2 = 1 instead of 0.0408, so the blob has a
 * well-defined edge and out-of-ellipse pixels are skipped by w <= 0 rather than
 * costing a d2 compare.
 */
#define FB_FACTOR_STACK 256

static void fb_sep_factors(float *dst, int n, int start, float c, float inv_r2) {
    int i;
    for (i = 0; i < n; i++) {
        const float d = (float)(start + i) + 0.5f - c;
        dst[i] = expf(-3.2f * d * d * inv_r2);
    }
}

void fb_wash_blob_rows(native_fb *fb, float cx, float cy, float radius,
                       const float *rgb, float amp, float depth, int prim_id,
                       float prim_size, int row_lo, int row_hi) {
    float stack_x[FB_FACTOR_STACK], stack_y[FB_FACTOR_STACK];
    float *ex = stack_x, *ey = stack_y;
    float *fb_depth;
    float *fb_energy;
    float *fb_rgb;
    int *fb_owner;
    float *fb_osize;
    int x0, x1, y0, y1, x, y, span_x, span_y;
    float inv_r2;
    if (!fb || !rgb || amp <= 0.0f || radius <= 0.0f) return;
    fb_build_luts();
    fb_depth = fb->depth;
    fb_energy = fb->energy;
    fb_rgb = fb->rgb;
    fb_owner = fb->owner;
    fb_osize = fb->osize;

    if (radius < 0.75f) radius = 0.75f;
    x0 = (int)floorf(cx - radius);
    x1 = (int)ceilf(cx + radius);
    y0 = (int)floorf(cy - radius);
    y1 = (int)ceilf(cy + radius);
    if (x1 < 0 || y1 < 0 || x0 >= fb->w || y0 >= fb->h) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= fb->w) x1 = fb->w - 1;
    if (y1 >= fb->h) y1 = fb->h - 1;
    /* A band thread owns these rows and nothing else. */
    if (y0 < row_lo) y0 = row_lo;
    if (y1 > row_hi) y1 = row_hi;
    if (y0 > y1) return;

    span_x = x1 - x0 + 1;
    span_y = y1 - y0 + 1;
    if (span_x > FB_FACTOR_STACK) {
        ex = (float *)malloc((size_t)span_x * sizeof(float));
        if (!ex) return;
    }
    if (span_y > FB_FACTOR_STACK) {
        ey = (float *)malloc((size_t)span_y * sizeof(float));
        if (!ey) {
            if (ex != stack_x) free(ex);
            return;
        }
    }

    inv_r2 = 1.0f / (radius * radius);
    fb_sep_factors(ex, span_x, x0, cx, inv_r2);
    fb_sep_factors(ey, span_y, y0, cy, inv_r2);

    /*
     * The inner loop IS the budget: at 1280x720 it runs a few million times per
     * frame. Everything that used to be spent there is gone -- the envelope is
     * two hoisted factors instead of an expf or a table index, the accumulation
     * is premultiplied so there is no divide and no read of the old colour, and
     * the row pointers are hoisted.
     */
    for (y = y0; y <= y1; y++) {
        const float eyv = ey[y - y0];
        const size_t row = (size_t)y * (size_t)fb->w;
        float *row_rgb = fb_rgb + row * 3u;
        float *row_e = fb_energy + row;
        float *row_d = fb_depth + row;
        int *row_o = fb_owner + row;
        float *row_s = fb_osize + row;
        for (x = x0; x <= x1; x++) {
            float w;
            float *prgb;
            /*
             * Smooth TAP envelope, the same normalised Gaussian the profile
             * table held: soft inside, zero at d2 = 1. A hard rim here makes
             * overlapping taps read as separate discs.
             */
            w = (ex[x - x0] * eyv - 0.0408f) * 1.0425f * amp;
            if (w <= 0.0f) continue;

            /*
             * Nearer energy dominates and farther energy is absorbed, at two
             * strengths:
             *
             *   within a primitive   0.9  -- this is what keeps a washed
             *                               surface smooth. Measured: turning it
             *                               off turns the demo's ground plane
             *                               into rows of separate bubbles.
             *   between primitives   3.5  -- occlusion. A face two cubies back
             *                               must not paint over the one in front.
             */
            if (depth > row_d[x]) {
                const float k = (prim_id != row_o[x]) ? 3.5f : 0.9f;
                w *= expf(-k * (depth - row_d[x]));
            }
            prgb = row_rgb + (size_t)x * 3u;
            /*
             * A nearer primitive does not just win the average, it CLEARS what
             * is behind it: the energy already deposited by another primitive
             * further away is scaled down as this one arrives. Without this an
             * occlusion buffer can never hide anything, because a far splat
             * that was drawn first has already deposited its light -- which is
             * exactly why the hollow cube's back faces showed through its front
             * ones even with the whole frame ordered far to near.
             *
             * Within one primitive there is no clearing: a surface is not a
             * stack of sheets, and scaling its own taps against each other is
             * what turns a flat washed face into rows of separate bubbles.
             * Nor is the sky cleared: row_o[x] < 0 means nothing has been drawn
             * at this pixel yet, and multiplying an empty buffer is 1e5 wasted
             * expf calls on a 1080p frame.
             */
            /*
             * Clearing is for BLOCKING geometry, not for detail lying on a
             * surface. A brace, a dot, a sticker sits a fraction of the shape
             * it is glued to in front of that shape; clearing on any depth
             * difference let every one of them erase the face behind it, and the
             * hollow cube opened into holes around its own dots.
             *
             * The separation is measured in UNITS OF THE OWNING PRIMITIVE, not
             * in world units: a dot is 0.03 from a plate of size 1.0 and must
             * not clear it, a plate 2.5 behind a plate of size 1.0 must. That
             * ratio is what makes it scale free -- the same scene authored ten
             * times larger clears the same pixels.
             */
            if (depth < row_d[x] && prim_id != row_o[x] && row_o[x] >= 0 &&
                row_d[x] - depth > FB_CLEAR_REL * row_s[x]) {
                const float f = expf(-3.5f * (row_d[x] - depth));
                prgb[0] *= f;
                prgb[1] *= f;
                prgb[2] *= f;
                row_e[x] *= f;
                fb->clears++;
            }
            prgb[0] += rgb[0] * w;
            prgb[1] += rgb[1] * w;
            prgb[2] += rgb[2] * w;
            row_e[x] += w;
            if (depth < row_d[x]) {
                row_d[x] = depth;
                row_o[x] = prim_id;
                row_s[x] = prim_size;
            }
        }
    }

    if (ex != stack_x) free(ex);
    if (ey != stack_y) free(ey);
}

/* ---------------------------------------------------------------- output stage
 *
 * Radiance (what the wash accumulated) is not a picture. Between the two sit the
 * things that make a frame read as film rather than as a plot of light:
 *
 *   bloom   bright light spills past its own edges, because a lens does that
 *   curve   highlights roll off instead of clamping to white
 *   dither  the 8-bit quantise gets noise, so a smooth sky does not band
 *
 * Cost shape: the frame is NEVER materialised as linear radiance. The halo is
 * built from the framebuffer straight at half and quarter resolution (where the
 * blur lives anyway), and one full-resolution pass reads the framebuffer,
 * computes radiance, adds the halo and films it to 8 bits -- one pass over the
 * pixels, not three, and no second full-frame allocation.
 */

static fb_output fb_out;
static int fb_out_ready = 0;

static void fb_out_init(void) {
    if (fb_out_ready) return;
    /* Field by field, not a brace initialiser: a static struct initialiser is
     * one of the things the vendored drygon build leaves at zero. */
    fb_out.exposure = 1.0f;
    fb_out.bloom_threshold = 0.5f;
    fb_out.bloom_amount = 0.9f;
    fb_out.dither = 1;
    fb_out_ready = 1;
}

void fb_output_defaults(fb_output *cfg) {
    if (!cfg) return;
    cfg->exposure = 1.0f;
    cfg->bloom_threshold = 0.5f;
    cfg->bloom_amount = 0.9f;
    cfg->dither = 1;
}

void fb_set_output(const fb_output *cfg) {
    if (!cfg) return;
    fb_out = *cfg;
    fb_out_ready = 1;
}

void fb_get_output(fb_output *cfg) {
    if (!cfg) return;
    fb_out_init();
    *cfg = fb_out;
}

/* Energy gates visibility and drives the emissive gain: an untouched pixel is
 * pure sky, a hot one glows. */
static float fb_glow_gain(float e) {
    int gi;
    if (!(e > 1e-6f)) return 1.0f;
    gi = (int)(e * ((float)(FB_GLOW_N - 1) / FB_GLOW_MAX) + 0.5f);
    if (gi < 0) gi = 0;
    if (gi > FB_GLOW_N - 1) gi = FB_GLOW_N - 1;
    return 0.35f + 0.65f * fb_glow[gi];
}

/* One pixel of the framebuffer as linear radiance. */
static void fb_radiance(const native_fb *fb, size_t i, float *out) {
    const float e = fb->energy[i];
    if (e > 1e-6f) {
        const float inv = fb_glow_gain(e) / e;
        out[0] = fb->rgb[i * 3u + 0u] * inv;
        out[1] = fb->rgb[i * 3u + 1u] * inv;
        out[2] = fb->rgb[i * 3u + 2u] * inv;
    } else {
        out[0] = fb->sky[0];
        out[1] = fb->sky[1];
        out[2] = fb->sky[2];
    }
}

/* Ordered 8x8 Bayer, centred on zero and scaled to 8-bit units. */
static const unsigned char fb_bayer8[64] = {
     0, 32,  8, 40,  2, 34, 10, 42,
    48, 16, 56, 24, 50, 18, 58, 26,
    12, 44,  4, 36, 14, 46,  6, 38,
    60, 28, 52, 20, 62, 30, 54, 22,
     3, 35, 11, 43,  1, 33,  9, 41,
    51, 19, 59, 27, 49, 17, 57, 25,
    15, 47,  7, 39, 13, 45,  5, 37,
    63, 31, 55, 23, 61, 29, 53, 21
};

static float fb_bayer(int x, int y) {
    return ((float)fb_bayer8[(y & 7) * 8 + (x & 7)] + 0.5f) / 64.0f - 0.5f;
}

static float fb_film_lookup(float r) {
    int i;
    if (!(r > 0.0f)) return 0.0f; /* negative, or NaN out of a broken primitive */
    if (r >= FB_FILM_MAX) return 1.0f;
    i = (int)(r * ((float)(FB_FILM_N - 1) / FB_FILM_MAX) + 0.5f);
    if (i < 0) i = 0;
    if (i > FB_FILM_N - 1) i = FB_FILM_N - 1;
    return fb_film[i];
}

/* Bloom: half-res bright pass, separable 7-tap blur, a quarter-res octave for
 * the wide part of the glare, composited back at half res. */
enum { FB_BLOOM_BRIGHT, FB_BLOOM_DOWN, FB_BLOOM_H, FB_BLOOM_V, FB_BLOOM_UP };

static const float fb_blur_k[7] = {
    1.0f / 64.0f, 6.0f / 64.0f, 15.0f / 64.0f, 20.0f / 64.0f,
    15.0f / 64.0f, 6.0f / 64.0f, 1.0f / 64.0f
};

typedef struct {
    const native_fb *fb;
    const float *in;
    float *out;
    int w, h;   /* destination */
    int sw, sh; /* source */
    float threshold, amount;
    int op;
} fb_bloom_job;

/* 2x2 box of the source (radiance from fb, or an existing half-res buffer). */
static void fb_box2(const fb_bloom_job *j, int x, int y, float *sum, float *peak, int *n) {
    const int sx = x * 2, sy = y * 2;
    int dx, dy, c;
    *n = 0;
    *peak = 0.0f;
    sum[0] = sum[1] = sum[2] = 0.0f;
    for (dy = 0; dy < 2; dy++) {
        for (dx = 0; dx < 2; dx++) {
            const int px = sx + dx, py = sy + dy;
            float smp[3];
            if (px >= j->sw || py >= j->sh) continue;
            if (j->fb) {
                fb_radiance(j->fb, (size_t)py * (size_t)j->sw + (size_t)px, smp);
            } else {
                const size_t si = ((size_t)py * (size_t)j->sw + (size_t)px) * 3u;
                smp[0] = j->in[si + 0u];
                smp[1] = j->in[si + 1u];
                smp[2] = j->in[si + 2u];
            }
            for (c = 0; c < 3; c++) {
                sum[c] += smp[c];
                if (smp[c] > *peak) *peak = smp[c];
            }
            (*n)++;
        }
    }
}

static void fb_bloom_rows(void *arg, int slot, int lo, int hi) {
    fb_bloom_job *j = (fb_bloom_job *)arg;
    int x, y, c, k;
    (void)slot;
    for (y = lo; y < hi; y++) {
        for (x = 0; x < j->w; x++) {
            const size_t o = ((size_t)y * (size_t)j->w + (size_t)x) * 3u;
            if (j->op == FB_BLOOM_BRIGHT || j->op == FB_BLOOM_DOWN) {
                float sum[3], peak, knee = 0.0f;
                int n;
                fb_box2(j, x, y, sum, &peak, &n);
                if (j->op == FB_BLOOM_BRIGHT) {
                    /*
                     * Threshold on the PEAK of the four samples, not on their
                     * mean, and scale the average by the excess instead of
                     * subtracting from it: a one-pixel highlight averaged with
                     * three sky pixels used to fall under the threshold and
                     * vanish from the halo entirely. The knee is continuous at
                     * the threshold, which is what a bloom must be.
                     */
                    if (peak > j->threshold) knee = (peak - j->threshold) / peak;
                } else {
                    knee = 1.0f;
                }
                for (c = 0; c < 3; c++) {
                    const float avg = (n ? sum[c] / (float)n : 0.0f);
                    j->out[o + (size_t)c] = avg * knee * j->amount;
                }
            } else if (j->op == FB_BLOOM_H || j->op == FB_BLOOM_V) {
                float sum[3] = {0.0f, 0.0f, 0.0f};
                for (k = -3; k <= 3; k++) {
                    int px = x, py = y;
                    size_t si;
                    if (j->op == FB_BLOOM_H) {
                        px = x + k;
                        if (px < 0) px = 0;
                        if (px >= j->sw) px = j->sw - 1;
                    } else {
                        py = y + k;
                        if (py < 0) py = 0;
                        if (py >= j->sh) py = j->sh - 1;
                    }
                    si = ((size_t)py * (size_t)j->sw + (size_t)px) * 3u;
                    for (c = 0; c < 3; c++) sum[c] += j->in[si + (size_t)c] * fb_blur_k[k + 3];
                }
                for (c = 0; c < 3; c++) j->out[o + (size_t)c] = sum[c];
            } else {
                /* bilinear sample of the wider octave, added into the closer one */
                const float fx = ((float)x + 0.5f) * 0.5f - 0.5f;
                const float fy = ((float)y + 0.5f) * 0.5f - 0.5f;
                int x0 = (int)floorf(fx), y0 = (int)floorf(fy);
                float tx, ty;
                int x1, y1;
                if (x0 < 0) { x0 = 0; tx = 0.0f; } else if (x0 > j->sw - 1) { x0 = j->sw - 1; tx = 0.0f; } else tx = fx - (float)x0;
                if (y0 < 0) { y0 = 0; ty = 0.0f; } else if (y0 > j->sh - 1) { y0 = j->sh - 1; ty = 0.0f; } else ty = fy - (float)y0;
                x1 = (x0 + 1 < j->sw) ? x0 + 1 : x0;
                y1 = (y0 + 1 < j->sh) ? y0 + 1 : y0;
                for (c = 0; c < 3; c++) {
                    const size_t s00 = ((size_t)y0 * (size_t)j->sw + (size_t)x0) * 3u + (size_t)c;
                    const size_t s01 = ((size_t)y0 * (size_t)j->sw + (size_t)x1) * 3u + (size_t)c;
                    const size_t s10 = ((size_t)y1 * (size_t)j->sw + (size_t)x0) * 3u + (size_t)c;
                    const size_t s11 = ((size_t)y1 * (size_t)j->sw + (size_t)x1) * 3u + (size_t)c;
                    const float a = j->in[s00] + (j->in[s01] - j->in[s00]) * tx;
                    const float b = j->in[s10] + (j->in[s11] - j->in[s10]) * tx;
                    j->out[o + (size_t)c] += a + (b - a) * ty;
                }
            }
        }
    }
}

/* Returns the half-res halo (caller frees) or NULL when there is none to draw. */
static float *fb_bloom_build(const native_fb *fb, int w, int h, int *bw, int *bh) {
    const int nt = fb_thread_count();
    const int w2 = (w + 1) / 2, h2 = (h + 1) / 2;
    const int w4 = (w2 + 1) / 2, h4 = (h2 + 1) / 2;
    const size_t n2 = (size_t)w2 * (size_t)h2 * 3u;
    const size_t n4 = (size_t)w4 * (size_t)h4 * 3u;
    float *a2 = (float *)malloc(n2 * sizeof(float));
    float *b2 = (float *)malloc(n2 * sizeof(float));
    float *a4 = (float *)malloc(n4 * sizeof(float));
    float *b4 = (float *)malloc(n4 * sizeof(float));
    fb_bloom_job j;

    if (!a2 || !b2 || !a4 || !b4) {
        free(a2);
        free(b2);
        free(a4);
        free(b4);
        return NULL;
    }
    memset(a2, 0, n2 * sizeof(float));
    memset(b2, 0, n2 * sizeof(float));
    memset(a4, 0, n4 * sizeof(float));
    memset(b4, 0, n4 * sizeof(float));
    j.fb = NULL;
    j.in = NULL;
    j.threshold = fb_out.bloom_threshold;
    j.amount = fb_out.bloom_amount;

    /* Close octave: threshold straight out of the framebuffer, then blur. */
    j.op = FB_BLOOM_BRIGHT;
    j.fb = fb;
    j.out = a2;
    j.sw = w; j.sh = h; j.w = w2; j.h = h2;
    fb_parallel(nt, h2, fb_bloom_rows, &j);
    j.fb = NULL;

    j.op = FB_BLOOM_H;
    j.in = a2; j.out = b2;
    j.sw = w2; j.sh = h2; j.w = w2; j.h = h2;
    fb_parallel(nt, h2, fb_bloom_rows, &j);

    j.op = FB_BLOOM_V;
    j.in = b2; j.out = a2;
    fb_parallel(nt, h2, fb_bloom_rows, &j);

    /* Wide octave: the same halo at quarter res, half strength. */
    j.op = FB_BLOOM_DOWN;
    j.in = a2; j.out = a4;
    j.sw = w2; j.sh = h2; j.w = w4; j.h = h4;
    j.amount = 0.5f;
    fb_parallel(nt, h4, fb_bloom_rows, &j);

    j.op = FB_BLOOM_H;
    j.in = a4; j.out = b4;
    j.sw = w4; j.sh = h4; j.w = w4; j.h = h4;
    fb_parallel(nt, h4, fb_bloom_rows, &j);

    j.op = FB_BLOOM_V;
    j.in = b4; j.out = a4;
    fb_parallel(nt, h4, fb_bloom_rows, &j);

    /* Composite the wide octave into the close one, at half res. */
    j.op = FB_BLOOM_UP;
    j.in = a4; j.out = a2;
    j.sw = w4; j.sh = h4; j.w = w2; j.h = h2;
    fb_parallel(nt, h2, fb_bloom_rows, &j);

    free(b2);
    free(a4);
    free(b4);
    *bw = w2;
    *bh = h2;
    return a2;
}

/* The one full-resolution pass: radiance + halo -> film -> dither -> 8 bits. */
typedef struct {
    const native_fb *fb;
    unsigned char *out;
    int w, h;
    float exposure;
    int dither;
    const float *halo;
    int hw, hh;
} fb_film_job;

static void fb_film_rows(void *arg, int slot, int lo, int hi) {
    fb_film_job *j = (fb_film_job *)arg;
    int x, y, c;
    (void)slot;
    for (y = lo; y < hi; y++) {
        for (x = 0; x < j->w; x++) {
            const size_t i = (size_t)y * (size_t)j->w + (size_t)x;
            const float d = j->dither ? fb_bayer(x, y) : 0.0f;
            float rad[3];
            fb_radiance(j->fb, i, rad);
            if (j->halo) {
                const float fx = ((float)x + 0.5f) * 0.5f - 0.5f;
                const float fy = ((float)y + 0.5f) * 0.5f - 0.5f;
                int x0 = (int)floorf(fx), y0 = (int)floorf(fy);
                float tx, ty;
                int x1, y1;
                if (x0 < 0) { x0 = 0; tx = 0.0f; } else if (x0 > j->hw - 1) { x0 = j->hw - 1; tx = 0.0f; } else tx = fx - (float)x0;
                if (y0 < 0) { y0 = 0; ty = 0.0f; } else if (y0 > j->hh - 1) { y0 = j->hh - 1; ty = 0.0f; } else ty = fy - (float)y0;
                x1 = (x0 + 1 < j->hw) ? x0 + 1 : x0;
                y1 = (y0 + 1 < j->hh) ? y0 + 1 : y0;
                for (c = 0; c < 3; c++) {
                    const size_t s00 = ((size_t)y0 * (size_t)j->hw + (size_t)x0) * 3u + (size_t)c;
                    const size_t s01 = ((size_t)y0 * (size_t)j->hw + (size_t)x1) * 3u + (size_t)c;
                    const size_t s10 = ((size_t)y1 * (size_t)j->hw + (size_t)x0) * 3u + (size_t)c;
                    const size_t s11 = ((size_t)y1 * (size_t)j->hw + (size_t)x1) * 3u + (size_t)c;
                    const float a = j->halo[s00] + (j->halo[s01] - j->halo[s00]) * tx;
                    const float b = j->halo[s10] + (j->halo[s11] - j->halo[s10]) * tx;
                    rad[c] += a + (b - a) * ty;
                }
            }
            for (c = 0; c < 3; c++) {
                const float v = fb_film_lookup(rad[c] * j->exposure);
                int b = (int)(v * 255.0f + 0.5f + d);
                if (b < 0) b = 0;
                if (b > 255) b = 255;
                j->out[i * 3u + (size_t)c] = (unsigned char)b;
            }
        }
    }
}

void fb_resolve_rgba(const native_fb *fb, unsigned char *out_rgb) {
    fb_film_job fj;
    float *halo = NULL;
    int bw = 0, bh = 0;
    const int w = fb ? fb->w : 0, h = fb ? fb->h : 0;

    if (!fb || !out_rgb || w <= 0 || h <= 0) return;
    fb_build_luts();

    if (fb_out.bloom_amount > 0.0f) halo = fb_bloom_build(fb, w, h, &bw, &bh);
    fj.fb = fb;
    fj.out = out_rgb;
    fj.w = w;
    fj.h = h;
    fj.exposure = fb_out.exposure;
    fj.dither = fb_out.dither;
    fj.halo = halo;
    fj.hw = bw;
    fj.hh = bh;
    fb_parallel(fb_thread_count(), h, fb_film_rows, &fj);
    free(halo);
}

/* Horizontal half of the reconstruction: one source row -> one output row. */
static void fb_expand_row(const unsigned char *srow, unsigned char *drow, int out_w,
                          const size_t *x0_off, const size_t *x1_off, const float *xw) {
    int x, c;
    for (x = 0; x < out_w; x++) {
        const size_t a = x0_off[x];
        const size_t b = x1_off[x];
        const float t = xw[x];
        unsigned char *d = drow + (size_t)x * 3u;
        if (t < 1e-6f) {
            /* integer step: an exact copy, which is most of a 16K upscale */
            d[0] = srow[a + 0u];
            d[1] = srow[a + 1u];
            d[2] = srow[a + 2u];
            continue;
        }
        for (c = 0; c < 3; c++) {
            const float v = (float)srow[a + (size_t)c] +
                            ((float)srow[b + (size_t)c] - (float)srow[a + (size_t)c]) * t;
            d[(size_t)c] = (unsigned char)(v + 0.5f);
        }
    }
}

typedef struct {
    const unsigned char *src;
    unsigned char *out;
    int sw, sh, out_w, out_h;
    const size_t *x0_off;
    const size_t *x1_off;
    const float *xw;
} fb_scale_job;

typedef struct {
    const unsigned char *src;
    unsigned char *out;
    int sw, sh, out_w, out_h;
    int sx, sy; /* exact integer scale factors */
} fb_runfill_job;

/*
 * INTEGER RUN-FILL. When the output is an exact multiple of the rendered frame
 * there is nothing to interpolate: source pixel i becomes a run of sx identical
 * output pixels and source row y becomes sy identical output rows. So the
 * horizontal pass writes each pixel as one 4-byte store (3 bytes plus the spare
 * the next store overwrites) and the vertical pass is a memcpy of the finished
 * row. The old path wrote three separate bytes per output pixel through a table
 * of weights it did not need -- 49.8 million byte stores for a 16K frame.
 */
static void fb_runfill_rows(void *arg, int slot, int lo, int hi) {
    fb_runfill_job *j = (fb_runfill_job *)arg;
    unsigned char *row;
    int y, i, k;
    (void)slot;
    if (hi <= lo) return;
    row = (unsigned char *)malloc((size_t)j->out_w * 3u + 4u);
    if (!row) return;

    for (y = lo; y < hi; y++) {
        const unsigned char *s = j->src + (size_t)y * (size_t)j->sw * 3u;
        unsigned char *d = row;
        unsigned char *dst = j->out + (size_t)y * (size_t)j->sy * (size_t)j->out_w * 3u;
        const size_t row_bytes = (size_t)j->out_w * 3u;

        for (i = 0; i < j->sw; i++) {
            const unsigned int v = (unsigned int)s[(size_t)i * 3u + 0u] |
                                   ((unsigned int)s[(size_t)i * 3u + 1u] << 8) |
                                   ((unsigned int)s[(size_t)i * 3u + 2u] << 16);
            for (k = 0; k < j->sx; k++) {
                memcpy(d, &v, 4);
                d += 3;
            }
        }
        for (k = 0; k < j->sy; k++) {
            memcpy(dst, row, row_bytes);
            dst += row_bytes;
        }
    }
    free(row);
}

/* One row band of the reconstruction. Each band keeps its own two expanded
 * rows, so no two threads ever touch the same output byte. */
static void fb_scale_rows(void *arg, int slot, int lo, int hi) {
    fb_scale_job *j = (fb_scale_job *)arg;
    unsigned char *rowA, *rowB;
    int x, y;
    int lastA = -1, lastB = -1;
    (void)slot;
    if (hi <= lo) return;
    rowA = (unsigned char *)malloc((size_t)j->out_w * 3u);
    rowB = (unsigned char *)malloc((size_t)j->out_w * 3u);
    if (!rowA || !rowB) {
        free(rowA);
        free(rowB);
        return;
    }
    for (y = lo; y < hi; y++) {
        const float fy = ((float)y + 0.5f) * (float)j->sh / (float)j->out_h - 0.5f;
        int y0 = (int)floorf(fy);
        float ty = fy - (float)y0;
        int y1;
        unsigned char *d;
        if (y0 < 0) { y0 = 0; ty = 0.0f; }
        if (y0 > j->sh - 1) { y0 = j->sh - 1; ty = 0.0f; }
        y1 = (y0 + 1 < j->sh) ? y0 + 1 : y0;

        if (lastA != y0) {
            fb_expand_row(j->src + (size_t)y0 * (size_t)j->sw * 3u, rowA, j->out_w,
                          j->x0_off, j->x1_off, j->xw);
            lastA = y0;
        }
        if (lastB != y1) {
            fb_expand_row(j->src + (size_t)y1 * (size_t)j->sw * 3u, rowB, j->out_w,
                          j->x0_off, j->x1_off, j->xw);
            lastB = y1;
        }

        d = j->out + (size_t)y * (size_t)j->out_w * 3u;
        if (ty < 1e-6f) {
            /* The row lands exactly on a source row: no blend to do.  At 8x
             * vertical scaling this is seven output rows in eight. */
            memcpy(d, rowA, (size_t)j->out_w * 3u);
            continue;
        }
        for (x = 0; x < j->out_w * 3; x++) {
            const int a = (int)rowA[x];
            const int b = (int)rowB[x];
            d[x] = (unsigned char)(a + (int)((float)(b - a) * ty + 0.5f));
        }
    }
    free(rowA);
    free(rowB);
}

void fb_resolve_scaled(const native_fb *fb, unsigned char *out_rgb, int out_w, int out_h) {
    unsigned char *src;
    int sw, sh, x;
    size_t *x0_off, *x1_off;
    float *xw;
    fb_scale_job job;

    if (!fb || !out_rgb || out_w <= 0 || out_h <= 0) return;
    sw = fb->w;
    sh = fb->h;
    if (sw <= 0 || sh <= 0) return;

    src = (unsigned char *)malloc((size_t)sw * (size_t)sh * 3u);
    x0_off = (size_t *)malloc((size_t)out_w * sizeof(size_t));
    x1_off = (size_t *)malloc((size_t)out_w * sizeof(size_t));
    xw = (float *)malloc((size_t)out_w * sizeof(float));
    if (!src || !x0_off || !x1_off || !xw) {
        free(src);
        free(x0_off);
        free(x1_off);
        free(xw);
        return;
    }
    fb_resolve_rgba(fb, src);

    /* Exact integer upscale: spans, not a resample. */
    if (out_w % sw == 0 && out_h % sh == 0) {
        fb_runfill_job rj;
        const int sx = out_w / sw;
        const int sy = out_h / sh;
        if (sx >= 1 && sy >= 1) {
            rj.src = src;
            rj.out = out_rgb;
            rj.sw = sw;
            rj.sh = sh;
            rj.out_w = out_w;
            rj.out_h = out_h;
            rj.sx = sx;
            rj.sy = sy;
            fb_parallel(fb_thread_count(), sh, fb_runfill_rows, &rj);
            free(src);
            free(x0_off);
            free(x1_off);
            free(xw);
            return;
        }
    }

    /* The horizontal source column and weight of every output column, once. */
    for (x = 0; x < out_w; x++) {
        const float fx = ((float)x + 0.5f) * (float)sw / (float)out_w - 0.5f;
        int x0 = (int)floorf(fx);
        float t = fx - (float)x0;
        int x1;
        if (x0 < 0) { x0 = 0; t = 0.0f; }
        if (x0 > sw - 1) { x0 = sw - 1; t = 0.0f; }
        x1 = (x0 + 1 < sw) ? x0 + 1 : x0;
        x0_off[x] = (size_t)x0 * 3u;
        x1_off[x] = (size_t)x1 * 3u;
        xw[x] = t;
    }

    /* Rows are independent, so the reconstruction runs one job per band. */
    job.src = src;
    job.out = out_rgb;
    job.sw = sw;
    job.sh = sh;
    job.out_w = out_w;
    job.out_h = out_h;
    job.x0_off = x0_off;
    job.x1_off = x1_off;
    job.xw = xw;
    fb_parallel(fb_thread_count(), out_h, fb_scale_rows, &job);

    free(src);
    free(x0_off);
    free(x1_off);
    free(xw);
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
