/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */
#include "wave_wash.h"

#include "tap_gemm.h"
#include "tap_math.h"
#include "tapsor.h"
#include "wavector.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------- vectors */


static void v3_set(float *d, float x, float y, float z) {
    d[0] = x;
    d[1] = y;
    d[2] = z;
}

static void v3_sub(const float *a, const float *b, float *out) {
    out[0] = a[0] - b[0];
    out[1] = a[1] - b[1];
    out[2] = a[2] - b[2];
}

static float v3_dot(const float *a, const float *b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static void v3_cross(const float *a, const float *b, float *out) {
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

static float v3_norm(float *v) {
    const float len = sqrtf(v3_dot(v, v));
    if (len > 1e-9f) {
        v[0] /= len;
        v[1] /= len;
        v[2] /= len;
    }
    return len;
}

/* ----------------------------------------------------------------- camera */

typedef struct {
    float pos[3];
    float right[3];
    float up[3];
    float fwd[3];
    float focal;
    float cx;
    float cy;
} wash_cam;

static void wash_cam_build(const wash_scene *s, int w, int h, wash_cam *c) {
    float up[3];
    float fov;

    memcpy(c->pos, s->cam_pos, sizeof(c->pos));
    v3_sub(s->cam_target, s->cam_pos, c->fwd);
    if (v3_norm(c->fwd) < 1e-6f) v3_set(c->fwd, 0.0f, 0.0f, 1.0f);

    memcpy(up, s->cam_up, sizeof(up));
    v3_cross(c->fwd, up, c->right);
    if (v3_norm(c->right) < 1e-6f) {
        v3_set(up, 0.0f, 0.0f, 1.0f);
        v3_cross(c->fwd, up, c->right);
        v3_norm(c->right);
    }
    v3_cross(c->right, c->fwd, c->up);
    v3_norm(c->up);

    fov = s->fov_deg > 1.0f ? s->fov_deg : 50.0f;
    c->focal = (float)h * 0.5f / tanf(fov * 0.5f * (float)TAP_PI / 180.0f);
    c->cx = (float)w * 0.5f;
    c->cy = (float)h * 0.5f;
}

static int wash_project(const wash_cam *c, const float *p,
                        float *sx, float *sy, float *z) {
    float rel[3];
    float xv, yv, zv;
    v3_sub(p, c->pos, rel);
    xv = v3_dot(c->right, rel);
    yv = v3_dot(c->up, rel);
    zv = v3_dot(c->fwd, rel);
    /*
     * Near plane is relative, not absolute: the camera distance scales with
     * the scene radius, so a field whose positions are all inside a 1e-3 unit
     * cube must still project. Only geometry behind the eye is dropped.
     */
    if (zv <= 1e-6f) return 0;
    *sx = c->cx + xv * c->focal / zv;
    *sy = c->cy - yv * c->focal / zv;
    if (fabsf(*sx) > 1.0e6f || fabsf(*sy) > 1.0e6f) return 0;
    *z = zv;
    return 1;
}

/* ------------------------------------------------------- shape basis (SH) */

static void wash_sh_basis(const float *d, float out[WASH_BASIS]) {
    out[0] = 0.28209479f;
    out[1] = 0.48860251f * d[2];
    out[2] = 0.48860251f * d[0];
    out[3] = 0.48860251f * d[1];
    out[4] = 1.09254843f * d[0] * d[1];
    out[5] = 1.09254843f * d[1] * d[2];
    out[6] = 1.09254843f * d[0] * d[2];
    out[7] = 0.54627421f * (d[0] * d[0] - d[1] * d[1]);
    out[8] = 0.31539157f * (3.0f * d[2] * d[2] - 1.0f);
}

/*
 * The SHAPE OPERATOR: 12 x 9. Column b is the shape basis evaluated along the
 * direction of string s, scaled by that string's material gain. Multiplying a
 * tapsor slab by this matrix is how a wave becomes a shape.
 */
/* How wide a kind's taps wash. Open surfaces spread, closed forms stay tight. */
static float wash_kind_radius_scale(wash_kind kind) {
    switch (kind) {
    case WASH_PLANE: return 2.0f;
    case WASH_TORUS: return 1.2f;
    case WASH_BOX: return 1.1f;
    case WASH_CYLINDER: return 1.1f;
    case WASH_SPHERE:
    default: return 1.25f;
    }
}

/* ------------------------------------------------------------ tap geometry */

static void wash_tap_point(const wash_prim *p, int k, int n_taps,
                           float *pos, float *normal) {
    const float u = (float)k / (float)(n_taps > 0 ? n_taps : 1);
    const float ang = (float)TAP_TAU * u;

    switch (p->kind) {
    case WASH_BOX: {
        /* Fibonacci direction pushed out to a superellipsoid: reads as a box. */
        const float z = 1.0f - 2.0f * ((float)k + 0.5f) / (float)n_taps;
        const float r = sqrtf(tap_fmax(0.0f, 1.0f - z * z));
        const float a = (float)TAP_TAU * (float)TAP_INV_PHI * (float)k;
        float d[3];
        v3_set(d, r * cosf(a), z, r * sinf(a));
        pos[0] = p->center[0] + p->scale[0] * tap_copysign(powf(fabsf(d[0]), 0.35f), d[0]);
        pos[1] = p->center[1] + p->scale[1] * tap_copysign(powf(fabsf(d[1]), 0.35f), d[1]);
        pos[2] = p->center[2] + p->scale[2] * tap_copysign(powf(fabsf(d[2]), 0.35f), d[2]);
        v3_sub(pos, p->center, normal);
        v3_norm(normal);
        break;
    }
    case WASH_CYLINDER: {
        pos[0] = p->center[0] + p->scale[0] * cosf(ang);
        pos[1] = p->center[1] + p->scale[1] * (u * 2.0f - 1.0f);
        pos[2] = p->center[2] + p->scale[2] * sinf(ang);
        v3_set(normal, cosf(ang), 0.0f, sinf(ang));
        break;
    }
    case WASH_TORUS: {
        /*
         * Walk the tube and the ring in adjacent steps. A golden-ratio sweep
         * here jumps across the surface between taps, which the spacing-based
         * blob sizing then renders as a bead chain instead of a ring.
         */
        const int side = (int)ceilf(sqrtf((float)n_taps));
        const int iu = k % (side > 0 ? side : 1);
        const int iv = (k / (side > 0 ? side : 1)) % (side > 0 ? side : 1);
        const float u = (float)TAP_TAU * ((float)iu + 0.5f) / (float)(side > 0 ? side : 1);
        const float v = (float)TAP_TAU * ((float)iv + 0.5f) / (float)(side > 0 ? side : 1);
        const float ring = p->scale[1] * cosf(v);
        pos[0] = p->center[0] + (p->scale[0] + ring) * cosf(u);
        pos[1] = p->center[1] + p->scale[1] * sinf(v);
        pos[2] = p->center[2] + (p->scale[2] + ring) * sinf(u);
        v3_set(normal, cosf(v) * cosf(u), sinf(v), cosf(v) * sinf(u));
        break;
    }
    case WASH_PLANE: {
        const int side = (int)ceilf(sqrtf((float)n_taps));
        const int ix = k % (side > 0 ? side : 1);
        const int iz = k / (side > 0 ? side : 1);
        const float fx = ((float)ix + 0.5f) / (float)(side > 0 ? side : 1) * 2.0f - 1.0f;
        const float fz = ((float)iz + 0.5f) / (float)(side > 0 ? side : 1) * 2.0f - 1.0f;
        pos[0] = p->center[0] + p->scale[0] * fx;
        pos[1] = p->center[1];
        pos[2] = p->center[2] + p->scale[2] * fz;
        v3_set(normal, 0.0f, 1.0f, 0.0f);
        break;
    }
    case WASH_SPHERE:
    default: {
        const float z = 1.0f - 2.0f * ((float)k + 0.5f) / (float)n_taps;
        const float r = sqrtf(tap_fmax(0.0f, 1.0f - z * z));
        const float a = (float)TAP_TAU * (float)TAP_INV_PHI * (float)k;
        float d[3];
        v3_set(d, r * cosf(a), z, r * sinf(a));
        pos[0] = p->center[0] + p->scale[0] * d[0];
        pos[1] = p->center[1] + p->scale[1] * d[1];
        pos[2] = p->center[2] + p->scale[2] * d[2];
        memcpy(normal, d, sizeof(d));
        break;
    }
    }
}

/* --------------------------------------------------------------- defaults */

int wash_scene_reserve(wash_scene *s, int cap) {
    wash_prim *p;
    if (!s || cap < 0) return -1;
    if (cap <= s->cap) return 0;
    p = (wash_prim *)realloc(s->prims, sizeof(wash_prim) * (size_t)cap);
    if (!p) return -1;
    s->prims = p;
    s->cap = cap;
    return 0;
}

int wash_scene_push(wash_scene *s, const wash_prim *p) {
    if (!s || !p) return -1;
    if (s->n_prims >= s->cap) {
        const int next = s->cap > 0 ? s->cap * 2 : 64;
        if (wash_scene_reserve(s, next) != 0) return -1;
    }
    s->prims[s->n_prims++] = *p;
    return 0;
}

void wash_scene_free(wash_scene *s) {
    if (!s) return;
    free(s->prims);
    s->prims = NULL;
    s->cap = 0;
    s->n_prims = 0;
}

void wash_scene_default(wash_scene *s) {
    if (!s) return;
    /* Resets the scene's contents but NOT its ownership: prims/cap are left
     * alone, so calling this on a scene that already owns an array (as
     * wash_scene_load does) reuses it instead of leaking it. Scenes must be
     * zero-initialised where they are declared. */
    s->n_prims = 0;
    v3_set(s->cam_pos, 2.6f, 1.7f, 3.4f);
    v3_set(s->cam_target, 0.0f, 0.0f, 0.0f);
    v3_set(s->cam_up, 0.0f, 1.0f, 0.0f);
    s->fov_deg = 48.0f;
    v3_set(s->sky, 0.012f, 0.018f, 0.032f);
    s->absorb = 0.82f;
}

/* ------------------------------------------------------------ scene files */

static int wash_kind_from_name(const char *name);


static int wash_kind_from_name(const char *name) {
    if (strcmp(name, "box") == 0) return WASH_BOX;
    if (strcmp(name, "cylinder") == 0) return WASH_CYLINDER;
    if (strcmp(name, "torus") == 0) return WASH_TORUS;
    if (strcmp(name, "plane") == 0) return WASH_PLANE;
    if (strcmp(name, "sphere") == 0) return WASH_SPHERE;
    return -1;
}

static const char *wash_kind_name(wash_kind k) {
    switch (k) {
    case WASH_BOX: return "box";
    case WASH_CYLINDER: return "cylinder";
    case WASH_TORUS: return "torus";
    case WASH_PLANE: return "plane";
    case WASH_SPHERE:
    default: return "sphere";
    }
}

/* ---- scene reading: tokenise in-line, never sscanf, never a helper call --
 * Two MEASURED defects in the vendored drygon toolchain once made the ordinary
 * forms of this reader fail on that build, with the cc build reading the very
 * same file:
 *
 *   1. its runtime sscanf() implements %s but stores NOTHING for %f and %d and
 *      reports one conversion short, so every scene file was rejected
 *      ("cannot load scene" with 5 prims on disk, 0 loaded).  STILL OPEN in
 *      drygon's inline libc, so the reader keeps its own tokeniser;
 *   2. in this translation unit no store to a local `char []` element landed
 *      at all -- the keyword read back as "" (strcmp returning exactly -'p',
 *      the counter that indexes it counting correctly), whether the byte was
 *      written inline (`kw[kn] = *p`) or through a same-file helper.  That was
 *      drygon defect 11, the pending-variable flag leak: a `float *_` local
 *      earlier in the unity translation unit made this function's `const
 *      char *p` a FLOAT pointer.  FIXED in `drygon.dry` (comp_pend_begin);
 *      see toolchain/drygon/README.md and repro/09_pointer_local_poison.c.
 *
 * strtod/strtol are exact under both compilers here, so the scan is written
 * out in the loader itself: no scanf engine, no call that hands a local array
 * to a helper.  The in-line form is also 1:1 with repro/09, which is what
 * keeps the loader covered by a reproducer. */
int wash_scene_load(wash_scene *s, const char *path) {
    FILE *f;
    char line[512];
    if (!s || !path) return -1;
    wash_scene_default(s);

    f = fopen(path, "r");
    if (!f) return -1;

    while (fgets(line, sizeof(line), f)) {
        char kw[32];
        int kn = 0;
        float v[12];
        int nv = 0;
        int ok = 1;
        int taps = 0;
        const char *p = line;

        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;

        while (*p == ' ' || *p == '\t') p++;
        {
            char *w = &kw[0];
            while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
                if (kn < 31) { w[kn] = *p; kn = kn + 1; }
                p++;
            }
            w[kn] = 0;
        }

        if (strcmp(kw, "prim") == 0) {
            char kind[32];
            int kd = 0;
            while (*p == ' ' || *p == '\t') p++;
            while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
                if (kd < 31) { kind[kd] = *p; kd = kd + 1; }
                p++;
            }
            kind[kd] = 0;
            while (nv < 11) {
                char *end = 0;
                while (*p == ' ' || *p == '\t') p++;
                if (!*p || *p == '\n' || *p == '\r') break;
                v[nv] = (float)strtod(p, &end);
                if (!end || end == p) { ok = 0; break; }
                p = end;
                nv++;
            }
            if (ok && nv == 11) {
                /* THE TAP COUNT IS THE 11TH NUMBER, already in v[10]: the
                 * writer emits center(3) scale(3) rgb(3) energy taps.  The
                 * strtol retry that used to sit here reported SUCCESS on the
                 * line ending and returned 0 under drygon, so every prim got
                 * taps = 0 and was clamped to the 4-tap floor -- a wash of 20
                 * taps instead of 374, 13157 lit pixels instead of 6425. */
                taps = (int)v[10];
                {
                    const int k = wash_kind_from_name(kind);
                    if (k >= 0) {
                        wash_prim pr;
                        memset(&pr, 0, sizeof(pr));
                        pr.kind = (wash_kind)k;
                        pr.center[0] = v[0]; pr.center[1] = v[1]; pr.center[2] = v[2];
                        pr.scale[0] = v[3]; pr.scale[1] = v[4]; pr.scale[2] = v[5];
                        pr.rgb[0] = v[6]; pr.rgb[1] = v[7]; pr.rgb[2] = v[8];
                        pr.energy = v[9];
                        pr.taps = taps;
                        pr.spin = 0.6f + 0.25f * (float)s->n_prims;
                        if (pr.taps < 4) pr.taps = 4;
                        if (pr.taps > WASH_MAX_TAPS) pr.taps = WASH_MAX_TAPS;
                        if (wash_scene_push(s, &pr) != 0) break;
                    }
                }
            }
        } else if (strcmp(kw, "sky") == 0 || strcmp(kw, "camera") == 0 ||
                   strcmp(kw, "absorb") == 0) {
            while (nv < 7) {
                char *end = 0;
                while (*p == ' ' || *p == '\t') p++;
                if (!*p || *p == '\n' || *p == '\r') break;
                v[nv] = (float)strtod(p, &end);
                if (!end || end == p) break;
                p = end;
                nv++;
            }
            if (strcmp(kw, "sky") == 0) {
                if (nv >= 3) { s->sky[0] = v[0]; s->sky[1] = v[1]; s->sky[2] = v[2]; }
            } else if (strcmp(kw, "absorb") == 0) {
                if (nv >= 1) s->absorb = v[0];
            } else {
                if (nv >= 7) {
                    s->cam_pos[0] = v[0]; s->cam_pos[1] = v[1]; s->cam_pos[2] = v[2];
                    s->cam_target[0] = v[3]; s->cam_target[1] = v[4]; s->cam_target[2] = v[5];
                    s->fov_deg = v[6];
                }
            }
        }
    }
    fclose(f);
    return s->n_prims > 0 ? 0 : -1;
}


