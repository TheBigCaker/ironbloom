/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */
#include "native_asset.h"

#include "tap_common.h"
#include "tap_math.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NASSET_MESH_MAGIC "NMSH"
#define NASSET_SPRITE_MAGIC "NSRP"
#define NASSET_VERSION 1

/* ------------------------------------------------------------------- mesh */

int nmesh_init(nmesh *m, const char *name) {
    if (!m) return -1;
    memset(m, 0, sizeof(*m));
    if (name) {
        strncpy(m->name, name, sizeof(m->name) - 1);
    }
    return 0;
}

void nmesh_free(nmesh *m) {
    if (!m) return;
    free(m->verts);
    free(m->tris);
    m->verts = NULL;
    m->tris = NULL;
    m->n_verts = 0;
    m->cap_verts = 0;
    m->n_tris = 0;
    m->cap_tris = 0;
}

static int nmesh_reserve_verts(nmesh *m, int want) {
    nvert *next;
    int cap;
    if (want <= m->cap_verts) return 0;
    cap = m->cap_verts > 0 ? m->cap_verts : 64;
    while (cap < want) cap *= 2;
    next = (nvert *)realloc(m->verts, (size_t)cap * sizeof(nvert));
    if (!next) return -1;
    m->verts = next;
    m->cap_verts = cap;
    return 0;
}

static int nmesh_reserve_tris(nmesh *m, int want) {
    int *next;
    int cap;
    if (want <= m->cap_tris) return 0;
    cap = m->cap_tris > 0 ? m->cap_tris : 64;
    while (cap < want) cap *= 2;
    next = (int *)realloc(m->tris, (size_t)cap * 3u * sizeof(int));
    if (!next) return -1;
    m->tris = next;
    m->cap_tris = cap;
    return 0;
}

int nmesh_add_vert(nmesh *m, float x, float y, float z) {
    nvert *m_verts;
    int idx;
    if (!m) return -1;
    if (nmesh_reserve_verts(m, m->n_verts + 1) != 0) return -1;
    /* taken after the reserve: the reserve may realloc the array */
    m_verts = m->verts;
    idx = m->n_verts++;
    m_verts[idx].p[0] = x;
    m_verts[idx].p[1] = y;
    m_verts[idx].p[2] = z;
    m_verts[idx].n[0] = 0.0f;
    m_verts[idx].n[1] = 0.0f;
    m_verts[idx].n[2] = 1.0f;
    return idx;
}

int nmesh_add_tri(nmesh *m, int a, int b, int c) {
    int *m_tris;
    int idx;
    if (!m) return -1;
    if (a < 0 || b < 0 || c < 0) return -1;
    if (a >= m->n_verts || b >= m->n_verts || c >= m->n_verts) return -1;
    if (nmesh_reserve_tris(m, m->n_tris + 1) != 0) return -1;
    /* taken after the reserve: the reserve may realloc the array */
    m_tris = m->tris;
    idx = m->n_tris++;
    m_tris[idx * 3 + 0] = a;
    m_tris[idx * 3 + 1] = b;
    m_tris[idx * 3 + 2] = c;
    return idx;
}

void nmesh_recompute_normals(nmesh *m) {
    int *m_tris = m->tris;
    nvert *m_verts = m->verts;



    int i;
    if (!m) return;
    for (i = 0; i < m->n_verts; i++) {
        m_verts[i].n[0] = 0.0f;
        m_verts[i].n[1] = 0.0f;
        m_verts[i].n[2] = 0.0f;
    }
    for (i = 0; i < m->n_tris; i++) {
        const int a = m_tris[i * 3 + 0];
        const int b = m_tris[i * 3 + 1];
        const int c = m_tris[i * 3 + 2];
        float e1[3], e2[3], nrm[3];
        int v;
        for (v = 0; v < 3; v++) {
            e1[v] = m_verts[b].p[v] - m_verts[a].p[v];
            e2[v] = m_verts[c].p[v] - m_verts[a].p[v];
        }
        nrm[0] = e1[1] * e2[2] - e1[2] * e2[1];
        nrm[1] = e1[2] * e2[0] - e1[0] * e2[2];
        nrm[2] = e1[0] * e2[1] - e1[1] * e2[0];
        for (v = 0; v < 3; v++) {
            int k;
            const int idx[3] = {a, b, c};
            for (k = 0; k < 3; k++) m_verts[idx[k]].n[v] += nrm[v];
        }
    }
    for (i = 0; i < m->n_verts; i++) {
        const float len = sqrtf(m_verts[i].n[0] * m_verts[i].n[0] +
                                m_verts[i].n[1] * m_verts[i].n[1] +
                                m_verts[i].n[2] * m_verts[i].n[2]);
        if (len > 1e-9f) {
            m_verts[i].n[0] /= len;
            m_verts[i].n[1] /= len;
            m_verts[i].n[2] /= len;
        }
    }
}

