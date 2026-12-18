/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 *
 * studio.c -- the native HNSW-GE game studio driver.
 *
 * Subcommands:
 *   studio render <scene.wws> <out.ppm> [w] [h] [t]
 *   studio play   <scene.wws> [w] [h] [frames]
 *   studio scene  <out.wws> [--demo]
 *   studio asset  <dir>                      3D mesh + 2D sprite edit pass
 *   studio field  <out.ppm> [w] [h]          synthetic 12-string field wash
 *   studio selftest
 *
 * No browser, no GPU API, no image library: PPM out, ANSI terminal playback.
 */
#include "native_asset.h"
#include "native_fb.h"
#include "tap_gemm.h"
#include "tapsor.h"
#include "wave_wash.h"
#include "wavector.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ------------------------------------------------------------- demo scene */

static void scene_push(wash_scene *s, wash_kind k, float cx, float cy, float cz,
                       float sx, float sy, float sz, float r, float g, float b,
                       float energy, int taps) {
    wash_prim p;
    (void)0;
    memset(&p, 0, sizeof(p));
    p.kind = k;
    p.center[0] = cx;
    p.center[1] = cy;
    p.center[2] = cz;
    p.scale[0] = sx;
    p.scale[1] = sy;
    p.scale[2] = sz;
    p.rgb[0] = r;
    p.rgb[1] = g;
    p.rgb[2] = b;
    p.energy = energy;
    p.taps = taps;
    p.spin = 0.35f + 0.2f * (float)s->n_prims;
    wash_scene_push(s, &p);
}

static void scene_demo(wash_scene *s) {
    wash_scene_default(s);
    s->cam_pos[0] = 3.4f;
    s->cam_pos[1] = 2.1f;
    s->cam_pos[2] = 4.2f;
    s->cam_target[0] = 0.0f;
    s->cam_target[1] = 0.2f;
    s->cam_target[2] = 0.0f;
    s->fov_deg = 46.0f;
    s->absorb = 0.86f;

    /* ground wash */
    scene_push(s, WASH_PLANE, 0.0f, -1.05f, 0.0f, 2.9f, 1.0f, 2.9f,
               0.10f, 0.16f, 0.26f, 0.06f, 196);
    /* hero shapes */
    scene_push(s, WASH_SPHERE, 0.0f, 0.25f, 0.0f, 1.05f, 1.05f, 1.05f,
               0.35f, 0.62f, 0.95f, 1.00f, 56);
    scene_push(s, WASH_BOX, -1.55f, -0.35f, 0.55f, 0.55f, 0.55f, 0.55f,
               0.95f, 0.55f, 0.22f, 0.75f, 40);
    scene_push(s, WASH_TORUS, 1.55f, 0.10f, -0.35f, 0.72f, 0.42f, 0.72f,
               0.42f, 0.95f, 0.60f, 0.85f, 52);
    scene_push(s, WASH_CYLINDER, 0.60f, -0.55f, 1.15f, 0.34f, 0.42f, 0.34f,
               0.85f, 0.35f, 0.85f, 0.60f, 30);
}

/* ----------------------------------------------------------------- render */

static int cmd_render(int argc, char **argv) {
    wash_scene scene = {0};
    native_fb fb;
    wash_stats stats;
    int w = 960, h = 540;
    float t = 0.0f;
    int rc;

    if (argc < 4) {
        fprintf(stderr, "usage: studio render <scene.wws> <out.ppm> [w] [h] [t]\n");
        return 2;
    }
    if (wash_scene_load(&scene, argv[2]) != 0) {
        fprintf(stderr, "studio: cannot load scene '%s'\n", argv[2]);
        return 1;
    }
    if (argc > 4) w = atoi(argv[4]);
    if (argc > 5) h = atoi(argv[5]);
    if (argc > 6) t = (float)atof(argv[6]);
    if (w <= 0) w = 960;
    if (h <= 0) h = 540;

    if (fb_init(&fb, w, h) != 0) return 1;
    rc = wash_render(&scene, t, &fb, &stats);
    if (rc != 0) {
        fb_free(&fb);
        return 1;
    }
    if (fb_write_ppm(&fb, argv[3]) != 0) {
        fprintf(stderr, "studio: cannot write '%s'\n", argv[3]);
        fb_free(&fb);
        return 1;
    }

    printf("{\"prims\": %d, \"taps\": %d, \"splats\": %ld, \"pixels\": %ld, "
           "\"matmul_ops\": %.0f, \"energy\": %.3f, \"peak\": %.4f, "
           "\"size\": [%d, %d], \"frame\": \"%s\"}\n",
           stats.prims, stats.taps, stats.splats, stats.pixels,
           stats.matmul_ops, fb_total_energy(&fb), stats.peak_energy, w, h, argv[3]);
    fb_free(&fb);
    return 0;
}