int wash_scene_save(const wash_scene *s, const char *path) {


    FILE *f;
    int i;
    if (!s || !path) return -1;
    f = fopen(path, "w");
    if (!f) return -1;

    fprintf(f, "# HNSW-GE native wave wash scene\n");
    fprintf(f, "sky %g %g %g\n", s->sky[0], s->sky[1], s->sky[2]);
    fprintf(f, "absorb %g\n", s->absorb);
    fprintf(f, "camera %g %g %g %g %g %g %g\n",
            s->cam_pos[0], s->cam_pos[1], s->cam_pos[2],
            s->cam_target[0], s->cam_target[1], s->cam_target[2], s->fov_deg);
    for (i = 0; i < s->n_prims; i++) {
        const wash_prim *p = &s->prims[i];
        fprintf(f, "prim %s %g %g %g %g %g %g %g %g %g %g %d\n",
                wash_kind_name(p->kind),
                p->center[0], p->center[1], p->center[2],
                p->scale[0], p->scale[1], p->scale[2],
                p->rgb[0], p->rgb[1], p->rgb[2], p->energy, p->taps);
    }
    fclose(f);
    return 0;
}

/* ------------------------------------------------------------- the wash */

typedef struct {
    float sx;
    float sy;
    float z;
    float amp;
    float radius;
    float tint[3];
} wash_hit;

