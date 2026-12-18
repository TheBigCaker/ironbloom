/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 *
 * native_asset.h -- the native 3D mesh / 2D sprite asset layer and its editor.
 *
 * This replaces the browser-based asset editor: parametric primitives, sculpt
 * by spherical selection, subdivision, extrude, sprite brush/flood fill, and a
 * binary .nasset container. All C99, no image or mesh libraries.
 */
#ifndef NATIVE_ASSET_H
#define NATIVE_ASSET_H

typedef struct {
    float p[3];
    float n[3];
} nvert;

typedef struct {
    char name[32];
    nvert *verts;
    int n_verts;
    int cap_verts;
    int *tris; /* 3 indices per triangle */
    int n_tris;
    int cap_tris;
} nmesh;

typedef struct {
    char name[32];
    int w;
    int h;
    unsigned char *rgba; /* w*h*4 */
} nsprite;

/* ---- mesh ---- */
int nmesh_init(nmesh *m, const char *name);
void nmesh_free(nmesh *m);
int nmesh_add_vert(nmesh *m, float x, float y, float z);
int nmesh_add_tri(nmesh *m, int a, int b, int c);
void nmesh_recompute_normals(nmesh *m);
void nmesh_bounds(const nmesh *m, float *lo, float *hi);
int nmesh_save(const nmesh *m, const char *path);
int nmesh_load(nmesh *m, const char *path);
int nmesh_write_obj(const nmesh *m, const char *path);

/* ---- editor operations ---- */
int nmesh_primitive(nmesh *m, const char *kind, float sx, float sy, float sz, int seg);
int nmesh_subdivide(nmesh *m);                       /* 1 tri -> 4 */
int nmesh_sculpt_sphere(nmesh *m, const float *c, float radius,
                        const float *delta);        /* spherical falloff */
int nmesh_extrude_last(nmesh *m, const float *delta); /* pull the last face */
int nmesh_transform(nmesh *m, const float *scale, const float *offset);

/* ---- sprite ---- */
int nsprite_init(nsprite *s, const char *name, int w, int h);
void nsprite_free(nsprite *s);
void nsprite_clear(nsprite *s, unsigned int rgba);
void nsprite_brush(nsprite *s, int x, int y, int radius, unsigned int rgba, int soft);
void nsprite_flood(nsprite *s, int x, int y, unsigned int rgba);
int nsprite_save(const nsprite *s, const char *path);
int nsprite_load(nsprite *s, const char *path);
int nsprite_write_ppm(const nsprite *s, const char *path, int upscale);

#endif /* NATIVE_ASSET_H */
