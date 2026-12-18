/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 *
 * wash_cloud.c -- host point cloud ABI for the wave wash: explicit camera,
 * per-point radius, and a threaded runner that washes disjoint slices of one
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

/* Fill a scene's primitives from the cloud. Returns the prim count, or -1. */
static int cloud_fill_scene(wash_scene *sc, const float *xyz, const float *rgb,
                            const float *radius, int n_points,
                            const float *cam_pos, const float *cam_target,
                            float fov_deg, float energy, int taps, float absorb) {
    int i;
    wash_scene_default(sc);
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
        if (wash_scene_push(sc, &p) != 0) return -1;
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

/* threads <= 1 renders the whole order into one framebuffer. */
HNSWGE_EXPORT int hnswge_wash_cloud_mt(const float *xyz, const float *rgb,
                                       const float *radius, int n_points,
                                       const float *cam_pos, const float *cam_target,
                                       float fov_deg, float energy, int taps,
                                       float absorb, int w, int h, int threads,
                                       unsigned char *rgb_out, long *out_stats) {
    wash_scene *sc = NULL;
    native_fb *fbs = NULL;
    wash_job *jobs = NULL;
    pthread_t *tids = NULL;
    int *order = NULL;
    wash_stats total;
    int t, rc = 0, n = 0;
    const int n_threads = (threads > 1) ? (threads > 64 ? 64 : threads) : 1;

    if (!xyz || !rgb || !rgb_out || n_points <= 0 || w <= 0 || h <= 0) return -1;
    if (n_points > WASH_MAX_PRIMS) return -2;

    sc = (wash_scene *)calloc(1, sizeof(wash_scene));
    if (!sc) return -3;
    if (cloud_fill_scene(sc, xyz, rgb, radius, n_points, cam_pos, cam_target,
                         fov_deg, energy, taps, absorb) < 0) {
        wash_scene_free(sc);
        free(sc);
        return -3;
    }
    order = (int *)malloc(sizeof(int) * (size_t)n_points);
    if (!order) { wash_scene_free(sc); free(sc); return -3; }
    n = wash_order_build(sc, order, n_points);
    if (n < 0) { free(order); wash_scene_free(sc); free(sc); return -3; }

    fbs = (native_fb *)calloc((size_t)n_threads, sizeof(native_fb));
    jobs = (wash_job *)calloc((size_t)n_threads, sizeof(wash_job));
    tids = (pthread_t *)calloc((size_t)n_threads, sizeof(pthread_t));
    if (!fbs || !jobs || !tids) rc = -3;

    for (t = 0; rc == 0 && t < n_threads; t++) {
        if (fb_init(&fbs[t], w, h) != 0) { rc = -4; break; }
        jobs[t].sc = sc;
        jobs[t].fb = &fbs[t];
        jobs[t].order = order;
        jobs[t].from = (int)((long)n * t / n_threads);
        jobs[t].to = (int)((long)n * (t + 1) / n_threads);
        memset(&jobs[t].st, 0, sizeof(jobs[t].st));
        if (pthread_create(&tids[t], NULL, wash_thread, &jobs[t]) != 0) {
            /* run this slice inline rather than losing it */
            wash_thread(&jobs[t]);
            tids[t] = 0;
        }
    }

    for (t = 0; t < n_threads; t++) {
        if (tids[t]) pthread_join(tids[t], NULL);
    }

    if (rc == 0) {
        memset(&total, 0, sizeof(total));
        for (t = 1; t < n_threads; t++) fb_merge(&fbs[0], &fbs[t]);
        for (t = 0; t < n_threads; t++) {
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

    if (fbs) {
        for (t = 0; t < n_threads; t++) fb_free(&fbs[t]);
    }
    free(fbs);
    free(jobs);
    free(tids);
    free(order);
    wash_scene_free(sc);
    free(sc);
    return rc == 0 ? 0 : -5;
}

/* Single-threaded entry point: the same runner, one Framebuffer. */
HNSWGE_EXPORT int hnswge_wash_cloud(const float *xyz, const float *rgb,
                                    const float *radius, int n_points,
                                    const float *cam_pos, const float *cam_target,
                                    float fov_deg, float energy, int taps,
                                    float absorb, int w, int h,
                                    unsigned char *rgb_out, long *out_stats) {
    return hnswge_wash_cloud_mt(xyz, rgb, radius, n_points, cam_pos, cam_target,
                                 fov_deg, energy, taps, absorb, w, h, 1,
                                 rgb_out, out_stats);
}
