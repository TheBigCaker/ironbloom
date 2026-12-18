#!/usr/bin/env python3
"""Engine v2: same wash, restructured so it can be driven at body scale.

Levers, each measured against v1 in artifacts/ww-scratch:

  * wash_shape_op built the 12x9 shape operator per primitive with
    tap_string_direction() (sin/cos/pow) + a full SH basis. The directions are
    constant across primitives, so the matrix is cached and only the per-prim
    gain is applied.
  * the tap energy block called tapsor_gather() (12 copies), wavector_sample()
    (2 trig per string) and cos/sin(spin_phase) inside the string loop. It is
    now one fused pass over the tapsor's amp/phase cells: 12 cos, no copies.
  * fb_wash_blob divided by k three times per pixel and ran a 4-pixel expf
    loop for blobs smaller than a pixel. Reciprocal once, and a 1-pixel path.
  * wash_render split into wash_order_build + wash_render_ordered so several
    threads can wash disjoint slices of one far-to-near order into their own
    framebuffers, which are then energy-merged.

Output: artifacts/ww-scratch2/native, plus a threaded ABI in wash_cloud.c.
"""
import pathlib
import shutil
import sys

LIVE = pathlib.Path("artifacts/hnsw-ge-live/src/native")
OUT = pathlib.Path("artifacts/ww-scratch2/native")

MARK_END = "/* --------------------------------------------------- field -> washed frame */"
MARK_START = "int wash_render(const wash_scene *s, float t, native_fb *fb, wash_stats *stats) {"


def must(text, old, new, what):
    n = text.count(old)
    if n != 1:
        sys.exit("patch target %r matched %d times (want 1)" % (what, n))
    return text.replace(old, new)


CACHE_AND_SPLIT = r'''
/* ------------------------------------------------- cached shape operator */

/* The 12 string directions are constants of the basis, so the shape operator's
 * un-gained half never changes: compute it once. v1 rebuilt it per primitive
 * with 12 sin/cos/pow calls, which was a third of the per-prim cost. */
static float g_shape_dir[TAP_STRINGS][WASH_BASIS];
static int g_shape_ready = 0;

static void wash_shape_cache(void) {
    int s, b;
    if (g_shape_ready) return;
    for (s = 0; s < TAP_STRINGS; s++) {
        double dir[3];
        float d[3];
        float basis[WASH_BASIS];
        tap_string_direction(s, dir);
        v3_set(d, (float)dir[0], (float)dir[1], (float)dir[2]);
        wash_sh_basis(d, basis);
        for (b = 0; b < WASH_BASIS; b++) g_shape_dir[s][b] = basis[b];
    }
    g_shape_ready = 1;
}

static void wash_shape_op_cached(const wash_prim *p, float op[TAP_STRINGS * WASH_BASIS]) {
    int s, b;
    wash_shape_cache();
    for (s = 0; s < TAP_STRINGS; s++) {
        const float gain = (float)(1.0 / (1.0 + 0.12 * (double)s)) * (0.35f + 0.65f * p->energy);
        for (b = 0; b < WASH_BASIS; b++) op[s * WASH_BASIS + b] = g_shape_dir[s][b] * gain;
    }
}

/* ------------------------------------------------------- wash order */

/* Farthest-first, deterministic on equal depth (lower index first: the same
 * tie-break the old stable insertion sort used). */
static int wash_order_cmp(const void *a, const void *b) {
    const wash_prim_order *pa = (const wash_prim_order *)a;
    const wash_prim_order *pb = (const wash_prim_order *)b;
    if (pa->z < pb->z) return 1;
    if (pa->z > pb->z) return -1;
    if (pa->idx < pb->idx) return -1;
    if (pa->idx > pb->idx) return 1;
    return 0;
}

int wash_order_build(const wash_scene *s, int *out_idx, int cap) {
    wash_cam cam;
    wash_prim_order *order;
    int i, n;

    if (!s || !out_idx) return -1;
    n = s->n_prims;
    if (n > cap) n = cap;
    if (n <= 0) return 0;

    /* Only depth is read from the projection, and depth does not depend on the
     * framebuffer size, so a 2x2 camera is enough to order the scene. */
    wash_cam_build(s, 2, 2, &cam);
    order = (wash_prim_order *)malloc(sizeof(wash_prim_order) * (size_t)n);
    if (!order) return -1;
    for (i = 0; i < n; i++) {
        float sx, sy, z;
        order[i].idx = i;
        order[i].z = wash_project(&cam, s->prims[i].center, &sx, &sy, &z) ? z : 1.0e30f;
    }
    qsort(order, (size_t)n, sizeof(wash_prim_order), wash_order_cmp);
    for (i = 0; i < n; i++) out_idx[i] = order[i].idx;
    free(order);
    return n;
}
'''