/* ------------------------------------------------------------------- play */

static int cmd_play(int argc, char **argv) {
    wash_scene scene = {0};
    native_fb fb;
    int w = 100, h = 44, frames = 24, i;
    float t = 0.0f;

    if (argc < 3) {
        fprintf(stderr, "usage: studio play <scene.wws> [w] [h] [frames]\n");
        return 2;
    }
    if (wash_scene_load(&scene, argv[2]) != 0) {
        fprintf(stderr, "studio: cannot load scene '%s'\n", argv[2]);
        return 1;
    }
    if (argc > 3) w = atoi(argv[3]);
    if (argc > 4) h = atoi(argv[4]);
    if (argc > 5) frames = atoi(argv[5]);
    if (w < 16) w = 16;
    if (h < 8) h = 8;
    if (frames < 1) frames = 1;

    if (fb_init(&fb, w, h) != 0) return 1;
    fputs("\x1b[2J", stdout);
    for (i = 0; i < frames; i++) {
        wash_stats st;
        wash_render(&scene, t, &fb, &st);
        printf("\x1b[H\x1b[2Jframe %d/%d  t=%.2fs  taps=%d  splats=%ld  pixels=%ld\n",
               i + 1, frames, (double)t, st.taps, st.splats, st.pixels);
        fb_write_ansi(&fb, stdout);
        t += 0.06f;
    }
    fb_free(&fb);
    return 0;
}

/* ------------------------------------------------------------------ scene */

static int cmd_scene(int argc, char **argv) {
    wash_scene scene = {0};
    if (argc < 3) {
        fprintf(stderr, "usage: studio scene <out.wws>\n");
        return 2;
    }
    scene_demo(&scene);
    if (wash_scene_save(&scene, argv[2]) != 0) return 1;
    printf("wrote %s (%d prims)\n", argv[2], scene.n_prims);
    return 0;
}

/* ------------------------------------------------------------------ asset */