void nmesh_bounds(const nmesh *m, float *lo, float *hi) {
    const nvert *m_verts = m->verts;



    int i, v;
    if (!m || !lo || !hi) return;
    for (v = 0; v < 3; v++) {
        lo[v] = 1e30f;
        hi[v] = -1e30f;
    }
    for (i = 0; i < m->n_verts; i++) {
        for (v = 0; v < 3; v++) {
            if (m_verts[i].p[v] < lo[v]) lo[v] = m_verts[i].p[v];
            if (m_verts[i].p[v] > hi[v]) hi[v] = m_verts[i].p[v];
        }
    }
    if (m->n_verts == 0) {
        for (v = 0; v < 3; v++) {
            lo[v] = -1.0f;
            hi[v] = 1.0f;
        }
    }
}

/* ---------------------------------------------------------- file container */

int nmesh_save(const nmesh *m, const char *path) {
    const int *m_tris = m->tris;
    const nvert *m_verts = m->verts;


    FILE *f;
    int version = NASSET_VERSION;
    if (!m || !path) return -1;
    f = fopen(path, "wb");
    if (!f) return -1;
    fwrite(NASSET_MESH_MAGIC, 1, 4, f);
    fwrite(&version, sizeof(version), 1, f);
    fwrite(m->name, 1, sizeof(m->name), f);
    fwrite(&m->n_verts, sizeof(m->n_verts), 1, f);
    fwrite(&m->n_tris, sizeof(m->n_tris), 1, f);
    if (m->n_verts > 0) fwrite(m_verts, sizeof(nvert), (size_t)m->n_verts, f);
    if (m->n_tris > 0) fwrite(m_tris, sizeof(int) * 3u, (size_t)m->n_tris, f);
    fclose(f);
    return 0;
}

int nmesh_load(nmesh *m, const char *path) {
    int *m_tris = m->tris;
    nvert *m_verts = m->verts;


    FILE *f;
    char magic[4];
    int version = 0;
    if (!m || !path) return -1;
    f = fopen(path, "rb");
    if (!f) return -1;
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, NASSET_MESH_MAGIC, 4) != 0) {
        fclose(f);
        return -1;
    }
    if (fread(&version, sizeof(version), 1, f) != 1 || version != NASSET_VERSION) {
        fclose(f);
        return -1;
    }
    nmesh_init(m, "loaded");
    if (fread(m->name, 1, sizeof(m->name), f) != sizeof(m->name) ||
        fread(&m->n_verts, sizeof(m->n_verts), 1, f) != 1 ||
        fread(&m->n_tris, sizeof(m->n_tris), 1, f) != 1) {
        fclose(f);
        nmesh_free(m);
        return -1;
    }
    if (nmesh_reserve_verts(m, m->n_verts) != 0 || nmesh_reserve_tris(m, m->n_tris) != 0) {
        fclose(f);
        nmesh_free(m);
        return -1;
    }
    if (m->n_verts > 0 &&
        fread(m_verts, sizeof(nvert), (size_t)m->n_verts, f) != (size_t)m->n_verts) {
        fclose(f);
        nmesh_free(m);
        return -1;
    }
    if (m->n_tris > 0 &&
        fread(m_tris, sizeof(int) * 3u, (size_t)m->n_tris, f) != (size_t)m->n_tris) {
        fclose(f);
        nmesh_free(m);
        return -1;
    }
    fclose(f);
    return 0;
}