/* A primitive's place in the wash order: farthest from the camera washes first. */
typedef struct {
    float z;
    int idx;
} wash_prim_order;

/* Far taps wash first so the near ones carry the energy: painter's wash order. */
static int wash_hit_cmp(const void *a, const void *b) {
    const wash_hit *ha = (const wash_hit *)a;
    const wash_hit *hb = (const wash_hit *)b;
    if (ha->z < hb->z) return 1;
    if (ha->z > hb->z) return -1;
    return 0;
}


/* ------------------------------------------------- cached shape operator */

/* The 12 string directions are constants of the basis, so the shape operator's
 * un-gained half never changes: compute it once. v1 rebuilt it per primitive
 * with 12 sin/cos/pow calls, which was a third of the per-prim cost. */
static void wash_shape_table(float out[TAP_STRINGS][WASH_BASIS]) {
    int s, b;
    for (s = 0; s < TAP_STRINGS; s++) {
        double dir[3];
        float d[3];
        float basis[WASH_BASIS];
        tap_string_direction(s, dir);
        v3_set(d, (float)dir[0], (float)dir[1], (float)dir[2]);
        wash_sh_basis(d, basis);
        for (b = 0; b < WASH_BASIS; b++) out[s][b] = basis[b];
    }
}

/* `dir` is the per-call table from wash_shape_table: no mutable global, so two
 * threads can wash at once without a lazy-init race. */
