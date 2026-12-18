#!/usr/bin/env python3
"""Tile-binned rasteriser: the batching that actually matters here.

Measured: vectorising the blob arithmetic made the frame *slower* (0.79-0.93x).
The pass is not arithmetic-bound, it is memory-bound -- at 4K it touches the
5-float-per-pixel framebuffer ~44 times over (14 GB/frame), and every splat does
its own read-modify-write round trip to DRAM.

So batch spatially instead: collect every splat, bin each one into every 32x32
tile its bounding box overlaps, then rasterise tile by tile from a tile-sized
working buffer that stays in L1/L2 and is written back to the framebuffer once.
Framebuffer traffic drops from "once per splat pixel" to "once per pixel".

Adds:
  * native_fb: a sink hook (fb_set_sink) so the existing renderer can run in
    collect mode without touching wave_wash.c;
  * wash_batch.c: hnswge_wash_cloud_tiled, which collects then tiles.
"""
import pathlib
import shutil
import sys

SRC = pathlib.Path("artifacts/hnsw-ge-live/src/native")
OUT = pathlib.Path("artifacts/wash-batch/native")

TILE_C = r'''
/*
 * wash_batch.c -- tile-binned cloud renderer.
 *
 * The wash is a scatter: hundreds of thousands of soft blobs, each doing a
 * read-modify-write on the 5-float-per-pixel framebuffer. At 4K the frame
 * touches that buffer ~44 times over, i.e. ~14 GB of traffic, and the pass
 * measured memory-bound (SIMD on the arithmetic made it slower).
 *
 * Batching by tile turns it into: collect -> bin by 32x32 tile -> rasterise each
 * tile in a cache-resident working buffer -> write the tile back once.
 */
#include "native_fb.h"
#include "wave_wash.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#define HNSWGE_EXPORT __declspec(dllexport)
#else
#define HNSWGE_EXPORT __attribute__((visibility("default")))
#endif

#define TILE 32

typedef struct {
    float x, y, r, z;
    float rgb[3];
    float amp;
} bsplat;

typedef struct {
    bsplat *v;
    size_t n;
    size_t cap;
    int overflow;
} bsink;

static void sink_push(void *ctx, float cx, float cy, float radius,
                      const float *rgb, float amp, float depth) {
    bsink *s = (bsink *)ctx;
    bsplat *p;
    if (s->n >= s->cap) { s->overflow = 1; return; }
    p = &s->v[s->n++];
    p->x = cx; p->y = cy; p->r = radius; p->z = depth;
    p->rgb[0] = rgb[0]; p->rgb[1] = rgb[1]; p->rgb[2] = rgb[2];
    p->amp = amp;
}

/* One splat, clipped to a rect of the tile buffer. Same maths as fb_wash_blob. */
static void tile_blob(float *restrict rgb_b, float *restrict energy, float *restrict depth_b,
                      int stride, int ox, int oy, int tw, int th,
                      const bsplat *s) {
    int x0, x1, y0, y1, x, y;
    float inv_r2;

    if (s->amp <= 0.0f || s->r <= 0.0f) return;
    x0 = (int)(s->x - s->r);
    x1 = (int)(s->x + s->r);
    y0 = (int)(s->y - s->r);
    y1 = (int)(s->y + s->r);
    if (x1 < 0 || y1 < 0 || x0 >= tw || y0 >= th) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > tw - 1) x1 = tw - 1;
    if (y1 > th - 1) y1 = th - 1;
    inv_r2 = 1.0f / (s->r * s->r);

    for (y = y0; y <= y1; y++) {
        const float dy = (float)y + 0.5f - s->y;
        const float dy2 = dy * dy;
        for (x = x0; x <= x1; x++) {
            const float dx = (float)x + 0.5f - s->x;
            const float d2 = (dx * dx + dy2) * inv_r2;
            const size_t idx = (size_t)y * (size_t)stride + (size_t)x;
            float w, e, k, inv;
            if (d2 > 1.0f) continue;
            w = (expf(-3.2f * d2) - 0.0408f) * 1.0425f * s->amp;
            if (w <= 0.0f) continue;
            if (s->z > depth_b[idx]) {
                w *= expf(-0.9f * (s->z - depth_b[idx]));
                if (w <= 0.0f) continue;
            }
            e = energy[idx];
            k = e + w;
            if (k > 1e-6f) {
                inv = 1.0f / k;
                rgb_b[idx * 3u + 0u] = (rgb_b[idx * 3u + 0u] * e + s->rgb[0] * w) * inv;
                rgb_b[idx * 3u + 1u] = (rgb_b[idx * 3u + 1u] * e + s->rgb[1] * w) * inv;
                rgb_b[idx * 3u + 2u] = (rgb_b[idx * 3u + 2u] * e + s->rgb[2] * w) * inv;
            }
            energy[idx] = k;
            if (s->z < depth_b[idx]) depth_b[idx] = s->z;
        }
    }
}

/* Rasterise one tile's splats from a working buffer, then write the tile back. */
static void render_tile(native_fb *fb, const bsplat *const *list, size_t n_list,
                        int tx, int ty) {
    const int tw = (tx + TILE <= fb->w) ? TILE : (fb->w - tx);
    const int th = (ty + TILE <= fb->h) ? TILE : (fb->h - ty);
    float *rgb_b, *energy, *depth_b;
    size_t i, npx;

    if (tw <= 0 || th <= 0) return;
    npx = (size_t)tw * (size_t)th;
    rgb_b = (float *)malloc(npx * 3u * sizeof(float));
    energy = (float *)malloc(npx * sizeof(float));
    depth_b = (float *)malloc(npx * sizeof(float));
    if (!rgb_b || !energy || !depth_b) { free(rgb_b); free(energy); free(depth_b); return; }

    for (i = 0; i < npx; i++) {
        const int x = (int)(i % (size_t)tw), y = (int)(i / (size_t)tw);
        const size_t g = (size_t)(ty + y) * (size_t)fb->w + (size_t)(tx + x);
        rgb_b[i * 3u + 0u] = fb->rgb[g * 3u + 0u];
        rgb_b[i * 3u + 1u] = fb->rgb[g * 3u + 1u];
        rgb_b[i * 3u + 2u] = fb->rgb[g * 3u + 2u];
        energy[i] = fb->energy[g];
        depth_b[i] = fb->depth[g];
    }

    for (i = 0; i < n_list; i++) {
        tile_blob(rgb_b, energy, depth_b, tw, tx, ty, tw, th, list[i]);
    }

    for (i = 0; i < npx; i++) {
        const int x = (int)(i % (size_t)tw), y = (int)(i / (size_t)tw);
        const size_t g = (size_t)(ty + y) * (size_t)fb->w + (size_t)(tx + x);
        fb->rgb[g * 3u + 0u] = rgb_b[i * 3u + 0u];
        fb->rgb[g * 3u + 1u] = rgb_b[i * 3u + 1u];
        fb->rgb[g * 3u + 2u] = rgb_b[i * 3u + 2u];
        fb->energy[g] = energy[i];
        fb->depth[g] = depth_b[i];
    }

    free(rgb_b);
    free(energy);
    free(depth_b);
}

static int tile_render(native_fb *fb, const bsplat *splats, size_t n_splats) {
    const int tiles_x = (fb->w + TILE - 1) / TILE;
    const int tiles_y = (fb->h + TILE - 1) / TILE;
    const size_t n_tiles = (size_t)tiles_x * (size_t)tiles_y;
    size_t *count = (size_t *)calloc(n_tiles + 1, sizeof(size_t));
    size_t *start = (size_t *)calloc(n_tiles + 1, sizeof(size_t));
    size_t *fill = (size_t *)calloc(n_tiles + 1, sizeof(size_t));
    const bsplat **entries = NULL;
    size_t total = 0, i;
    int tx, ty;

    if (!count || !start || !fill) { free(count); free(start); free(fill); return -1; }

    /* pass 1: how many tile-entries does each splat produce */
    for (i = 0; i < n_splats; i++) {
        const bsplat *s = &splats[i];
        int x0 = (int)(s->x - s->r), x1 = (int)(s->x + s->r);
        int y0 = (int)(s->y - s->r), y1 = (int)(s->y + s->r);
        if (s->amp <= 0.0f || s->r <= 0.0f) continue;
        if (x1 < 0 || y1 < 0 || x0 >= fb->w || y0 >= fb->h) continue;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 >= fb->w) x1 = fb->w - 1;
        if (y1 >= fb->h) y1 = fb->h - 1;
        for (ty = y0 / TILE; ty <= y1 / TILE; ty++) {
            for (tx = x0 / TILE; tx <= x1 / TILE; tx++) {
                count[(size_t)ty * (size_t)tiles_x + (size_t)tx]++;
                total++;
            }
        }
    }
    if (total == 0) { free(count); free(start); free(fill); return 0; }
    entries = (const bsplat **)malloc(total * sizeof(*entries));
    if (!entries) { free(count); free(start); free(fill); return -1; }

    start[0] = 0;
    for (i = 0; i < n_tiles; i++) start[i + 1] = start[i] + count[i];

    /* pass 2: fill */
    for (i = 0; i < n_splats; i++) {
        const bsplat *s = &splats[i];
        int x0 = (int)(s->x - s->r), x1 = (int)(s->x + s->r);
        int y0 = (int)(s->y - s->r), y1 = (int)(s->y + s->r);
        if (s->amp <= 0.0f || s->r <= 0.0f) continue;
        if (x1 < 0 || y1 < 0 || x0 >= fb->w || y0 >= fb->h) continue;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 >= fb->w) x1 = fb->w - 1;
        if (y1 >= fb->h) y1 = fb->h - 1;
        for (ty = y0 / TILE; ty <= y1 / TILE; ty++) {
            for (tx = x0 / TILE; tx <= x1 / TILE; tx++) {
                const size_t t = (size_t)ty * (size_t)tiles_x + (size_t)tx;
                entries[start[t] + fill[t]++] = s;
            }
        }
    }

    for (ty = 0; ty < tiles_y; ty++) {
        for (tx = 0; tx < tiles_x; tx++) {
            const size_t t = (size_t)ty * (size_t)tiles_x + (size_t)tx;
            if (count[t]) render_tile(fb, &entries[start[t]], count[t], tx * TILE, ty * TILE);
        }
    }

    free(entries);
    free(count);
    free(start);
    free(fill);
    return 0;
}

HNSWGE_EXPORT int hnswge_wash_cloud_tiled(const float *xyz, const float *rgb,
                                          const float *radius, int n_points,
                                          const float *cam_pos, const float *cam_target,
                                          float fov_deg, float energy, int taps,
                                          float absorb, int w, int h,
                                          unsigned char *rgb_out, long *out_stats) {
    wash_scene *sc;
    native_fb fb;
    wash_stats st;
    bsink sink;
    int i;

    if (!xyz || !rgb || !rgb_out || n_points <= 0 || w <= 0 || h <= 0) return -1;
    if (n_points > WASH_MAX_PRIMS) return -2;

    sc = (wash_scene *)calloc(1, sizeof(wash_scene));
    if (!sc) return -3;
    wash_scene_default(sc);
    if (cam_pos) { sc->cam_pos[0] = cam_pos[0]; sc->cam_pos[1] = cam_pos[1]; sc->cam_pos[2] = cam_pos[2]; }
    if (cam_target) { sc->cam_target[0] = cam_target[0]; sc->cam_target[1] = cam_target[1]; sc->cam_target[2] = cam_target[2]; }
    if (fov_deg > 0.0f) sc->fov_deg = fov_deg;
    if (absorb >= 0.0f) sc->absorb = absorb;

    for (i = 0; i < n_points; i++) {
        wash_prim p;
        float r;
        memset(&p, 0, sizeof(p));
        p.kind = WASH_SPHERE;
        p.center[0] = xyz[i * 3 + 0];
        p.center[1] = xyz[i * 3 + 1];
        p.center[2] = xyz[i * 3 + 2];
        p.rgb[0] = rgb[i * 3 + 0];
        p.rgb[1] = rgb[i * 3 + 1];
        p.rgb[2] = rgb[i * 3 + 2];
        r = radius ? radius[i] : 0.01f;
        if (!(r > 0.0f)) r = 0.01f;
        p.scale[0] = r; p.scale[1] = r; p.scale[2] = r;
        p.energy = energy > 0.0f ? energy : 0.8f;
        p.taps = taps > 0 ? taps : 10;
        p.spin = 0.4f + 0.05f * (float)i;
        if (wash_scene_push(sc, &p) != 0) { wash_scene_free(sc); free(sc); return -3; }
    }

    sink.cap = (size_t)n_points * (size_t)(taps > 0 ? taps : 10) * 2u + 1024u;
    sink.v = (bsplat *)malloc(sink.cap * sizeof(bsplat));
    sink.n = 0;
    sink.overflow = 0;
    if (!sink.v) { wash_scene_free(sc); free(sc); return -3; }

    if (fb_init(&fb, w, h) != 0) { free(sink.v); wash_scene_free(sc); free(sc); return -4; }

    fb_set_sink(&fb, sink_push, &sink);
    if (wash_render(sc, 0.0f, &fb, &st) != 0) {
        fb_set_sink(&fb, NULL, NULL);
        fb_free(&fb); free(sink.v); wash_scene_free(sc); free(sc);
        return -5;
    }
    fb_set_sink(&fb, NULL, NULL);

    if (tile_render(&fb, sink.v, sink.n) != 0) {
        fb_free(&fb); free(sink.v); wash_scene_free(sc); free(sc);
        return -5;
    }

    fb_resolve_rgba(&fb, rgb_out);
    if (out_stats) {
        size_t idx, px = (size_t)w * (size_t)h;
        long lit = 0;
        for (idx = 0; idx < px; idx++) if (fb.energy[idx] > 0.02f) lit++;
        out_stats[0] = (long)st.prims;
        out_stats[1] = (long)st.taps;
        out_stats[2] = st.splats;
        out_stats[3] = lit;
        out_stats[4] = (long)(st.peak_energy * 1000000.0f);
    }

    fb_free(&fb);
    free(sink.v);
    wash_scene_free(sc);
    free(sc);
    return sink.overflow ? -6 : 0;
}
'''