int nmesh_write_obj(const nmesh *m, const char *path) {
    const int *m_tris = m->tris;
    const nvert *m_verts = m->verts;



    FILE *f;
    int i;
    if (!m || !path) return -1;
    f = fopen(path, "w");
    if (!f) return -1;
    fprintf(f, "# HNSW-GE native mesh: %s\n", m->name);
    for (i = 0; i < m->n_verts; i++) {
        fprintf(f, "v %f %f %f\n", m_verts[i].p[0], m_verts[i].p[1], m_verts[i].p[2]);
    }
    for (i = 0; i < m->n_verts; i++) {
        fprintf(f, "vn %f %f %f\n", m_verts[i].n[0], m_verts[i].n[1], m_verts[i].n[2]);
    }
    for (i = 0; i < m->n_tris; i++) {
        fprintf(f, "f %d %d %d\n",
                m_tris[i * 3 + 0] + 1, m_tris[i * 3 + 1] + 1, m_tris[i * 3 + 2] + 1);
    }
    fclose(f);
    return 0;
}

/* --------------------------------------------------------- editor ops/prims */

static int mesh_add_quad(nmesh *m, int a, int b, int c, int d) {
    if (nmesh_add_tri(m, a, b, c) < 0) return -1;
    return nmesh_add_tri(m, a, c, d);
}