static int cmd_asset(int argc, char **argv) {
    const char *dir = (argc > 2) ? argv[2] : ".";
    char path[1024];
    nmesh mesh;
    nsprite spr;
    float lo[3], hi[3];
    int added;

    nmesh_init(&mesh, "wave_orb");
    if (nmesh_primitive(&mesh, "sphere", 1.0f, 1.0f, 1.0f, 16) != 0) {
        fprintf(stderr, "studio: primitive failed\n");
        return 1;
    }
    added = nmesh_subdivide(&mesh);
    if (added < 0) {
        nmesh_free(&mesh);
        return 1;
    }
    {
        /* sculpt: pull the north cap upward with a smooth falloff */
        const float c[3] = {0.0f, 1.0f, 0.0f};
        const float d[3] = {0.0f, 0.45f, 0.0f};
        const int moved = nmesh_sculpt_sphere(&mesh, c, 0.9f, d);
        printf("sculpt: %d verts moved\n", moved);
    }
    {
        /* extrude: pull the last face out to make a stub */
        const float d[3] = {0.0f, -0.35f, 0.0f};
        const int v = nmesh_extrude_last(&mesh, d);
        printf("extrude: %d faces added\n", v);
    }
    nmesh_bounds(&mesh, lo, hi);

    snprintf(path, sizeof(path), "%s/%s.nmesh", dir, mesh.name);
    if (nmesh_save(&mesh, path) != 0) {
        fprintf(stderr, "studio: cannot save %s\n", path);
        nmesh_free(&mesh);
        return 1;
    }
    snprintf(path, sizeof(path), "%s/%s.obj", dir, mesh.name);
    nmesh_write_obj(&mesh, path);

    printf("mesh %s: %d verts, %d tris, bounds [%.2f %.2f %.2f]..[%.2f %.2f %.2f]\n",
           mesh.name, mesh.n_verts, mesh.n_tris,
           lo[0], lo[1], lo[2], hi[0], hi[1], hi[2]);

    nsprite_init(&spr, "wave_orb_diffuse", 32, 32);
    nsprite_clear(&spr, 0x0B1220FFu);
    nsprite_brush(&spr, 16, 16, 14, 0x4EA1F2FFu, 1);
    nsprite_brush(&spr, 12, 12, 6, 0xFFFFFFE0u, 1);
    nsprite_flood(&spr, 0, 0, 0x05080EF0u);

    snprintf(path, sizeof(path), "%s/%s.nsprite", dir, spr.name);
    if (nsprite_save(&spr, path) != 0) {
        fprintf(stderr, "studio: cannot save %s\n", path);
        nsprite_free(&spr);
        nmesh_free(&mesh);
        return 1;
    }
    snprintf(path, sizeof(path), "%s/%s.ppm", dir, spr.name);
    nsprite_write_ppm(&spr, path, 8);
    printf("sprite %s: %dx%d -> %s\n", spr.name, spr.w, spr.h, path);

    nsprite_free(&spr);
    nmesh_free(&mesh);
    return 0;
}

/* ------------------------------------------------------------------ field */

static int cmd_field(int argc, char **argv) {
    const int w = (argc > 3) ? atoi(argv[3]) : 480;
    const int h = (argc > 4) ? atoi(argv[4]) : 270;
    const int n_nodes = 9;
    float field[9 * TAP_STRINGS];
    unsigned char *rgba;
    wash_stats stats;
    FILE *f;
    int i, s;

    if (argc < 3) {
        fprintf(stderr, "usage: studio field <out.ppm> [w] [h]\n");
        return 2;
    }

    /* Synthetic 12-string field: spiral positions, banded colour, graded energy. */
    for (i = 0; i < n_nodes; i++) {
        const double a = TAP_TAU * (double)i / (double)n_nodes * TAP_PHI;
        float *row = field + (size_t)i * TAP_STRINGS;
        for (s = 0; s < TAP_STRINGS; s++) {
            if (s == 0) row[s] = (float)(1.6 * cos(a) * (1.0 - 0.12 * i));
            else if (s == 1) row[s] = (float)(0.15 * i - 0.6);
            else if (s == 2) row[s] = (float)(1.6 * sin(a) * (1.0 - 0.12 * i));
            else if (s < 6) row[s] = (float)(0.25 * cos(a + s));
            else if (s < 10) row[s] = (float)(0.15 + 0.85 * fabs(cos(a + 0.4 * s)));
            else row[s] = (float)(0.5 + 0.5 * sin(a * 2.0));
        }
    }

    rgba = (unsigned char *)malloc((size_t)w * (size_t)h * 3u);
    if (!rgba) return 1;
    if (wash_render_voxels(field, n_nodes, 0.05f, w, h, rgba, &stats) != 0) {
        free(rgba);
        return 1;
    }
    f = fopen(argv[2], "wb");
    if (!f) {
        free(rgba);
        return 1;
    }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    fwrite(rgba, 1, (size_t)w * (size_t)h * 3u, f);
    fclose(f);
    printf("field wash -> %s (%dx%d, %d taps, %ld pixels, %ld splats)\n",
           argv[2], w, h, stats.taps, stats.pixels, stats.splats);
    free(rgba);
    return 0;
}

/* --------------------------------------------------------------- selftest */