# the comparator body itself comes from v1 (wave_wash.c already has it after
# the scratch patch); we re-declare only when it moved above its definition.


def build_ordered(body):
    """Turn v1's wash_render body into a slice renderer over a prepared order."""
    i_loop = body.index("    for (i = 0; i < n_order; i++) {")
    i_stats = body.index("    if (stats) {\n        size_t idx, n")
    loop = body[i_loop:i_stats]
    loop = must(loop, "    for (i = 0; i < n_order; i++) {",
                "    for (i = start; i < end; i++) {", "loop bounds")
    loop = must(loop, "const wash_prim *p = &s->prims[order[i].idx];",
                "const wash_prim *p = &s->prims[order[i]];", "prim lookup")
    return loop


FUSED_ENERGY_OLD = '''            {
                wavector tw;
                double mix = 0.0, wsum = 0.0;
                const double spin_phase = (double)p->spin * (double)t;
                int m;
                tapsor_gather(&ts, 0, k, &tw);
                for (m = 0; m < TAP_STRINGS; m++) {
                    const tap_complex smp = wavector_sample(&tw, m);
                    mix += (double)tw.amp[m] * (smp.r * cos(spin_phase) - smp.i * sin(spin_phase));
                    wsum += (double)tw.amp[m];
                }
                h->amp = sqrtf(tapsor_tap_energy(&ts, 0, k));'''

FUSED_ENERGY_NEW = '''            {
                /*
                 * Fused tap energy. v1 gathered the tap into a wavector, called
                 * wavector_sample per string (two trig each) and computed
                 * cos/sin(spin_phase) inside the loop: ~36 trig per tap. The
                 * sample's rotation by spin_phase is amplitude * cos(phase +
                 * spin_phase), so one pass over the tapsor cells is enough.
                 */
                double mix = 0.0, wsum = 0.0, e2 = 0.0;
                const double spin_phase = (double)p->spin * (double)t;
                const float *ts_amp = ts.amp;
                const float *ts_phase = ts.phase;
                const int stride = ts.n_taps;
                int m;
                for (m = 0; m < TAP_STRINGS; m++) {
                    const size_t cell = (size_t)m * (size_t)stride + (size_t)k;
                    const double a = (double)ts_amp[cell];
                    mix += a * cos((double)ts_phase[cell] + spin_phase);
                    wsum += a;
                    e2 += a * a;
                }
                h->amp = sqrtf((float)e2);'''


