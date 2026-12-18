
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
