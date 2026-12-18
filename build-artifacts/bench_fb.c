/* bench_fb.c -- time the display stage (fb_resolve_rgba) on a synthetic frame.
 *
 * The wash is not timed here: this writes a framebuffer's radiance and energy
 * directly, then times the pass a viewer actually pays for -- bloom, film,
 * dither, 8-bit quantise.
 *
 *   cc -std=c99 -O2 -Inative -I. -DHNSWGE_THREADS bench_fb.c \
 *      src/native/build/{tap_gemm,wavector,tapsor,native_fb,native_threads}.o -lm -pthread
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "native_fb.h"

static double now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1000.0 + (double)t.tv_nsec / 1e6;
}

/* mode 0: every pixel lit (worst case, halo over the whole frame)
 * mode 1: a lit disc covering about 12% of the frame, the rest sky */
static void fill(native_fb *fb, int mode) {
    int x, y, c;
    const float cx = (float)fb->w * 0.5f, cy = (float)fb->h * 0.5f;
    const float r = (float)(fb->w < fb->h ? fb->w : fb->h) * 0.24f;
    for (y = 0; y < fb->h; y++) {
        for (x = 0; x < fb->w; x++) {
            const size_t i = (size_t)y * (size_t)fb->w + (size_t)x;
            int lit = 1;
            if (mode == 1) {
                const float dx = (float)x - cx, dy = (float)y - cy;
                lit = (dx * dx + dy * dy) <= r * r;
            }
            for (c = 0; c < 3; c++) {
                fb->rgb[i * 3u + (size_t)c] = lit ? (0.4f + 0.2f * (float)c) : 0.0f;
            }
            fb->energy[i] = lit ? 1.5f : 0.0f;
        }
    }
}

static double bench(int w, int h, int mode, float bloom, int runs) {
    native_fb fb;
    fb_output cfg;
    unsigned char *out;
    int i;
    double t0, ms, best = 1e9;
    if (fb_init(&fb, w, h) != 0) return -1.0;
    fill(&fb, mode);
    out = (unsigned char *)malloc((size_t)w * (size_t)h * 3u);
    if (!out) return -1.0;
    fb_output_defaults(&cfg);
    cfg.bloom_amount = bloom;
    fb_set_output(&cfg);
    fb_resolve_rgba(&fb, out);   /* warm the tables and the allocator */
    for (i = 0; i < runs; i++) {
        t0 = now_ms();
        fb_resolve_rgba(&fb, out);
        ms = now_ms() - t0;
        if (ms < best) best = ms;
    }
    free(out);
    fb_free(&fb);
    return best;
}

int main(void) {
    static const int sizes[][2] = { {480, 270}, {960, 540}, {1920, 1080} };
    int s, m;
    printf("%-10s %-14s %10s %10s %10s\n", "size", "halo", "total ms", "no bloom", "bloom ms");
    printf("(best of 40 frames each)\n");
    for (s = 0; s < 3; s++) {
        for (m = 0; m < 2; m++) {
            const double on = bench(sizes[s][0], sizes[s][1], m, 0.9f, 40);
            const double off = bench(sizes[s][0], sizes[s][1], m, 0.0f, 40);
            printf("%dx%-5d %-14s %10.2f %10.2f %10.2f\n",
                   sizes[s][0], sizes[s][1], m ? "disc 12%" : "all lit",
                   on, off, on - off);
        }
    }
    return 0;
}