def main():
    if OUT.exists():
        shutil.rmtree(OUT)
    OUT.mkdir(parents=True)
    for f in LIVE.glob("*.c"):
        shutil.copy2(f, OUT / f.name)
    for f in LIVE.glob("*.h"):
        shutil.copy2(f, OUT / f.name)
    shutil.copy2(LIVE / "Makefile", OUT / "Makefile")

    # ---- header: cap + the split renderer -------------------------------
    h = (OUT / "wave_wash.h").read_text()
    h = must(h, "#define WASH_MAX_PRIMS 64",
             "#ifndef WASH_MAX_PRIMS\n#define WASH_MAX_PRIMS 131072\n#endif", "cap")
    h = must(h, "/* The wash pass. `t` advances every primitive's tap phase. */\nint wash_render(const wash_scene *s, float t, native_fb *fb, wash_stats *stats);",
             "/* The wash pass. `t` advances every primitive's tap phase. */\n"
             "int wash_render(const wash_scene *s, float t, native_fb *fb, wash_stats *stats);\n"
             "\n"
             "/* Same pass, split for threads: `order` is the far-to-near index list\n"
             " * from wash_order_build, and [start, end) selects this thread's slice.\n"
             " * Each thread needs its own `fb`; merge them energy-weighted. */\n"
             "int wash_order_build(const wash_scene *s, int *out_idx, int cap);\n"
             "int wash_render_ordered(const wash_scene *s, float t, native_fb *fb, wash_stats *stats,\n"
             "                        const int *order, int start, int end);", "prototypes")
    (OUT / "wave_wash.h").write_text(h)

    # ---- wave_wash.c ----------------------------------------------------
    c = (OUT / "wave_wash.c").read_text()
    if "#include <stdlib.h>" not in c:
        c = must(c, '#include "wave_wash.h"', '#include "wave_wash.h"\n#include <stdlib.h>', "stdlib")

    start = c.index(MARK_START)
    end = c.index(MARK_END)
    v1 = c[start:end]
    loop = build_ordered(v1)
    loop = must(loop, "wash_shape_op(p, op);", "wash_shape_op_cached(p, op);", "shape op")
    loop = must(loop, FUSED_ENERGY_OLD, FUSED_ENERGY_NEW, "fused energy")

    new_region = (
        CACHE_AND_SPLIT + "\n"
        + "int wash_render_ordered(const wash_scene *s, float t, native_fb *fb, wash_stats *stats,\n"
          "                        const int *order, int start, int end) {\n"
          "    wash_cam cam;\n"
          "    tapsor ts;\n"
          "    int i;\n"
          "\n"
          "    if (!s || !fb || !order) return -1;\n"
          "    if (stats) memset(stats, 0, sizeof(*stats));\n"
          "    if (start < 0) start = 0;\n"
          "    if (end > s->n_prims) end = s->n_prims;\n"
          "    if (start >= end) return 0;\n"
          "\n"
          "    fb_clear(fb, s->sky);\n"
          "    wash_cam_build(s, fb->w, fb->h, &cam);\n"
          "    if (tapsor_init(&ts, 1, TAP_STRINGS, WASH_MAX_TAPS) != 0) return -1;\n"
          "\n"
        + loop.rstrip() + "\n"
        + "\n"
          "    if (stats) {\n"
          "        size_t idx, n = (size_t)fb->w * (size_t)fb->h;\n"
          "        const float *fb_energy = fb->energy;\n"
          "        stats->prims = end - start;\n"
          "        for (idx = 0; idx < n; idx++) {\n"
          "            if (fb_energy[idx] > 0.02f) stats->pixels++;\n"
          "        }\n"
          "    }\n"
          "    tapsor_free(&ts);\n"
          "    return 0;\n"
          "}\n"
          "\n"
          "int wash_render(const wash_scene *s, float t, native_fb *fb, wash_stats *stats) {\n"
          "    int *order;\n"
          "    int n;\n"
          "    if (!s || !fb) return -1;\n"
          "    if (s->n_prims <= 0) return -1;\n"
          "    order = (int *)malloc(sizeof(int) * (size_t)s->n_prims);\n"
          "    if (!order) return -1;\n"
          "    n = wash_order_build(s, order, s->n_prims);\n"
          "    if (n < 0) { free(order); return -1; }\n"
          "    if (wash_render_ordered(s, t, fb, stats, order, 0, n) != 0) {\n"
          "        free(order);\n"
          "        return -1;\n"
          "    }\n"
          "    free(order);\n"
          "    return 0;\n"
          "}\n\n"
    )
    c = c[:start] + new_region + c[end:]
    (OUT / "wave_wash.c").write_text(c)

    # ---- native_fb.c: one reciprocal, and a sub-pixel fast path ---------
    fb = (OUT / "native_fb.c").read_text()
    fb = must(fb,
              "    if (radius < 0.75f) radius = 0.75f;\n"
              "    x0 = (int)floorf(cx - radius);",
              "    if (radius < 0.75f) radius = 0.75f;\n"
              "\n"
              "    /*\n"
              "     * A blob smaller than a pixel is a pixel. The general path below\n"
              "     * runs four expf calls to work that out. At body scale most taps on\n"
              "     * a 480p frame and every tap on a 4K frame still land here, so this\n"
              "     * is worth the branch.\n"
              "     */\n"
              "    if (radius < 0.9f) {\n"
              "        const int px = (int)floorf(cx + 0.5f);\n"
              "        const int py = (int)floorf(cy + 0.5f);\n"
              "        size_t idx;\n"
              "        float w, e, k, inv;\n"
              "        if (px < 0 || py < 0 || px >= fb->w || py >= fb->h) return;\n"
              "        idx = (size_t)py * (size_t)fb->w + (size_t)px;\n"
              "        w = amp;\n"
              "        if (depth > fb_depth[idx]) {\n"
              "            w *= expf(-0.9f * (depth - fb_depth[idx]));\n"
              "        }\n"
              "        if (w <= 0.0f) return;\n"
              "        e = fb_energy[idx];\n"
              "        k = e + w;\n"
              "        if (k > 1e-6f) {\n"
              "            inv = 1.0f / k;\n"
              "            fb_rgb[idx * 3u + 0u] = (fb_rgb[idx * 3u + 0u] * e + rgb[0] * w) * inv;\n"
              "            fb_rgb[idx * 3u + 1u] = (fb_rgb[idx * 3u + 1u] * e + rgb[1] * w) * inv;\n"
              "            fb_rgb[idx * 3u + 2u] = (fb_rgb[idx * 3u + 2u] * e + rgb[2] * w) * inv;\n"
              "        }\n"
              "        fb_energy[idx] = k;\n"
              "        if (depth < fb_depth[idx]) fb_depth[idx] = depth;\n"
              "        return;\n"
              "    }\n"
              "\n"
              "    x0 = (int)floorf(cx - radius);", "subpixel path")

    fb = must(fb,
              "            e = fb_energy[idx];\n"
              "            k = e + w;\n"
              "            if (k > 1e-6f) {\n"
              "                fb_rgb[idx * 3u + 0u] = (fb_rgb[idx * 3u + 0u] * e + rgb[0] * w) / k;\n"
              "                fb_rgb[idx * 3u + 1u] = (fb_rgb[idx * 3u + 1u] * e + rgb[1] * w) / k;\n"
              "                fb_rgb[idx * 3u + 2u] = (fb_rgb[idx * 3u + 2u] * e + rgb[2] * w) / k;\n",
              "            e = fb_energy[idx];\n"
              "            k = e + w;\n"
              "            if (k > 1e-6f) {\n"
              "                /* one reciprocal instead of three divisions per pixel */\n"
              "                const float inv_k = 1.0f / k;\n"
              "                fb_rgb[idx * 3u + 0u] = (fb_rgb[idx * 3u + 0u] * e + rgb[0] * w) * inv_k;\n"
              "                fb_rgb[idx * 3u + 1u] = (fb_rgb[idx * 3u + 1u] * e + rgb[1] * w) * inv_k;\n"
              "                fb_rgb[idx * 3u + 2u] = (fb_rgb[idx * 3u + 2u] * e + rgb[2] * w) * inv_k;\n",
              "reciprocal")
    (OUT / "native_fb.c").write_text(fb)

    # ---- wash_cloud.c: single + threaded cloud ABI ----------------------
    (OUT / "wash_cloud.c").write_text(CLOUD_C)
    print("engine v2 at", OUT)
    print("  cap:", [l for l in (OUT / "wave_wash.h").read_text().splitlines() if "WASH_MAX_PRIMS " in l][:1])
    print("  ordered renderer:", "wash_render_ordered" in (OUT / "wave_wash.c").read_text())
    print("  fused energy:", "e2 += a * a" in (OUT / "wave_wash.c").read_text())
    print("  subpixel path:", "A blob smaller than a pixel is a pixel" in (OUT / "native_fb.c").read_text())


