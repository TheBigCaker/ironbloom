/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 *
 * wash_bridge.c -- flat C ABI so a host (the Python engine, a game loop, or a
 * DSP driver) can call the native wave wash without linking the studio.
 */
#include "native_fb.h"
#include "tap_gemm.h"
#include "tapsor.h"
#include "wave_wash.h"
#include "wavector.h"

#include <string.h>

#define HNSWGE_WAVE_ABI 1

#if defined(_WIN32)
#define HNSWGE_EXPORT __declspec(dllexport)
#else
#define HNSWGE_EXPORT __attribute__((visibility("default")))
#endif

HNSWGE_EXPORT int hnswge_wave_abi(void) { return HNSWGE_WAVE_ABI; }

HNSWGE_EXPORT int hnswge_wave_strings(void) { return TAP_STRINGS; }

HNSWGE_EXPORT int hnswge_wave_basis(void) { return WASH_BASIS; }

/*
 * Render a packed ResonanceField (n_nodes * 12 floats) into an RGB8 buffer of
 * w*h*3 bytes. Returns 0 on success, -1 on bad input.
 *
 * out_stats, when non-NULL, receives {prims, taps, splats, pixels, peak}.
 */
HNSWGE_EXPORT int hnswge_wash_voxels(const float *field, int n_nodes, float threshold,
                                    int w, int h, unsigned char *rgb_out,
                                    long *out_stats) {
    wash_stats st;
    int rc;
    if (!field || n_nodes <= 0 || !rgb_out) return -1;
    rc = wash_render_voxels(field, n_nodes, threshold, w, h, rgb_out, &st);
    if (rc != 0) return rc;
    if (out_stats) {
        out_stats[0] = (long)st.prims;
        out_stats[1] = (long)st.taps;
        out_stats[2] = st.splats;
        out_stats[3] = st.pixels;
        out_stats[4] = (long)st.peak_energy;
    }
    return 0;
}

/*
 * Single-frame scene wash for a host that owns its own geometry: the caller
 * passes primitive centres/radii and gets RGBA8 back. Fully stateless.
 */
HNSWGE_EXPORT int hnswge_wash_points(const float *xyz, const float *rgb, float radius,
                                    int n_points, int w, int h, unsigned char *rgb_out,
                                    long *out_stats) {
    native_fb fb;
    wash_scene scene = {0};
    wash_stats st;
    int i;

    if (!xyz || !rgb || n_points <= 0 || !rgb_out || w <= 0 || h <= 0) return -1;

    wash_scene_default(&scene);
    scene.fov_deg = 46.0f;
    scene.cam_target[0] = 0.0f;
    scene.cam_target[1] = 0.0f;
    scene.cam_target[2] = 0.0f;
    scene.cam_pos[0] = radius * 0.6f;
    scene.cam_pos[1] = radius * 0.7f;
    scene.cam_pos[2] = radius * 2.8f;

    for (i = 0; i < n_points; i++) {
        wash_prim p;
        memset(&p, 0, sizeof(p));
        p.kind = WASH_SPHERE;
        p.center[0] = xyz[i * 3 + 0];
        p.center[1] = xyz[i * 3 + 1];
        p.center[2] = xyz[i * 3 + 2];
        p.rgb[0] = rgb[i * 3 + 0];
        p.rgb[1] = rgb[i * 3 + 1];
        p.rgb[2] = rgb[i * 3 + 2];
        p.energy = 0.8f;
        p.scale[0] = p.scale[1] = p.scale[2] = radius * 0.12f;
        p.taps = 10;
        p.spin = 0.4f + 0.05f * (float)i;
        if (wash_scene_push(&scene, &p) != 0) break;
    }

    if (fb_init(&fb, w, h) != 0) return -1;
    wash_render(&scene, 0.0f, &fb, &st);
    fb_resolve_rgba(&fb, rgb_out);
    fb_free(&fb);
    wash_scene_free(&scene);
    if (out_stats) {
        out_stats[0] = (long)st.prims;
        out_stats[1] = (long)st.taps;
        out_stats[2] = st.splats;
        out_stats[3] = st.pixels;
        out_stats[4] = (long)st.peak_energy;
    }
    return 0;
}
