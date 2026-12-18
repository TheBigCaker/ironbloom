#!/usr/bin/env python3
"""Scratch copy of the HNSW-GE native wave wash engine, patched for body-scale
point clouds:  WASH_MAX_PRIMS 64 -> 131072, the per-frame wash order moved off
the stack to the heap and sorted with qsort (the original insertion sort is
O(n^2) and would dominate at 69k prims), and a new flat ABI entry point

    hnswge_wash_cloud(xyz, rgb, radius, n, cam_pos, cam_target, fov_deg,
                      energy, taps, absorb, w, h, rgb_out, stats)

The clone itself is left untouched apart from nothing: this script only reads
artifacts/hnsw-ge-live/src/native.
"""
import pathlib
import shutil
import sys

LIVE = pathlib.Path("artifacts/hnsw-ge-live/src/native")
OUT = pathlib.Path("artifacts/ww-scratch/native")

CLOUD_C = r'''
/* wash_cloud.c -- host-supplied point cloud ABI: camera and per-point radius.
 *
 * Unlike hnswge_wash_points this takes the camera explicitly, one radius per
 * point, and refuses (rather than silently truncating) a cloud larger than
 * WASH_MAX_PRIMS.
 */
#include "native_fb.h"
#include "wave_wash.h"

#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#define HNSWGE_EXPORT __declspec(dllexport)
#else
#define HNSWGE_EXPORT __attribute__((visibility("default")))
#endif

/* out_stats: {prims, taps, splats, pixels, peak_micro}  (peak in 1e-6 units) */
HNSWGE_EXPORT int hnswge_wash_cloud(const float *xyz, const float *rgb,
                                    const float *radius, int n_points,
                                    const float *cam_pos, const float *cam_target,
                                    float fov_deg, float energy, int taps,
                                    float absorb, int w, int h,
                                    unsigned char *rgb_out, long *out_stats) {
    wash_scene *sc;
    native_fb fb;
    wash_stats st;
    int i;

    if (!xyz || !rgb || !rgb_out || n_points <= 0 || w <= 0 || h <= 0) return -1;
    if (n_points > WASH_MAX_PRIMS) return -2;

    sc = (wash_scene *)malloc(sizeof(wash_scene));
    if (!sc) return -3;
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

    if (fb_init(&fb, w, h) != 0) {
        free(sc);
        return -4;
    }
    if (wash_render(sc, 0.0f, &fb, &st) != 0) {
        fb_free(&fb);
        free(sc);
        return -5;
    }
    fb_resolve_rgba(&fb, rgb_out);
    fb_free(&fb);

    if (out_stats) {
        out_stats[0] = (long)st.prims;
        out_stats[1] = (long)st.taps;
        out_stats[2] = st.splats;
        out_stats[3] = st.pixels;
        out_stats[4] = (long)(st.peak_energy * 1000000.0f);
    }
    free(sc);
    return 0;
}
'''

ORDER_CMP = r'''
/* Farthest-first wash order, deterministic on equal depth (lower index first,
 * i.e. the same tie-break the old stable insertion sort used). */
static int wash_order_cmp(const void *a, const void *b) {
    const wash_prim_order *pa = (const wash_prim_order *)a;
    const wash_prim_order *pb = (const wash_prim_order *)b;
    if (pa->z < pb->z) return 1;
    if (pa->z > pb->z) return -1;
    if (pa->idx < pb->idx) return -1;
    if (pa->idx > pb->idx) return 1;
    return 0;
}
'''


def must(text, old, new, what):
    if text.count(old) != 1:
        sys.exit("patch target not found exactly once (%s): %d hits" % (what, text.count(old)))
    return text.replace(old, new)


def main():
    if OUT.exists():
        shutil.rmtree(OUT)
    OUT.mkdir(parents=True)
    for f in LIVE.glob("*.c"):
        shutil.copy2(f, OUT / f.name)
    for f in LIVE.glob("*.h"):
        shutil.copy2(f, OUT / f.name)
    shutil.copy2(LIVE / "Makefile", OUT / "Makefile")

    # ---- header: raise the cap, keep it overridable -----------------------
    h = (OUT / "wave_wash.h").read_text()
    h = must(h, "#define WASH_MAX_PRIMS 64",
             "#ifndef WASH_MAX_PRIMS\n#define WASH_MAX_PRIMS 131072\n#endif", "WASH_MAX_PRIMS")
    (OUT / "wave_wash.h").write_text(h)

    # ---- wash_render: heap order array + qsort ---------------------------
    c = (OUT / "wave_wash.c").read_text()
    if "#include <stdlib.h>" not in c:
        c = must(c, '#include "wave_wash.h"', '#include "wave_wash.h"\n#include <stdlib.h>',
                 "stdlib include")

    c = must(c, "/* Far taps wash first so the near ones carry the energy: painter's wash order. */",
             ORDER_CMP.strip() +
             "\n\n/* Far taps wash first so the near ones carry the energy: painter's wash order. */",
             "order comparator")

    c = must(c, "    wash_prim_order order[WASH_MAX_PRIMS];",
             "    wash_prim_order *order;", "order declaration")

    c = must(c, "    if (!s || !fb) return -1;\n",
             "    if (!s || !fb) return -1;\n"
             "    order = (wash_prim_order *)malloc(sizeof(wash_prim_order) *\n"
             "                                      (size_t)(s->n_prims > 0 ? s->n_prims : 1));\n"
             "    if (!order) return -1;\n", "order malloc")

    c = must(c, "    if (tapsor_init(&ts, 1, TAP_STRINGS, WASH_MAX_TAPS) != 0) return -1;",
             "    if (tapsor_init(&ts, 1, TAP_STRINGS, WASH_MAX_TAPS) != 0) {\n"
             "        free(order);\n        return -1;\n    }", "tapsor fail path")

    # replace the O(n^2) insertion sort with qsort over the same keys
    start = c.index("    n_order = s->n_prims;")
    end = c.index("    for (i = 0; i < n_order; i++) {", start)
    c = c[:start] + (
        "    n_order = s->n_prims;\n"
        "    /* O(n log n): at body scale (tens of thousands of prims) the\n"
        "     * insertion sort this replaced was the whole frame time. */\n"
        "    qsort(order, (size_t)n_order, sizeof(wash_prim_order), wash_order_cmp);\n\n"
    ) + c[end:]

    c = must(c, "    tapsor_free(&ts);\n    return 0;\n}",
             "    tapsor_free(&ts);\n    free(order);\n    return 0;\n}", "order free")

    (OUT / "wave_wash.c").write_text(c)
    (OUT / "wash_cloud.c").write_text(CLOUD_C)

    print("scratch engine at", OUT)
    print("WASH_MAX_PRIMS:", [l for l in (OUT / "wave_wash.h").read_text().splitlines()
                               if "WASH_MAX_PRIMS" in l])
    print("qsort present:", "qsort(order" in (OUT / "wave_wash.c").read_text())
    print("insertion sort gone:", "while (j >= 0 && order[j].z < key_z)" not in (OUT / "wave_wash.c").read_text())


if __name__ == "__main__":
    main()