CLOUD_C = r'''
/* wash_cloud.c -- host point cloud ABI for the wave wash: explicit camera,
 * per-point radius, and a threaded variant that washes disjoint slices of one
 * far-to-near order into per-thread framebuffers and energy-merges them.
 *
 * out_stats: {prims, taps, splats, pixels, peak_micro}   (peak in 1e-6 units)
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

static int cloud_fill_scene(wash_scene *sc, const float *xyz, const float *rgb,
                            const float *radius, int n_points,
                            const float *cam_pos, const float *cam_target,
                            float fov_deg, float energy, int taps, float absorb) {
    int i;
    wash_scene_default(sc);
    sc->n_prims = 0;
    if (cam_pos) {
        sc->cam_pos[0] = cam_pos[0];
        sc->cam_pos[1] = cam_pos[1];
        sc->cam_pos[2] = cam_pos[2];
    }
    if (cam_target) {
        sc->cam_target[0] = cam_target[0];
        sc->cam_target[1] = cam_target[1];
        sc->cam_target[2] = cam_target[2];
    }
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
        p.scale[0] = r;
        p.scale[1] = r;
        p.scale[2] = r;
        p.energy = energy > 0.0f ? energy : 0.8f;
        p.taps = taps > 0 ? taps : 10;
        p.spin = 0.4f + 0.05f * (float)i;
        sc->prims[sc->n_prims++] = p;
    }
    return sc->n_prims;
}

static void stats_out(const wash_stats *st, long *out) {
    out[0] = (long)st->prims;
    out[1] = (long)st->taps;
    out[2] = st->splats;
    out[3] = st->pixels;
    out[4] = (long)(st->peak_energy * 1000000.0f);
}

HNSWGE_EXPORT int hnswge_wash_cloud(const float *xyz, const float *rgb,
                                    const float *radius, int n_points,
                                    const float *cam_pos, const float *cam_target,
                                    float fov_deg, float energy, int taps,
                                    float absorb, int w, int h,
                                    unsigned char *rgb_out, long *out_stats) {
    wash_scene *sc;
    native_fb fb;
    wash_stats st;
    int rc;

    if (!xyz || !rgb || !rgb_out || n_points <= 0 || w <= 0 || h <= 0) return -1;
    if (n_points > WASH_MAX_PRIMS) return -2;

    sc = (wash_scene *)malloc(sizeof(wash_scene));
    if (!sc) return -3;
    cloud_fill_scene(sc, xyz, rgb, radius, n_points, cam_pos, cam_target,
                     fov_deg, energy, taps, absorb);

    if (fb_init(&fb, w, h) != 0) { free(sc); return -4; }
    rc = wash_render(sc, 0.0f, &fb, &st);
    if (rc == 0) fb_resolve_rgba(&fb, rgb_out);
    fb_free(&fb);
    if (rc == 0 && out_stats) stats_out(&st, out_stats);
    free(sc);
    return rc == 0 ? 0 : -5;
}

/* ---- threaded ------------------------------------------------------- */

typedef struct {
    const wash_scene *sc;
    native_fb *fb;
    wash_stats st;
    const int *order;
    int from;
    int to;
} wash_job;

static void *wash_thread(void *arg) {
    wash_job *j = (wash_job *)arg;
    if (wash_render_ordered(j->sc, 0.0f, j->fb, &j->st, j->order, j->from, j->to) != 0) {
        j->st.prims = -1;
    }
    return NULL;
}

/* Energy-weighted merge: rgb = sum(rgb_t * e_t) / sum(e_t), depth = min. That is
 * the same blend fb_wash_blob applies per pixel, applied across threads. */
static void wash_merge(native_fb *dst, const native_fb *src) {
    const size_t n = (size_t)dst->w * (size_t)dst->h;
    size_t i;
    for (i = 0; i < n; i++) {
        const float e = src->energy[i];
        if (e <= 0.0f) continue;
        {
            const float d = dst->energy[i];
            const float k = d + e;
            const float inv = 1.0f / k;
            dst->rgb[i * 3u + 0u] = (dst->rgb[i * 3u + 0u] * d + src->rgb[i * 3u + 0u] * e) * inv;
            dst->rgb[i * 3u + 1u] = (dst->rgb[i * 3u + 1u] * d + src->rgb[i * 3u + 1u] * e) * inv;
            dst->rgb[i * 3u + 2u] = (dst->rgb[i * 3u + 2u] * d + src->rgb[i * 3u + 2u] * e) * inv;
            dst->energy[i] = k;
            if (src->depth[i] < dst->depth[i]) dst->depth[i] = src->depth[i];
        }
    }
}

/* threads <= 1 falls through to the single-framebuffer pass. */
HNSWGE_EXPORT int hnswge_wash_cloud_mt(const float *xyz, const float *rgb,
                                       const float *radius, int n_points,
                                       const float *cam_pos, const float *cam_target,
                                       float fov_deg, float energy, int taps,
                                       float absorb, int w, int h, int threads,
                                       unsigned char *rgb_out, long *out_stats) {
    wash_scene *sc;
    native_fb *fbs = NULL;
    wash_job *jobs = NULL;
    pthread_t *tids = NULL;
    int *order = NULL;
    wash_stats total;
    int i, t, rc = 0, n = 0;

    if (!xyz || !rgb || !rgb_out || n_points <= 0 || w <= 0 || h <= 0) return -1;
    if (n_points > WASH_MAX_PRIMS) return -2;
    if (threads > 64) threads = 64;

    sc = (wash_scene *)malloc(sizeof(wash_scene));
    order = (int *)malloc(sizeof(int) * (size_t)n_points);
    if (!sc || !order) { free(sc); free(order); return -3; }
    cloud_fill_scene(sc, xyz, rgb, radius, n_points, cam_pos, cam_target,
                     fov_deg, energy, taps, absorb);
    n = wash_order_build(sc, order, n_points);
    if (n < 0 || threads <= 1) {
        native_fb fb;
        wash_stats st;
        if (fb_init(&fb, w, h) != 0) { free(sc); free(order); return -4; }
        rc = wash_render_ordered(sc, 0.0f, &fb, &st, order, 0, n);
        if (rc == 0) fb_resolve_rgba(&fb, rgb_out);
        fb_free(&fb);
        if (rc == 0 && out_stats) stats_out(&st, out_stats);
        free(sc);
        free(order);
        return rc == 0 ? 0 : -5;
    }

    fbs = (native_fb *)calloc((size_t)threads, sizeof(native_fb));
    jobs = (wash_job *)calloc((size_t)threads, sizeof(wash_job));
    tids = (pthread_t *)calloc((size_t)threads, sizeof(pthread_t));
    if (!fbs || !jobs || !tids) rc = -3;

    for (t = 0; rc == 0 && t < threads; t++) {
        if (fb_init(&fbs[t], w, h) != 0) { rc = -4; break; }
        jobs[t].sc = sc;
        jobs[t].fb = &fbs[t];
        jobs[t].order = order;
        jobs[t].from = (int)((long)n * t / threads);
        jobs[t].to = (int)((long)n * (t + 1) / threads);
        memset(&jobs[t].st, 0, sizeof(jobs[t].st));
        if (pthread_create(&tids[t], NULL, wash_thread, &jobs[t]) != 0) {
            /* run this slice inline rather than losing it */
            wash_thread(&jobs[t]);
            tids[t] = 0;
        }
    }

    for (t = 0; t < threads; t++) {
        if (tids[t]) pthread_join(tids[t], NULL);
    }

    if (rc == 0) {
        memset(&total, 0, sizeof(total));
        for (t = 1; t < threads; t++) wash_merge(&fbs[0], &fbs[t]);
        for (t = 0; t < threads; t++) {
            if (jobs[t].st.prims < 0) { rc = -5; break; }
            total.taps += jobs[t].st.taps;
            total.splats += jobs[t].st.splats;
            total.matmul_ops += jobs[t].st.matmul_ops;
            if (jobs[t].st.peak_energy > total.peak_energy) total.peak_energy = jobs[t].st.peak_energy;
        }
        total.prims = n;
        if (rc == 0) {
            size_t idx, px = (size_t)w * (size_t)h;
            for (idx = 0; idx < px; idx++) {
                if (fbs[0].energy[idx] > 0.02f) total.pixels++;
            }
            fb_resolve_rgba(&fbs[0], rgb_out);
            if (out_stats) stats_out(&total, out_stats);
        }
    }

    for (t = 0; t < threads; t++) fb_free(&fbs[t]);
    free(fbs);
    free(jobs);
    free(tids);
    free(order);
    free(sc);
    return rc == 0 ? 0 : -5;
}
'''


if __name__ == "__main__":
    main()