static void wash_shape_op_cached(const wash_prim *p, float op[TAP_STRINGS * WASH_BASIS],
                                 const float dir[TAP_STRINGS][WASH_BASIS]) {
    int s, b;
    for (s = 0; s < TAP_STRINGS; s++) {
        const float gain = (float)(1.0 / (1.0 + 0.12 * (double)s)) * (0.35f + 0.65f * p->energy);
        for (b = 0; b < WASH_BASIS; b++) op[s * WASH_BASIS + b] = dir[s][b] * gain;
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

int wash_render_ordered(const wash_scene *s, float t, native_fb *fb, wash_stats *stats,
                        const int *order, int start, int end) {
    wash_cam cam;
    tapsor ts;
    float shape_dir[TAP_STRINGS][WASH_BASIS];
    int i;

    if (!s || !fb || !order) return -1;
    if (stats) memset(stats, 0, sizeof(*stats));
    if (start < 0) start = 0;
    if (end > s->n_prims) end = s->n_prims;
    if (start >= end) return 0;

    wash_shape_table(shape_dir);
    fb_clear(fb, s->sky);
    wash_cam_build(s, fb->w, fb->h, &cam);
    if (tapsor_init(&ts, 1, TAP_STRINGS, WASH_MAX_TAPS) != 0) return -1;

    for (i = start; i < end; i++) {
        const wash_prim *p = &s->prims[order[i]];
        wavector seed;
        float op[TAP_STRINGS * WASH_BASIS];
        float slab[WASH_MAX_TAPS * TAP_STRINGS];
        float washed[WASH_MAX_TAPS * WASH_BASIS];
        wash_hit hits[WASH_MAX_TAPS];
        int n_hits = 0;
        int n_taps = p->taps;
        int k, s_i;
        float world_r;

        if (n_taps < 4) n_taps = 4;
        if (n_taps > WASH_MAX_TAPS) n_taps = WASH_MAX_TAPS;
        ts.n_taps = n_taps;

        /* 1. seed a wavector from the primitive's radiometry */
        wavector_clear(&seed);
        for (s_i = 0; s_i < TAP_STRINGS; s_i++) {
            const float band = p->rgb[s_i / 4];
            const float harm = (float)(1.0 / (1.0 + 0.18 * (double)s_i));
            seed.amp[s_i] = (0.15f + 0.85f * band) * harm * (0.35f + p->energy);
            seed.phase[s_i] = (float)fmod((double)TAP_TAU * TAP_INV_PHI * (double)s_i +
                                          (double)p->spin * (double)t, TAP_TAU);
        }

        /* 2. wavector -> tapsor (tap tensor) */
        tapsor_set_seed(&ts, 0, &seed);
        tapsor_phi_leak(&ts, 0.20f);
        tapsor_flatten(&ts, 0, slab);

        /* 3. matmul over shape: (n_taps x 12) @ (12 x 9) */
        wash_shape_op_cached(p, op, shape_dir);
        tap_gemm_f32(slab, op, washed, n_taps, TAP_STRINGS, WASH_BASIS);
        if (stats) {
            stats->matmul_ops += (double)n_taps * (double)TAP_STRINGS * (double)WASH_BASIS;
            stats->taps += n_taps;
        }

        world_r = tap_fmax(p->scale[0], tap_fmax(p->scale[1], p->scale[2]));
        if (world_r < 1e-4f) world_r = 1e-4f;

        /* 4. gather the washed taps as splat records */
        for (k = 0; k < n_taps; k++) {
            float pos[3], nrm[3], basis[WASH_BASIS];
            float sx, sy, z, screen_r, radiance = 0.0f;
            wash_hit *h;

            wash_tap_point(p, k, n_taps, pos, nrm);
            if (!wash_project(&cam, pos, &sx, &sy, &z)) continue;

            wash_sh_basis(nrm, basis);
            {
                int b;
                for (b = 0; b < WASH_BASIS; b++) radiance += washed[k * WASH_BASIS + b] * basis[b];
            }
            if (radiance < 0.0f) radiance = 0.0f;

            screen_r = cam.focal * world_r / z;

            h = &hits[n_hits++];
            h->sx = sx;
            h->sy = sy;
            h->z = z;
            /* Tap blobs sized so n_taps of them close the silhouette. */
            h->radius = screen_r * 0.85f / sqrtf((float)n_taps);
            if (h->radius < 0.8f) h->radius = 0.8f;

            /*
             * Tap energy: phase-mixed against the primitive's spin and
             * absorbed along the wash order. The mix term is the time
             * dependence of the pass; it makes the wash breathe.
             */
            {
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
                h->amp = sqrtf((float)e2);
                if (wsum > 1e-6) {
                    const float norm = (float)(mix / wsum);
                    h->amp *= 0.55f + 0.45f * (0.5f + 0.5f * norm);
                }
                h->amp *= (0.4f + radiance);
            }

            /* Rim lighting from the tap normal: front-facing taps read brighter. */
            {
                float to_cam[3];
                float facing;
                v3_sub(cam.pos, pos, to_cam);
                v3_norm(to_cam);
                facing = fabsf(v3_dot(nrm, to_cam));
                h->tint[0] = p->rgb[0] * (0.45f + 0.55f * facing);
                h->tint[1] = p->rgb[1] * (0.45f + 0.55f * facing);
                h->tint[2] = p->rgb[2] * (0.45f + 0.55f * facing);
            }
        }

        /*
         * Size every blob from the actual tap spacing so consecutive taps just
         * close the silhouette. Screen-size alone over-washes big flat shapes
         * (a ground plane would paint the whole frame).
         */
        if (n_hits > 1) {
            float sum = 0.0f, worst = 0.0f, mean;
            int c = 0;
            for (k = 1; k < n_hits; k++) {
                const float dx = hits[k].sx - hits[k - 1].sx;
                const float dy = hits[k].sy - hits[k - 1].sy;
                sum += sqrtf(dx * dx + dy * dy);
                c++;
            }
            mean = (c > 0) ? sum / (float)c : 0.0f;
            /* Largest sane gap: outlier jumps (a seam in the tap path) would
             * otherwise blow the blobs up, and the mean would leave a bead
             * chain along the sparse spans (the torus ring). */
            for (k = 1; k < n_hits; k++) {
                const float dx = hits[k].sx - hits[k - 1].sx;
                const float dy = hits[k].sy - hits[k - 1].sy;
                const float gap = sqrtf(dx * dx + dy * dy);
                if (gap <= mean * 3.0f && gap > worst) worst = gap;
            }
            if (worst > 0.0f) {
                /*
                 * Surfaces want heavy overlap: a flat plane covered by one disc
                 * per cell reads as a grid of discs rather than as ground, so
                 * its taps wash wider. Bounded, closed forms keep tight taps so
                 * the silhouette stays readable.
                 */
                float r = worst * 0.80f * wash_kind_radius_scale(p->kind);
                for (k = 0; k < n_hits; k++) {
                    hits[k].radius = tap_fmin(tap_fmax(r, 0.8f), hits[k].radius * 1.25f);
                }
            }
        }

        qsort(hits, (size_t)n_hits, sizeof(wash_hit), wash_hit_cmp);

        /* 5. wash the ordered taps onto the buffer */
        for (k = 0; k < n_hits; k++) {
            const float order = (float)k / (float)(n_hits > 0 ? n_hits : 1);
            /* Far taps lose energy to the medium in front of them. */
            const float absorbed = powf(s->absorb, order * (float)n_hits * 0.35f);
            /* The energy actually splatted, after absorption: the reported
             * peak has to be a peak of the frame, not of the pre-absorption
             * amplitudes that never reach the buffer. */
            const float energy = hits[k].amp * absorbed;
            fb_wash_blob(fb, hits[k].sx, hits[k].sy, hits[k].radius,
                         hits[k].tint, energy, hits[k].z);
            if (stats) {
                stats->splats++;
                if (energy > stats->peak_energy) stats->peak_energy = energy;
            }
        }

        /* 6. body wash: the interior of the shape, behind its own rim */
        if (p->kind != WASH_PLANE) {
            float sx, sy, z;
            if (wash_project(&cam, p->center, &sx, &sy, &z)) {
                const float core_r = cam.focal * world_r / z * 0.62f;
                float tint[3];
                tint[0] = p->rgb[0] * 0.55f;
                tint[1] = p->rgb[1] * 0.55f;
                tint[2] = p->rgb[2] * 0.55f;
                fb_wash_blob(fb, sx, sy, core_r, tint,
                             (0.15f + 0.45f * p->energy) * 2.4f, z + world_r * 0.5f);
                if (stats) stats->splats++;
            }
        }
    }

    if (stats) {
        size_t idx, n = (size_t)fb->w * (size_t)fb->h;
        const float *fb_energy = fb->energy;
        stats->prims = end - start;
        for (idx = 0; idx < n; idx++) {
            if (fb_energy[idx] > 0.02f) stats->pixels++;
        }
    }
    tapsor_free(&ts);
    return 0;
}

int wash_render(const wash_scene *s, float t, native_fb *fb, wash_stats *stats) {
    int *order;
    int n;
    if (!s || !fb) return -1;
    if (s->n_prims <= 0) return -1;
    order = (int *)malloc(sizeof(int) * (size_t)s->n_prims);
    if (!order) return -1;
    n = wash_order_build(s, order, s->n_prims);
    if (n < 0) { free(order); return -1; }
    if (wash_render_ordered(s, t, fb, stats, order, 0, n) != 0) {
        free(order);
        return -1;
    }
    free(order);
    return 0;
}

/* --------------------------------------------------- field -> washed frame */

int wash_render_voxels(const float *field, int n_nodes, float threshold,
                       int w, int h, unsigned char *rgb_out, wash_stats *stats) {
    native_fb fb;
    wash_scene scene = {0};
    float lo[3], hi[3];
    float center[3];
    float radius = 0.0f;
    int i, axis;

    if (!field || n_nodes <= 0 || !rgb_out || w <= 0 || h <= 0) return -1;

    v3_set(lo, 1e30f, 1e30f, 1e30f);
    v3_set(hi, -1e30f, -1e30f, -1e30f);
    for (i = 0; i < n_nodes; i++) {
        const float *row = field + (size_t)i * (size_t)TAP_STRINGS;
        if (tap_row_norm(row, TAP_STRINGS) < threshold) continue;
        for (axis = 0; axis < 3; axis++) {
            if (row[axis] < lo[axis]) lo[axis] = row[axis];
            if (row[axis] > hi[axis]) hi[axis] = row[axis];
        }
    }
    if (lo[0] > hi[0]) {
        v3_set(lo, -1.0f, -1.0f, -1.0f);
        v3_set(hi, 1.0f, 1.0f, 1.0f);
    }

    for (axis = 0; axis < 3; axis++) {
        center[axis] = 0.5f * (lo[axis] + hi[axis]);
        if (hi[axis] - lo[axis] > radius) radius = hi[axis] - lo[axis];
    }
    if (radius < 1e-3f) radius = 1.0f;

    wash_scene_default(&scene);
    v3_set(scene.cam_target, center[0], center[1], center[2]);
    v3_set(scene.cam_pos,
           center[0] + radius * 0.55f,
           center[1] + radius * 0.60f,
           center[2] + radius * 2.60f);
    scene.fov_deg = 46.0f;

    for (i = 0; i < n_nodes; i++) {
        const float *row = field + (size_t)i * (size_t)TAP_STRINGS;
        wash_prim p;
        float norm = tap_row_norm(row, TAP_STRINGS);
        float rgb[3];
        float peak;

        if (norm < threshold) continue;
        memset(&p, 0, sizeof(p));
        p.kind = WASH_SPHERE;
        memcpy(p.center, row, sizeof(p.center));

        rgb[0] = fabsf(row[6]);
        rgb[1] = fabsf(row[7]);
        rgb[2] = fabsf(row[8]);
        peak = tap_fmax(rgb[0], tap_fmax(rgb[1], rgb[2]));
        if (peak > 1e-6f) {
            rgb[0] /= peak;
            rgb[1] /= peak;
            rgb[2] /= peak;
        } else {
            rgb[0] = 0.6f;
            rgb[1] = 0.6f;
            rgb[2] = 0.6f;
        }

        p.rgb[0] = rgb[0];
        p.rgb[1] = rgb[1];
        p.rgb[2] = rgb[2];
        p.energy = norm / (1.0f + norm);
        {
            const float r = radius * (0.06f + 0.20f * p.energy);
            v3_set(p.scale, r, r, r);
        }
        p.taps = 18;
        p.spin = 0.5f + 0.1f * (float)i;
        if (wash_scene_push(&scene, &p) != 0) break;
    }

    if (fb_init(&fb, w, h) != 0) return -1;
    wash_render(&scene, 0.0f, &fb, stats);
    fb_resolve_rgba(&fb, rgb_out);
    fb_free(&fb);
    wash_scene_free(&scene);
    return 0;
}
