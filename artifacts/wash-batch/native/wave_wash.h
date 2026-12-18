/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 *
 * wave_wash.h -- WAVE WASHING: the native renderer.
 *
 * There is no raytracing here. A shape is not intersected by rays; it is
 * WASHED across the framebuffer:
 *
 *   1. every primitive seeds a wavector (12 strings: amplitude + phase)
 *   2. that wavector is written into a tapsor (n_taps phase taps per string)
 *   3. the tapsor slab (n_taps x 12) is multiplied by the SHAPE OPERATOR
 *      (12 x 9) -- that matmul over the shape basis is the whole lighting model
 *   4. each washed tap is splatted as an energy blob weighted by the shape
 *      basis evaluated at the tap normal
 *
 * Result: a shape emerges as the interference of its own taps, and the cost is
 * O(prims * taps * splat area) with no per-pixel geometry traversal at all.
 */
#ifndef WAVE_WASH_H
#define WAVE_WASH_H

#include "native_fb.h"

/* Real spherical harmonics, l <= 2. */
#define WASH_BASIS 9
#ifndef WASH_MAX_PRIMS
#define WASH_MAX_PRIMS 131072
#endif
#define WASH_MAX_TAPS 256

typedef enum {
    WASH_SPHERE = 0,
    WASH_BOX,
    WASH_CYLINDER,
    WASH_TORUS,
    WASH_PLANE
} wash_kind;

typedef struct {
    wash_kind kind;
    float center[3];
    float scale[3];
    float rgb[3];
    float energy;
    float spin;   /* radians per second of tap phase advance */
    int taps;
} wash_prim;

typedef struct {
    /*
     * Owned on the heap. This used to be `wash_prim prims[WASH_MAX_PRIMS]`,
     * which at the raised cap made every stack-local wash_scene a 6.8 MB frame
     * -- inside public entry points, and over Windows' default 1 MB stack.
     */
    wash_prim *prims;
    int cap;
    int n_prims;
    float cam_pos[3];
    float cam_target[3];
    float cam_up[3];
    float fov_deg;
    float sky[3];
    float absorb; /* per-tap absorption along the wash order */
} wash_scene;

typedef struct {
    int prims;
    int taps;
    long splats;
    long pixels;
    double matmul_ops; /* multiply-adds issued by the shape matmuls */
    float peak_energy;
} wash_stats;

void wash_scene_default(wash_scene *s);
int wash_scene_reserve(wash_scene *s, int cap);
int wash_scene_push(wash_scene *s, const wash_prim *p);
void wash_scene_free(wash_scene *s);
int wash_scene_load(wash_scene *s, const char *path);
int wash_scene_save(const wash_scene *s, const char *path);

/* The wash pass. `t` advances every primitive's tap phase. */
int wash_render(const wash_scene *s, float t, native_fb *fb, wash_stats *stats);

/* Same pass, split for threads: `order` is the far-to-near index list
 * from wash_order_build, and [start, end) selects this thread's slice.
 * Each thread needs its own `fb`; merge them energy-weighted. */
int wash_order_build(const wash_scene *s, int *out_idx, int cap);
int wash_render_ordered(const wash_scene *s, float t, native_fb *fb, wash_stats *stats,
                        const int *order, int start, int end);

/*
 * Render a packed ResonanceField (n_nodes * 12 floats) as a washed voxel
 * cloud. Positions come from strings 0-2, colour from strings 6-8.
 */
int wash_render_voxels(const float *field, int n_nodes, float threshold,
                       int w, int h, unsigned char *rgb_out, wash_stats *stats);

#endif /* WAVE_WASH_H */