static unsigned long fnv1a(const unsigned char *data, size_t n) {
    unsigned long h = 1469598103934665603UL;
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= (unsigned long)data[i];
        h *= 1099511628211UL;
    }
    return h;
}

/* Swap the primitives end to end, leaving the camera and sky alone.  The wash
 * orders primitives by depth, so this must not change the frame.
 *
 * Field-wise, and with a single-index loop.  The comma form
 * (`for (i = 0, j = n - 1; ...; i++, j--)`) is plain C and drygon accepts it
 * now -- it used to be a front-end rejection, defect 13 in
 * toolchain/drygon/README.md, repro 11 -- but the two-index form was never the
 * problem here and is kept. */
static void scene_reverse(wash_scene *s) {
    int i;
    for (i = 0; i < s->n_prims / 2; i++) {
        const int j = s->n_prims - 1 - i;
        wash_kind kind = s->prims[i].kind;
        float center[3], scale[3], rgb[3];
        float energy = s->prims[i].energy;
        float spin = s->prims[i].spin;
        int taps = s->prims[i].taps;
        int c, k;
        for (c = 0; c < 3; c++) {
            center[c] = s->prims[i].center[c];
            scale[c] = s->prims[i].scale[c];
            rgb[c] = s->prims[i].rgb[c];
        }
        s->prims[i].kind = s->prims[j].kind;
        s->prims[i].energy = s->prims[j].energy;
        s->prims[i].spin = s->prims[j].spin;
        s->prims[i].taps = s->prims[j].taps;
        for (c = 0; c < 3; c++) {
            s->prims[i].center[c] = s->prims[j].center[c];
            s->prims[i].scale[c] = s->prims[j].scale[c];
            s->prims[i].rgb[c] = s->prims[j].rgb[c];
        }
        s->prims[j].kind = kind;
        s->prims[j].energy = energy;
        s->prims[j].spin = spin;
        s->prims[j].taps = taps;
        for (k = 0; k < 3; k++) {
            s->prims[j].center[k] = center[k];
            s->prims[j].scale[k] = scale[k];
            s->prims[j].rgb[k] = rgb[k];
        }
    }
}