def main():
    if not OUT.exists():
        sys.exit("run patch_batch.py first")

    # ---- framebuffer sink hook ---------------------------------------
    h = OUT / "native_fb.h"
    t = h.read_text()
    if "fb_sink_fn" not in t:
        t = t.replace(
            "typedef struct {\n    int w;\n    int h;",
            "/* Collect mode: when set, fb_wash_blob hands the splat to the sink instead\n"
            " * of rasterising it. Lets a caller batch all splats before touching pixels. */\n"
            "typedef void (*fb_sink_fn)(void *ctx, float cx, float cy, float radius,\n"
            "                           const float *rgb, float amp, float depth);\n\n"
            "typedef struct {\n    int w;\n    int h;", 1)
        t = t.replace("    float *depth;  /* w*h   nearest wash depth (view-space z) */",
                      "    float *depth;  /* w*h   nearest wash depth (view-space z) */\n"
                      "    fb_sink_fn sink; /* NULL = rasterise normally */\n"
                      "    void *sink_ctx;", 1)
        t = t.replace("int fb_init(native_fb *fb, int w, int h);",
                      "int fb_init(native_fb *fb, int w, int h);\n"
                      "void fb_set_sink(native_fb *fb, fb_sink_fn fn, void *ctx);", 1)
        h.write_text(t)
        print("native_fb.h: sink hook")

    c = OUT / "native_fb.c"
    t = c.read_text()
    if "fb_set_sink" not in t:
        t = t.replace("    fb->w = w;\n    fb->h = h;", "    fb->w = w;\n    fb->h = h;\n"
                      "    fb->sink = NULL;\n    fb->sink_ctx = NULL;", 1)
        t = t.replace("void fb_merge(native_fb *dst, const native_fb *src) {",
                      "void fb_set_sink(native_fb *fb, fb_sink_fn fn, void *ctx) {\n"
                      "    if (!fb) return;\n    fb->sink = fn;\n    fb->sink_ctx = ctx;\n}\n\n"
                      "void fb_merge(native_fb *dst, const native_fb *src) {", 1)
        # early-out at the top of fb_wash_blob, before the sub-pixel path
        t = t.replace("    if (!fb || !rgb || amp <= 0.0f || radius <= 0.0f) return;\n    fb_depth = fb->depth;",
                      "    if (!fb || !rgb || amp <= 0.0f || radius <= 0.0f) return;\n"
                      "    if (fb->sink) {\n        fb->sink(fb->sink_ctx, cx, cy, radius, rgb, amp, depth);\n        return;\n    }\n"
                      "    fb_depth = fb->depth;", 1)
        c.write_text(t)
        print("native_fb.c: sink hook")

    (OUT / "wash_batch.c").write_text(TILE_C)
    print("wash_batch.c written (tile-binned renderer)")


if __name__ == "__main__":
    main()