int nmesh_primitive(nmesh *m, const char *kind, float sx, float sy, float sz, int seg) {
    int i, j;
    if (!m || !kind) return -1;
    if (seg < 3) seg = 3;
    if (seg > 64) seg = 64;

    if (strcmp(kind, "cube") == 0 || strcmp(kind, "box") == 0) {
        static const float cv[8][3] = {
            {-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
            {-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}
        };
        static const int cf[6][4] = {
            {0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4},
            {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}
        };
        int idx[8];
        int f;
        for (i = 0; i < 8; i++) {
            idx[i] = nmesh_add_vert(m, cv[i][0] * sx, cv[i][1] * sy, cv[i][2] * sz);
            if (idx[i] < 0) return -1;
        }
        for (f = 0; f < 6; f++) {
            if (mesh_add_quad(m, idx[cf[f][0]], idx[cf[f][1]], idx[cf[f][2]], idx[cf[f][3]]) < 0)
                return -1;
        }
    } else if (strcmp(kind, "sphere") == 0) {
        int *grid = (int *)malloc((size_t)(seg + 1) * (size_t)(seg + 1) * sizeof(int));
        if (!grid) return -1;
        for (i = 0; i <= seg; i++) {
            const double theta = TAP_PI * (double)i / (double)seg;
            for (j = 0; j <= seg; j++) {
                const double phi = TAP_TAU * (double)j / (double)seg;
                grid[i * (seg + 1) + j] = nmesh_add_vert(
                    m, (float)(sx * sin(theta) * cos(phi)),
                    (float)(sy * cos(theta)),
                    (float)(sz * sin(theta) * sin(phi)));
                if (grid[i * (seg + 1) + j] < 0) {
                    free(grid);
                    return -1;
                }
            }
        }
        for (i = 0; i < seg; i++) {
            for (j = 0; j < seg; j++) {
                const int a = grid[i * (seg + 1) + j];
                const int b = grid[(i + 1) * (seg + 1) + j];
                const int c = grid[(i + 1) * (seg + 1) + (j + 1)];
                const int d = grid[i * (seg + 1) + (j + 1)];
                if (mesh_add_quad(m, a, b, c, d) < 0) {
                    free(grid);
                    return -1;
                }
            }
        }
        free(grid);
    } else if (strcmp(kind, "cylinder") == 0 || strcmp(kind, "cone") == 0) {
        const int cone = (strcmp(kind, "cone") == 0);
        int *bottom = (int *)malloc((size_t)seg * sizeof(int));
        int *top = (int *)malloc((size_t)seg * sizeof(int));
        int base_c, top_c, ok = 1;
        if (!bottom || !top) {
            free(bottom);
            free(top);
            return -1;
        }
        for (i = 0; i < seg && ok; i++) {
            const double a = TAP_TAU * (double)i / (double)seg;
            bottom[i] = nmesh_add_vert(m, (float)(sx * cos(a)), -sy, (float)(sz * sin(a)));
            if (cone) {
                top[i] = -1;
            } else {
                top[i] = nmesh_add_vert(m, (float)(sx * cos(a)), sy, (float)(sz * sin(a)));
            }
            if (bottom[i] < 0 || (!cone && top[i] < 0)) ok = 0;
        }
        if (!ok) {
            free(bottom);
            free(top);
            return -1;
        }
        base_c = nmesh_add_vert(m, 0.0f, -sy, 0.0f);
        top_c = nmesh_add_vert(m, 0.0f, sy, 0.0f);
        if (base_c < 0 || top_c < 0) {
            free(bottom);
            free(top);
            return -1;
        }

        for (i = 0; i < seg && ok; i++) {
            const int n = (i + 1) % seg;
            if (nmesh_add_tri(m, base_c, bottom[n], bottom[i]) < 0) ok = 0;
            if (!ok) break;
            if (cone) {
                if (nmesh_add_tri(m, top_c, bottom[i], bottom[n]) < 0) ok = 0;
            } else {
                if (mesh_add_quad(m, bottom[i], bottom[n], top[n], top[i]) < 0) ok = 0;
                if (ok && nmesh_add_tri(m, top_c, top[i], top[n]) < 0) ok = 0;
            }
        }
        free(bottom);
        free(top);
        if (!ok) return -1;
    } else if (strcmp(kind, "plane") == 0) {
        const int a = nmesh_add_vert(m, -sx, 0.0f, -sz);
        const int b = nmesh_add_vert(m, sx, 0.0f, -sz);
        const int c = nmesh_add_vert(m, sx, 0.0f, sz);
        const int d = nmesh_add_vert(m, -sx, 0.0f, sz);
        if (a < 0 || b < 0 || c < 0 || d < 0) return -1;
        if (mesh_add_quad(m, a, b, c, d) < 0) return -1;
    } else if (strcmp(kind, "torus") == 0) {
        const float tube = 0.35f;
        int *grid = (int *)malloc((size_t)(seg + 1) * (size_t)(seg + 1) * sizeof(int));
        if (!grid) return -1;
        for (i = 0; i <= seg; i++) {
            const double u = TAP_TAU * (double)i / (double)seg;
            for (j = 0; j <= seg; j++) {
                const double v = TAP_TAU * (double)j / (double)seg;
                const double ring = tube * cos(v);
                grid[i * (seg + 1) + j] = nmesh_add_vert(
                    m,
                    (float)((sx + ring) * cos(u)),
                    (float)(sy * tube * sin(v)),
                    (float)((sz + ring) * sin(u)));
                if (grid[i * (seg + 1) + j] < 0) {
                    free(grid);
                    return -1;
                }
            }
        }
        for (i = 0; i < seg; i++) {
            for (j = 0; j < seg; j++) {
                const int a = grid[i * (seg + 1) + j];
                const int b = grid[(i + 1) * (seg + 1) + j];
                const int c = grid[(i + 1) * (seg + 1) + (j + 1)];
                const int d = grid[i * (seg + 1) + (j + 1)];
                if (mesh_add_quad(m, a, b, c, d) < 0) {
                    free(grid);
                    return -1;
                }
            }
        }
        free(grid);
    } else {
        return -1;
    }

    nmesh_recompute_normals(m);
    return 0;
}

int nmesh_subdivide(nmesh *m) {
    int *m_tris = m->tris;
    nvert *m_verts = m->verts;



    int i;
    int orig_tris;
    if (!m) return -1;
    orig_tris = m->n_tris;
    for (i = 0; i < orig_tris; i++) {
        const int ia = m_tris[i * 3 + 0];
        const int ib = m_tris[i * 3 + 1];
        const int ic = m_tris[i * 3 + 2];
        float ab[3], ac[3], bc[3];
        int iab, iac, ibc, v;
        for (v = 0; v < 3; v++) {
            ab[v] = 0.5f * (m_verts[ia].p[v] + m_verts[ib].p[v]);
            ac[v] = 0.5f * (m_verts[ia].p[v] + m_verts[ic].p[v]);
            bc[v] = 0.5f * (m_verts[ib].p[v] + m_verts[ic].p[v]);
        }
        iab = nmesh_add_vert(m, ab[0], ab[1], ab[2]);
        iac = nmesh_add_vert(m, ac[0], ac[1], ac[2]);
        ibc = nmesh_add_vert(m, bc[0], bc[1], bc[2]);
        if (iab < 0 || iac < 0 || ibc < 0) return -1;
        if (nmesh_add_tri(m, ia, iab, iac) < 0) return -1;
        if (nmesh_add_tri(m, iab, ib, ibc) < 0) return -1;
        if (nmesh_add_tri(m, iac, ibc, ic) < 0) return -1;
        if (nmesh_add_tri(m, iab, ibc, iac) < 0) return -1;
    }
    nmesh_recompute_normals(m);
    return m->n_tris - orig_tris;
}

int nmesh_sculpt_sphere(nmesh *m, const float *c, float radius,
                        const float *delta) {
    nvert *m_verts = m->verts;



    int i, moved = 0;
    if (!m || !c || !delta || radius <= 0.0f) return -1;
    for (i = 0; i < m->n_verts; i++) {
        const float dx = m_verts[i].p[0] - c[0];
        const float dy = m_verts[i].p[1] - c[1];
        const float dz = m_verts[i].p[2] - c[2];
        const float d = sqrtf(dx * dx + dy * dy + dz * dz);
        if (d > radius) continue;
        {
            /* smooth radial falloff, 1 at the centre and 0 at the rim */
            const float t = 1.0f - d / radius;
            const float w = t * t * (3.0f - 2.0f * t);
            m_verts[i].p[0] += delta[0] * w;
            m_verts[i].p[1] += delta[1] * w;
            m_verts[i].p[2] += delta[2] * w;
            moved++;
        }
    }
    nmesh_recompute_normals(m);
    return moved;
}

int nmesh_extrude_last(nmesh *m, const float *delta) {
    int *m_tris = m->tris;
    nvert *m_verts = m->verts;



    int a, b, c, na, nb, nc;
    if (!m || m->n_tris < 1) return -1;
    a = m_tris[(m->n_tris - 1) * 3 + 0];
    b = m_tris[(m->n_tris - 1) * 3 + 1];
    c = m_tris[(m->n_tris - 1) * 3 + 2];

    na = nmesh_add_vert(m, m_verts[a].p[0] + delta[0],
                        m_verts[a].p[1] + delta[1], m_verts[a].p[2] + delta[2]);
    nb = nmesh_add_vert(m, m_verts[b].p[0] + delta[0],
                        m_verts[b].p[1] + delta[1], m_verts[b].p[2] + delta[2]);
    nc = nmesh_add_vert(m, m_verts[c].p[0] + delta[0],
                        m_verts[c].p[1] + delta[1], m_verts[c].p[2] + delta[2]);
    if (na < 0 || nb < 0 || nc < 0) return -1;

    if (mesh_add_quad(m, a, b, nb, na) < 0) return -1;
    if (mesh_add_quad(m, b, c, nc, nb) < 0) return -1;
    if (mesh_add_quad(m, c, a, na, nc) < 0) return -1;
    if (nmesh_add_tri(m, na, nb, nc) < 0) return -1;

    nmesh_recompute_normals(m);
    return 3;
}

int nmesh_transform(nmesh *m, const float *scale, const float *offset) {
    nvert *m_verts = m->verts;



    int i, v;
    if (!m) return -1;
    for (i = 0; i < m->n_verts; i++) {
        for (v = 0; v < 3; v++) {
            if (scale) m_verts[i].p[v] *= scale[v];
            if (offset) m_verts[i].p[v] += offset[v];
        }
    }
    nmesh_recompute_normals(m);
    return m->n_verts;
}

/* ----------------------------------------------------------------- sprite */

int nsprite_init(nsprite *s, const char *name, int w, int h) {
    if (!s || w <= 0 || h <= 0) return -1;
    memset(s, 0, sizeof(*s));
    s->rgba = (unsigned char *)calloc((size_t)w * (size_t)h * 4u, 1);
    if (!s->rgba) return -1;
    s->w = w;
    s->h = h;
    if (name) strncpy(s->name, name, sizeof(s->name) - 1);
    return 0;
}

void nsprite_free(nsprite *s) {
    if (!s) return;
    free(s->rgba);
    s->rgba = NULL;
    s->w = 0;
    s->h = 0;
}

void nsprite_clear(nsprite *s, unsigned int rgba) {
    unsigned char *s_rgba = s->rgba;

    size_t i, n;
    if (!s || !s_rgba) return;
    n = (size_t)s->w * (size_t)s->h;
    for (i = 0; i < n; i++) {
        s_rgba[i * 4u + 0u] = (unsigned char)((rgba >> 24) & 0xFFu);
        s_rgba[i * 4u + 1u] = (unsigned char)((rgba >> 16) & 0xFFu);
        s_rgba[i * 4u + 2u] = (unsigned char)((rgba >> 8) & 0xFFu);
        s_rgba[i * 4u + 3u] = (unsigned char)(rgba & 0xFFu);
    }
}

void nsprite_brush(nsprite *s, int x, int y, int radius, unsigned int rgba, int soft) {
    unsigned char *s_rgba = s->rgba;

    int dx, dy;
    if (!s || !s_rgba || radius < 1) return;
    for (dy = -radius; dy <= radius; dy++) {
        for (dx = -radius; dx <= radius; dx++) {
            const int px = x + dx;
            const int py = y + dy;
            float w;
            size_t idx;
            if (px < 0 || py < 0 || px >= s->w || py >= s->h) continue;
            w = 1.0f - (float)(dx * dx + dy * dy) / (float)(radius * radius);
            if (w <= 0.0f) continue;
            if (soft) w = w * w;
            idx = ((size_t)py * (size_t)s->w + (size_t)px) * 4u;
            {
                const float sr = (float)((rgba >> 24) & 0xFFu);
                const float sg = (float)((rgba >> 16) & 0xFFu);
                const float sb = (float)((rgba >> 8) & 0xFFu);
                const float sa = (float)(rgba & 0xFFu) / 255.0f;
                s_rgba[idx + 0] = (unsigned char)(s_rgba[idx + 0] * (1.0f - w * sa) + sr * w * sa);
                s_rgba[idx + 1] = (unsigned char)(s_rgba[idx + 1] * (1.0f - w * sa) + sg * w * sa);
                s_rgba[idx + 2] = (unsigned char)(s_rgba[idx + 2] * (1.0f - w * sa) + sb * w * sa);
                s_rgba[idx + 3] = (unsigned char)tap_fmin(255.0f,
                    s_rgba[idx + 3] * (1.0f - w * sa) + 255.0f * w * sa);
            }
        }
    }
}

void nsprite_flood(nsprite *s, int x, int y, unsigned int rgba) {
    unsigned char *s_rgba = s->rgba;

    unsigned char target[4];
    int *stack;
    size_t sp = 0, cap;
    if (!s || !s_rgba || x < 0 || y < 0 || x >= s->w || y >= s->h) return;

    {
        const size_t idx = ((size_t)y * (size_t)s->w + (size_t)x) * 4u;
        target[0] = s_rgba[idx + 0];
        target[1] = s_rgba[idx + 1];
        target[2] = s_rgba[idx + 2];
        target[3] = s_rgba[idx + 3];
    }
    /* Reject a no-op fill so the flood cannot loop on identical pixels. */
    if (target[0] == (unsigned char)((rgba >> 24) & 0xFFu) &&
        target[1] == (unsigned char)((rgba >> 16) & 0xFFu) &&
        target[2] == (unsigned char)((rgba >> 8) & 0xFFu) &&
        target[3] == (unsigned char)(rgba & 0xFFu)) {
        return;
    }

    cap = (size_t)s->w * (size_t)s->h;
    stack = (int *)malloc(cap * 2u * sizeof(int));
    if (!stack) return;
    stack[sp * 2u + 0u] = x;
    stack[sp * 2u + 1u] = y;
    sp = 1;

    while (sp > 0) {
        int cx, cy, dir;
        sp--;
        cx = stack[sp * 2u + 0u];
        cy = stack[sp * 2u + 1u];

        for (dir = 0; dir < 4; dir++) {
            const int nx = cx + (dir == 0 ? 1 : (dir == 1 ? -1 : 0));
            const int ny = cy + (dir == 2 ? 1 : (dir == 3 ? -1 : 0));
            size_t idx;
            if (nx < 0 || ny < 0 || nx >= s->w || ny >= s->h) continue;
            idx = ((size_t)ny * (size_t)s->w + (size_t)nx) * 4u;
            if (s_rgba[idx + 0] != target[0] || s_rgba[idx + 1] != target[1] ||
                s_rgba[idx + 2] != target[2] || s_rgba[idx + 3] != target[3]) {
                continue;
            }
            s_rgba[idx + 0] = (unsigned char)((rgba >> 24) & 0xFFu);
            s_rgba[idx + 1] = (unsigned char)((rgba >> 16) & 0xFFu);
            s_rgba[idx + 2] = (unsigned char)((rgba >> 8) & 0xFFu);
            s_rgba[idx + 3] = (unsigned char)(rgba & 0xFFu);
            if (sp * 2u + 2u < cap * 2u) {
                stack[sp * 2u + 0u] = nx;
                stack[sp * 2u + 1u] = ny;
                sp++;
            }
        }
    }
    free(stack);
}

int nsprite_save(const nsprite *s, const char *path) {
    const unsigned char *s_rgba = s->rgba;


    FILE *f;
    int version = NASSET_VERSION;
    if (!s || !path) return -1;
    f = fopen(path, "wb");
    if (!f) return -1;
    fwrite(NASSET_SPRITE_MAGIC, 1, 4, f);
    fwrite(&version, sizeof(version), 1, f);
    fwrite(s->name, 1, sizeof(s->name), f);
    fwrite(&s->w, sizeof(s->w), 1, f);
    fwrite(&s->h, sizeof(s->h), 1, f);
    fwrite(s_rgba, 1, (size_t)s->w * (size_t)s->h * 4u, f);
    fclose(f);
    return 0;
}

int nsprite_load(nsprite *s, const char *path) {
    FILE *f;
    char magic[4];
    int version = 0;
    if (!s || !path) return -1;
    f = fopen(path, "rb");
    if (!f) return -1;
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, NASSET_SPRITE_MAGIC, 4) != 0) {
        fclose(f);
        return -1;
    }
    if (fread(&version, sizeof(version), 1, f) != 1 || version != NASSET_VERSION) {
        fclose(f);
        return -1;
    }
    memset(s, 0, sizeof(*s));
    if (fread(s->name, 1, sizeof(s->name), f) != sizeof(s->name) ||
        fread(&s->w, sizeof(s->w), 1, f) != 1 ||
        fread(&s->h, sizeof(s->h), 1, f) != 1) {
        fclose(f);
        return -1;
    }
    s->rgba = (unsigned char *)malloc((size_t)s->w * (size_t)s->h * 4u);
    if (!s->rgba) {
        fclose(f);
        return -1;
    }
    if (fread(s->rgba, 1, (size_t)s->w * (size_t)s->h * 4u, f) !=
        (size_t)s->w * (size_t)s->h * 4u) {
        fclose(f);
        nsprite_free(s);
        return -1;
    }
    fclose(f);
    return 0;
}