static int cmd_selftest(void) {
    int failures = 0;
    wash_scene scene = {0};
    native_fb a, b;
    wash_stats st;
    unsigned char *pa, *pb;
    size_t n;

    puts("=== HNSW-GE native wave wash selftest ===");

    /* 1. native GEMM against an identity matrix */
    {
        const float A[6] = {1.0f, 2.0f, 3.0f, -4.0f, 0.5f, 7.0f};
        const float I[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
        float C[6];
        int i, ok = 1;
        tap_gemm_f32(A, I, C, 2, 3, 3);
        for (i = 0; i < 6; i++) {
            if (fabsf(A[i] - C[i]) > 1e-6f) ok = 0;
        }
        printf("  [%s] tap_gemm_f32 identity\n", ok ? "PASS" : "FAIL");
        if (!ok) failures++;
    }

    /* 2. wavector coherence: a wavector is coherent with itself */
    {
        wavector w;
        float row[TAP_STRINGS];
        int i;
        for (i = 0; i < TAP_STRINGS; i++) row[i] = 0.2f * (float)(i + 1);
        wavector_from_packed(&w, row);
        {
            const float c = wavector_coherence(&w, &w);
            const int ok = (c > 0.999f);
            printf("  [%s] wavector self-coherence %.6f\n", ok ? "PASS" : "FAIL", (double)c);
            if (!ok) failures++;
        }
    }

    /* 3. tapsor: seeding fills taps, phi-leak conserves energy */
    {
        tapsor ts;
        wavector seed;
        float row[TAP_STRINGS];
        float before, after;
        int i, ok;
        for (i = 0; i < TAP_STRINGS; i++) row[i] = 0.35f;
        wavector_from_packed(&seed, row);
        tapsor_init(&ts, 1, TAP_STRINGS, 16);
        tapsor_set_seed(&ts, 0, &seed);
        before = tapsor_node_energy(&ts, 0);
        tapsor_phi_leak(&ts, 0.2f);
        after = tapsor_node_energy(&ts, 0);
        ok = (before > 0.0f) && (fabsf(after - before) / before < 0.05f);
        printf("  [%s] tapsor seed/leak energy %.4f -> %.4f\n",
               ok ? "PASS" : "FAIL", (double)before, (double)after);
        if (!ok) failures++;
        tapsor_free(&ts);
    }

    /* 4. wash renders pixels, and is deterministic */
    scene_demo(&scene);
    n = 320u * 180u * 3u;
    pa = (unsigned char *)malloc(n);
    pb = (unsigned char *)malloc(n);
    if (!pa || !pb || fb_init(&a, 320, 180) != 0 || fb_init(&b, 320, 180) != 0) {
        free(pa);
        free(pb);
        return 1;
    }
    wash_render(&scene, 0.0f, &a, &st);
    fb_resolve_rgba(&a, pa);
    wash_render(&scene, 0.0f, &b, &st);
    fb_resolve_rgba(&b, pb);

    {
        const int ok = (st.pixels > 3000) && (fb_total_energy(&a) > 1.0);
        printf("  [%s] wash coverage: %ld pixels, %ld splats, %d taps, %.0f matmul ops\n",
               ok ? "PASS" : "FAIL", st.pixels, st.splats, st.taps, st.matmul_ops);
        if (!ok) failures++;
    }
    {
        const unsigned long ha = fnv1a(pa, n);
        const unsigned long hb = fnv1a(pb, n);
        const int ok = (ha == hb);
        printf("  [%s] deterministic frame hash %016lx\n", ok ? "PASS" : "FAIL", ha);
        if (!ok) failures++;
    }
    {
        /* The wash decides overlap by DEPTH, not by the order of the `prim`
         * lines, so the same scene written back to front must render the same
         * frame.  This is the invariant behind the depth ordering. */
        unsigned long h0, h1;
        int ok;
        scene_reverse(&scene);
        wash_render(&scene, 0.0f, &b, &st);
        fb_resolve_rgba(&b, pb);
        scene_reverse(&scene);
        wash_render(&scene, 0.0f, &a, &st);
        fb_resolve_rgba(&a, pa);
        h0 = fnv1a(pa, n);
        h1 = fnv1a(pb, n);
        ok = (h0 == h1);
        printf("  [%s] prim order: reversed scene %016lx vs %016lx\n",
               ok ? "PASS" : "FAIL", h0, h1);
        if (!ok) failures++;
    }
    {
        /* The wash must animate: a different t has to change the frame. */
        unsigned long h0, ht;
        fb_resolve_rgba(&a, pa);
        h0 = fnv1a(pa, n);
        wash_render(&scene, 1.7f, &a, &st);
        fb_resolve_rgba(&a, pa);
        ht = fnv1a(pa, n);
        {
            const int ok = (h0 != ht);
            printf("  [%s] animation: t=0 %016lx vs t=1.7 %016lx\n",
                   ok ? "PASS" : "FAIL", h0, ht);
            if (!ok) failures++;
        }
        wash_render(&scene, 0.0f, &a, &st);
        fb_resolve_rgba(&a, pa);
    }
    {
        /* the frame must not be flat: count distinct luminance buckets */
        int buckets[8] = {0};
        size_t i;
        int used = 0;
        for (i = 0; i < n; i += 3) {
            const int lum = (pa[i] * 3 + pa[i + 1] * 6 + pa[i + 2]) / 10;
            buckets[(lum * 8) / 256 & 7]++;
        }
        for (i = 0; i < 8; i++) {
            if (buckets[i] > (int)(n / 3 / 200)) used++;
        }
        {
            const int ok = (used >= 3);
            printf("  [%s] tonal range: %d occupied luminance bands\n",
                   ok ? "PASS" : "FAIL", used);
            if (!ok) failures++;
        }
    }

    fb_free(&a);
    fb_free(&b);
    free(pa);
    free(pb);

    /* 5. asset editor round trip */
    {
        nmesh mesh;
        float lo[3], hi[3];
        int ok;
        nmesh_init(&mesh, "selftest");
        nmesh_primitive(&mesh, "cube", 1, 1, 1, 4);
        nmesh_subdivide(&mesh);
        {
            const float c[3] = {1.0f, 1.0f, 1.0f};
            const float d[3] = {0.2f, 0.0f, 0.0f};
            nmesh_sculpt_sphere(&mesh, c, 1.2f, d);
        }
        nmesh_extrude_last(&mesh, (const float[3]){0.0f, 0.4f, 0.0f});
        nmesh_bounds(&mesh, lo, hi);
        ok = (mesh.n_verts > 8) && (mesh.n_tris > 12) && (hi[0] > 1.0f);
        printf("  [%s] asset edit: %d verts, %d tris, xmax %.2f\n",
               ok ? "PASS" : "FAIL", mesh.n_verts, mesh.n_tris, (double)hi[0]);
        if (!ok) failures++;
        nmesh_free(&mesh);
    }

    /* 10. the threaded path: two slices of one far-to-near order, merged, must
     * land on the single-framebuffer frame. */
    {
        native_fb l, r, sgl;
        wash_stats st1, st2;
        int *order = (int *)malloc(sizeof(int) * (size_t)(scene.n_prims > 0 ? scene.n_prims : 1));
        unsigned char *p1 = (unsigned char *)malloc(n);
        unsigned char *p2 = (unsigned char *)malloc(n);
        int ok = 0, diff = 0, worst = 0;
        int n_ord = order ? wash_order_build(&scene, order, scene.n_prims) : -1;
        if (n_ord > 1 && p1 && p2 && fb_init(&l, 320, 180) == 0 &&
            fb_init(&r, 320, 180) == 0 && fb_init(&sgl, 320, 180) == 0) {
            const int half = n_ord / 2;
            size_t k;
            wash_render(&scene, 0.0f, &sgl, &st1);
            wash_render_ordered(&scene, 0.0f, &l, &st2, order, 0, half);
            wash_render_ordered(&scene, 0.0f, &r, &st2, order, half, n_ord);
            fb_merge(&l, &r);
            fb_resolve_rgba(&sgl, p1);
            fb_resolve_rgba(&l, p2);
            for (k = 0; k < n; k++) {
                const int d = (int)p1[k] - (int)p2[k];
                const int ad = d < 0 ? -d : d;
                if (ad) {
                    diff++;
                    if (ad > worst) worst = ad;
                }
            }
            ok = (worst <= 2);
            fb_free(&l);
            fb_free(&r);
            fb_free(&sgl);
        }
        printf("  [%s] slice merge: %d of %d channels differ, max %d\n",
               ok ? "PASS" : "FAIL", diff, (int)n, worst);
        if (!ok) failures++;
        free(order);
        free(p1);
        free(p2);
    }

    wash_scene_free(&scene);

    printf("=== %s (%d failure%s) ===\n", failures == 0 ? "ALL PASS" : "FAILURES",
           failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}

/* ------------------------------------------------------------------- main */

static void usage(void) {
    fputs("studio -- native HNSW-GE wave wash engine\n"
          "  studio render <scene.wws> <out.ppm> [w] [h] [t]\n"
          "  studio play   <scene.wws> [w] [h] [frames]\n"
          "  studio scene  <out.wws>\n"
          "  studio asset  <dir>\n"
          "  studio field  <out.ppm> [w] [h]\n"
          "  studio selftest\n", stderr);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        usage();
        return 2;
    }
    if (strcmp(argv[1], "render") == 0) return cmd_render(argc, argv);
    if (strcmp(argv[1], "play") == 0) return cmd_play(argc, argv);
    if (strcmp(argv[1], "scene") == 0) return cmd_scene(argc, argv);
    if (strcmp(argv[1], "asset") == 0) return cmd_asset(argc, argv);
    if (strcmp(argv[1], "field") == 0) return cmd_field(argc, argv);
    if (strcmp(argv[1], "selftest") == 0) return cmd_selftest();
    usage();
    return 2;
}
