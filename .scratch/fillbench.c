/* Replay the real 4K splat list into a 3840x2160 framebuffer, splitting the
 * raster into row bands of a chosen height, and time it. This is exactly the
 * engine's phase 2 (same skip rule, same fb_wash_blob_rows, same fb_parallel
 * band split) so the numbers are comparable to wash_render's fill. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

typedef struct {
    int w, h;
    float *rgb;
    float *energy;
    float *depth;
    int *owner;
    float *osize;
    long clears;
    float sky[3];
} native_fb;

int fb_init(native_fb *fb, int w, int h);
void fb_free(native_fb *fb);
void fb_clear(native_fb *fb, const float *sky);
void fb_wash_blob_rows(native_fb *fb, float cx, float cy, float radius,
                       const float *rgb, float amp, float depth, int prim_id,
                       float prim_size, int row_lo, int row_hi);
void fb_parallel(int nthreads, int n, void (*fn)(void *, int, int, int), void *arg);

typedef struct {
    float sx, sy, radius;
    float tint[3];
    float energy;
    float depth;
    int prim_id;
    float prim_size;
} wash_splat;

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec / 1e6;
}

typedef struct {
    native_fb *fb;
    const wash_splat *v;
    int n;
    int band;
} job;

/* Same body as wash_raster_band, with the band height as a parameter. */
static void raster_range(job *j, int lo, int hi) {
    int b;
    if (hi <= lo) return;
    for (b = lo; b < hi; b += j->band) {
        int blo = b, bhi = b + j->band - 1;
        int i;
        if (bhi > hi - 1) bhi = hi - 1;
        for (i = 0; i < j->n; i++) {
            const wash_splat *sp = &j->v[i];
            if (ceilf(sp->sy + sp->radius) < (float)blo) continue;
            if (floorf(sp->sy - sp->radius) > (float)bhi) continue;
            fb_wash_blob_rows(j->fb, sp->sx, sp->sy, sp->radius, sp->tint,
                              sp->energy, sp->depth, sp->prim_id, sp->prim_size,
                              blo, bhi);
        }
    }
}

static void worker(void *arg, int slot, int lo, int hi) {
    job *j = (job *)arg;
    (void)slot;
    raster_range(j, lo, hi);
}

/* ---- exact touch count: the engine's own rim test, w = (ex*ey-0.0408)*1.0425*amp */
static long count_touches(const wash_splat *v, int n, int fbw, int fbh) {
    long total = 0;
    int i;
    for (i = 0; i < n; i++) {
        const wash_splat *sp = &v[i];
        float r = sp->radius, inv_r2;
        int x0, x1, y0, y1, x, y;
        float exv, eyv;
        if (sp->energy <= 0.0f || r <= 0.0f) continue;
        if (r < 0.75f) r = 0.75f;
        inv_r2 = 1.0f / (r * r);
        x0 = (int)floorf(sp->sx - r); x1 = (int)ceilf(sp->sx + r);
        y0 = (int)floorf(sp->sy - r); y1 = (int)ceilf(sp->sy + r);
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 >= fbw) x1 = fbw - 1;
        if (y1 >= fbh) y1 = fbh - 1;
        if (x0 > x1 || y0 > y1) continue;
        for (y = y0; y <= y1; y++) {
            float dy = (float)y + 0.5f - sp->sy;
            int row_hits = 0;
            eyv = expf(-3.2f * dy * dy * inv_r2);
            for (x = x0; x <= x1; x++) {
                float dx = (float)x + 0.5f - sp->sx;
                exv = expf(-3.2f * dx * dx * inv_r2);
                if ((exv * eyv - 0.0408f) * 1.0425f * sp->energy > 0.0f) row_hits++;
            }
            total += row_hits;
        }
    }
    return total;
}

int main(int argc, char **argv) {
    const char *path = "/tmp/splats4k.bin";
    int band = 1080, threads = 2, fbh = 2160, fbw = 3840, rep = 5;
    int touch_only = 0, i, it;
    float scale = 1.0f;   /* multiplies every splat radius: the overdraw knob */
    FILE *f;
    int n;
    wash_splat *v;
    native_fb fb;
    double best = 1e30;
    long touches = 0;
    int argi;

    for (argi = 1; argi < argc; argi++) {
        if (!strcmp(argv[argi], "--band") && argi + 1 < argc) band = atoi(argv[++argi]);
        else if (!strcmp(argv[argi], "--threads") && argi + 1 < argc) threads = atoi(argv[++argi]);
        else if (!strcmp(argv[argi], "--rep") && argi + 1 < argc) rep = atoi(argv[++argi]);
        else if (!strcmp(argv[argi], "--touch")) touch_only = 1;
        else if (!strcmp(argv[argi], "--w") && argi + 1 < argc) fbw = atoi(argv[++argi]);
        else if (!strcmp(argv[argi], "--h") && argi + 1 < argc) fbh = atoi(argv[++argi]);
        else if (!strcmp(argv[argi], "--file") && argi + 1 < argc) path = argv[++argi];
        else if (!strcmp(argv[argi], "--scale") && argi + 1 < argc) scale = (float)atof(argv[++argi]);
    }

    f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "open %s failed\n", path); return 1; }
    if (fread(&n, sizeof(int), 1, f) != 1) return 1;
    v = (wash_splat *)malloc((size_t)n * sizeof(wash_splat));
    if (fread(v, sizeof(wash_splat), (size_t)n, f) != (size_t)n) return 1;
    fclose(f);
    if (scale != 1.0f) {
        for (i = 0; i < n; i++) v[i].radius *= scale;
    }
    memset(&fb, 0, sizeof(fb));
    if (fb_init(&fb, fbw, fbh) != 0) return 1;

    if (touch_only) {
        const float sky[3] = {0.0f, 0.0f, 0.0f};
        double t0, t1;
        fb_clear(&fb, sky);
        t0 = now_ms();
        touches = count_touches(v, n, fbw, fbh);
        t1 = now_ms();
        printf("scale %.2f  splats %d  touches %ld  (count pass %.1f ms)\n",
               (double)scale, n, touches, t1 - t0);
        fb_free(&fb);
        free(v);
        return 0;
    }

    for (it = 0; it < rep; it++) {
        job j;
        const float sky[3] = {0.0f, 0.0f, 0.0f};
        double t0, t1;
        fb_clear(&fb, sky);
        j.fb = &fb; j.v = v; j.n = n; j.band = band;
        t0 = now_ms();
        fb_parallel(threads, fbh, worker, &j);
        t1 = now_ms();
        if (t1 - t0 < best) best = t1 - t0;
    }
    /* Cheap sanity: total energy is band-split invariant by construction. */
    {
        double e = 0.0;
        size_t k, npx = (size_t)fbw * (size_t)fbh;
        for (k = 0; k < npx; k++) e += fb.energy[k];
        printf("scale %.2f  band %5d rows  footprint %7.2f MB  threads %d  fill %8.2f ms  energy %.6f\n",
               (double)scale, band, (double)band * fbw * 28.0 / (1024.0 * 1024.0), threads, best, e);
    }
    fb_free(&fb);
    free(v);
    (void)i;
    return 0;
}