int nsprite_write_ppm(const nsprite *s, const char *path, int upscale) {
    const unsigned char *s_rgba = s->rgba;



    FILE *f;
    unsigned char *buf;
    int x, y, sx, sy;
    if (!s || !path || !s_rgba) return -1;
    if (upscale < 1) upscale = 1;

    f = fopen(path, "wb");
    if (!f) return -1;
    fprintf(f, "P6\n%d %d\n255\n", s->w * upscale, s->h * upscale);
    buf = (unsigned char *)malloc((size_t)s->w * (size_t)upscale * 3u);
    if (!buf) {
        fclose(f);
        return -1;
    }
    for (y = 0; y < s->h; y++) {
        for (sy = 0; sy < upscale; sy++) {
            for (x = 0; x < s->w; x++) {
                const size_t idx = ((size_t)y * (size_t)s->w + (size_t)x) * 4u;
                const float a = (float)s_rgba[idx + 3] / 255.0f;
                for (sx = 0; sx < upscale; sx++) {
                    const size_t o = ((size_t)x * (size_t)upscale + (size_t)sx) * 3u;
                    buf[o + 0] = (unsigned char)(s_rgba[idx + 0] * a);
                    buf[o + 1] = (unsigned char)(s_rgba[idx + 1] * a);
                    buf[o + 2] = (unsigned char)(s_rgba[idx + 2] * a);
                }
            }
            fwrite(buf, 1, (size_t)s->w * (size_t)upscale * 3u, f);
        }
    }
    free(buf);
    fclose(f);
    return 0;
}
