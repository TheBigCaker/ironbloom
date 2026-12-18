/* Ablation of the 4K fill's inner loop: same splat list, same band split,
 * progressively fewer per-pixel streams / expf calls, to see which of them the
 * 4K fill is actually paying for. Built five times with -DVARIANT=n. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

#ifndef VARIANT
#define VARIANT 0
#endif

#define FBW 3840
#define FBH 2160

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

/* CPU time of the whole process (all threads): what the fill actually got. */
static double now_cpu_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec / 1e6;
}

/* ---- framebuffer planes (allocated per variant as needed) ---- */
static float *rgb, *energy, *depth_arr, *osize;
static int *owner;
static long clears;

typedef struct { float r, g, b, e, d, os; int o; } px28;   /* 28 B interleaved */
typedef struct { float r, g, b, e; } px16;                  /* hot 16 B */
typedef struct { float d, os; int o; } px12;                /* depth 12 B */
static px28 *A;
static px16 *H;
static px12 *X;

/* exp(x) for x <= 0 from a minimax 2^f, no libm call. */
static float fexp_poly(float x) {
    float y = x * 1.442695041f;
    float n = floorf(y);
    float f = y - n;
    float p = 0.000154035304f;
    union { float f; int i; } u;
    int ni = (int)n;
    p = p * f + 0.00133335581f;
    p = p * f + 0.00961812911f;
    p = p * f + 0.0555041087f;
    p = p * f + 0.240226507f;
    p = p * f + 0.693147181f;
    p = p * f + 1.0f;
    if (ni < -126) return 0.0f;
    if (ni > 0) ni = 0;
    u.i = (ni + 127) * 8388608;
    return p * u.f;
}

static float fexp_lut(float x) {
    static float tab[65];
    static int ready = 0;
    float y, n, f, lo, hi;
    int i;
    if (!ready) {
        for (i = 0; i <= 64; i++) tab[i] = expf((float)i / 64.0f * 0.6931471806f);
        ready = 1;
    }
    y = x * 1.442695041f;
    n = floorf(y);
    f = y - n;
    i = (int)(f * 64.0f);
    if (i > 63) i = 63;
    lo = tab[i];
    hi = tab[i + 1];
    f = tab[i] + (hi - lo) * (f * 64.0f - (float)i);
    {
        union { float f; int i; } u;
        int ni = (int)n;
        if (ni < -126) return 0.0f;
        if (ni > 0) ni = 0;
        u.i = (ni + 127) * 8388608;
        return f * u.f;
    }
}

/* Padé (2,2) of exp(-x): exp(-x) ~ (12 - 6x + x^2)/(12 + 6x + x^2), clamped. */
static float fexp_pade(float x) {
    float x2;
    if (x < 0.0f) x = 0.0f;
    if (x > 20.0f) return 0.0f;
    x2 = x * x;
    return (12.0f - 6.0f * x + x2) / (12.0f + 6.0f * x + x2);
}

static void sep_factors(float *dst, int n, int start, float c, float inv_r2) {
    int i;
    for (i = 0; i < n; i++) {
        const float d = (float)(start + i) + 0.5f - c;
        dst[i] = expf(-3.2f * d * d * inv_r2);
    }
}

static void blob(float cx, float cy, float radius, const float *crgb, float amp,
                 float dep, int prim_id, float prim_size, int row_lo, int row_hi) {
    float stack_x[256], stack_y[256];
    float *ex = stack_x, *ey = stack_y;
    int x0, x1, y0, y1, x, y, span_x, span_y;
    float inv_r2;
    if (amp <= 0.0f || radius <= 0.0f) return;
    if (radius < 0.75f) radius = 0.75f;
    x0 = (int)floorf(cx - radius); x1 = (int)ceilf(cx + radius);
    y0 = (int)floorf(cy - radius); y1 = (int)ceilf(cy + radius);
    if (x1 < 0 || y1 < 0 || x0 >= FBW || y0 >= FBH) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= FBW) x1 = FBW - 1;
    if (y1 >= FBH) y1 = FBH - 1;
    if (y0 < row_lo) y0 = row_lo;
    if (y1 > row_hi) y1 = row_hi;
    if (y0 > y1) return;
    span_x = x1 - x0 + 1;
    span_y = y1 - y0 + 1;
    if (span_x > 256) { ex = (float *)malloc((size_t)span_x * sizeof(float)); if (!ex) return; }
    if (span_y > 256) { ey = (float *)malloc((size_t)span_y * sizeof(float)); if (!ey) { if (ex != stack_x) free(ex); return; } }
    inv_r2 = 1.0f / (radius * radius);
    sep_factors(ex, span_x, x0, cx, inv_r2);
    sep_factors(ey, span_y, y0, cy, inv_r2);

    for (y = y0; y <= y1; y++) {
        const float eyv = ey[y - y0];
        const size_t row = (size_t)y * (size_t)FBW;
        float *row_rgb = rgb + row * 3u;
        float *row_e = energy + row;
        float *row_d = depth_arr + row;
        int *row_o = owner + row;
        float *row_s = osize + row;
        for (x = x0; x <= x1; x++) {
            float w;
            float *prgb;
            w = (ex[x - x0] * eyv - 0.0408f) * 1.0425f * amp;
            if (w <= 0.0f) continue;
#if VARIANT == 0
            /* full engine loop */
            if (dep > row_d[x]) {
                const float k = (prim_id != row_o[x]) ? 3.5f : 0.9f;
                w *= expf(-k * (dep - row_d[x]));
            }
            prgb = row_rgb + (size_t)x * 3u;
            if (dep < row_d[x] && prim_id != row_o[x] && row_o[x] >= 0 &&
                row_d[x] - dep > 0.5f * row_s[x]) {
                const float f = expf(-3.5f * (row_d[x] - dep));
                prgb[0] *= f; prgb[1] *= f; prgb[2] *= f;
                row_e[x] *= f;
                clears++;
            }
            prgb[0] += crgb[0] * w;
            prgb[1] += crgb[1] * w;
            prgb[2] += crgb[2] * w;
            row_e[x] += w;
            if (dep < row_d[x]) { row_d[x] = dep; row_o[x] = prim_id; row_s[x] = prim_size; }
#elif VARIANT == 1
            /* depth test kept, clearing branch removed */
            if (dep > row_d[x]) {
                const float k = (prim_id != row_o[x]) ? 3.5f : 0.9f;
                w *= expf(-k * (dep - row_d[x]));
            }
            prgb = row_rgb + (size_t)x * 3u;
            prgb[0] += crgb[0] * w;
            prgb[1] += crgb[1] * w;
            prgb[2] += crgb[2] * w;
            row_e[x] += w;
            if (dep < row_d[x]) { row_d[x] = dep; row_o[x] = prim_id; row_s[x] = prim_size; }
#elif VARIANT == 2
            /* no expf at all, no depth work: rgb + energy only (2 streams) */
            prgb = row_rgb + (size_t)x * 3u;
            prgb[0] += crgb[0] * w;
            prgb[1] += crgb[1] * w;
            prgb[2] += crgb[2] * w;
            row_e[x] += w;
#elif VARIANT == 3
            /* rgb only (1 stream), no energy */
            prgb = row_rgb + (size_t)x * 3u;
            prgb[0] += crgb[0] * w;
            prgb[1] += crgb[1] * w;
            prgb[2] += crgb[2] * w;
#elif VARIANT == 5
            /* full streams, expf replaced by a cheap rational */
            if (dep > row_d[x]) {
                const float k = (prim_id != row_o[x]) ? 3.5f : 0.9f;
                w *= 1.0f / (1.0f + k * (dep - row_d[x]));
            }
            prgb = row_rgb + (size_t)x * 3u;
            if (dep < row_d[x] && prim_id != row_o[x] && row_o[x] >= 0 &&
                row_d[x] - dep > 0.5f * row_s[x]) {
                const float f = 1.0f / (1.0f + 3.5f * (row_d[x] - dep));
                prgb[0] *= f; prgb[1] *= f; prgb[2] *= f;
                row_e[x] *= f;
                clears++;
            }
            prgb[0] += crgb[0] * w;
            prgb[1] += crgb[1] * w;
            prgb[2] += crgb[2] * w;
            row_e[x] += w;
            if (dep < row_d[x]) { row_d[x] = dep; row_o[x] = prim_id; row_s[x] = prim_size; }
#elif VARIANT == 6
            /* expf kept, owner/osize streams dropped: rgb + e + d */
            if (dep > row_d[x]) {
                w *= expf(-3.5f * (dep - row_d[x]));
            }
            prgb = row_rgb + (size_t)x * 3u;
            prgb[0] += crgb[0] * w;
            prgb[1] += crgb[1] * w;
            prgb[2] += crgb[2] * w;
            row_e[x] += w;
            if (dep < row_d[x]) row_d[x] = dep;
#elif VARIANT == 7
            /* identical math, ONE interleaved 28 B stream */
            {
                px28 *p = A + row + (size_t)x;
                if (dep > p->d) {
                    const float k = (prim_id != p->o) ? 3.5f : 0.9f;
                    w *= expf(-k * (dep - p->d));
                }
                if (dep < p->d && prim_id != p->o && p->o >= 0 &&
                    p->d - dep > 0.5f * p->os) {
                    const float f = expf(-3.5f * (p->d - dep));
                    p->r *= f; p->g *= f; p->b *= f;
                    p->e *= f;
                    clears++;
                }
                p->r += crgb[0] * w;
                p->g += crgb[1] * w;
                p->b += crgb[2] * w;
                p->e += w;
                if (dep < p->d) { p->d = dep; p->o = prim_id; p->os = prim_size; }
            }
#elif VARIANT == 8
            /* identical math, hot 16 B (rgbe) + aux 12 B (d,os,o) */
            {
                px16 *h = H + row + (size_t)x;
                px12 *q = X + row + (size_t)x;
                if (dep > q->d) {
                    const float k = (prim_id != q->o) ? 3.5f : 0.9f;
                    w *= expf(-k * (dep - q->d));
                }
                if (dep < q->d && prim_id != q->o && q->o >= 0 &&
                    q->d - dep > 0.5f * q->os) {
                    const float f = expf(-3.5f * (q->d - dep));
                    h->r *= f; h->g *= f; h->b *= f;
                    h->e *= f;
                    clears++;
                }
                h->r += crgb[0] * w;
                h->g += crgb[1] * w;
                h->b += crgb[2] * w;
                h->e += w;
                if (dep < q->d) { q->d = dep; q->o = prim_id; q->os = prim_size; }
            }
#elif VARIANT == 9
            /* identical math, both expf replaced by a polynomial 2^f */
            if (dep > row_d[x]) {
                const float k = (prim_id != row_o[x]) ? 3.5f : 0.9f;
                w *= fexp_poly(-k * (dep - row_d[x]));
            }
            prgb = row_rgb + (size_t)x * 3u;
            if (dep < row_d[x] && prim_id != row_o[x] && row_o[x] >= 0 &&
                row_d[x] - dep > 0.5f * row_s[x]) {
                const float f = fexp_poly(-3.5f * (row_d[x] - dep));
                prgb[0] *= f; prgb[1] *= f; prgb[2] *= f;
                row_e[x] *= f;
                clears++;
            }
            prgb[0] += crgb[0] * w;
            prgb[1] += crgb[1] * w;
            prgb[2] += crgb[2] * w;
            row_e[x] += w;
            if (dep < row_d[x]) { row_d[x] = dep; row_o[x] = prim_id; row_s[x] = prim_size; }
#elif VARIANT == 10
            /* identical math, both expf replaced by a 64-entry table + lerp */
            if (dep > row_d[x]) {
                const float k = (prim_id != row_o[x]) ? 3.5f : 0.9f;
                w *= fexp_lut(-k * (dep - row_d[x]));
            }
            prgb = row_rgb + (size_t)x * 3u;
            if (dep < row_d[x] && prim_id != row_o[x] && row_o[x] >= 0 &&
                row_d[x] - dep > 0.5f * row_s[x]) {
                const float f = fexp_lut(-3.5f * (row_d[x] - dep));
                prgb[0] *= f; prgb[1] *= f; prgb[2] *= f;
                row_e[x] *= f;
                clears++;
            }
            prgb[0] += crgb[0] * w;
            prgb[1] += crgb[1] * w;
            prgb[2] += crgb[2] * w;
            row_e[x] += w;
            if (dep < row_d[x]) { row_d[x] = dep; row_o[x] = prim_id; row_s[x] = prim_size; }
#elif VARIANT == 11
            /* identical math, both expf replaced by a Padé (2,2) */
            if (dep > row_d[x]) {
                const float k = (prim_id != row_o[x]) ? 3.5f : 0.9f;
                w *= fexp_pade(k * (dep - row_d[x]));
            }
            prgb = row_rgb + (size_t)x * 3u;
            if (dep < row_d[x] && prim_id != row_o[x] && row_o[x] >= 0 &&
                row_d[x] - dep > 0.5f * row_s[x]) {
                const float f = fexp_pade(3.5f * (row_d[x] - dep));
                prgb[0] *= f; prgb[1] *= f; prgb[2] *= f;
                row_e[x] *= f;
                clears++;
            }
            prgb[0] += crgb[0] * w;
            prgb[1] += crgb[1] * w;
            prgb[2] += crgb[2] * w;
            row_e[x] += w;
            if (dep < row_d[x]) { row_d[x] = dep; row_o[x] = prim_id; row_s[x] = prim_size; }
#elif VARIANT == 12
            /* identical math, attenuation expf on its actual range (<0.5) via a
             * degree-4 polynomial; falls back to expf outside it. */
            if (dep > row_d[x]) {
                const float k = (prim_id != row_o[x]) ? 3.5f : 0.9f;
                const float xf = k * (dep - row_d[x]);
                if (xf < 0.5f) {
                    float p = 3.253463230e-02f;
                    p = p * xf - 1.628425497e-01f;
                    p = p * xf + 4.993304945e-01f;
                    p = p * xf - 9.999585296e-01f;
                    p = p * xf + 9.999995860e-01f;
                    w *= p;
                } else {
                    w *= expf(-xf);
                }
            }
            prgb = row_rgb + (size_t)x * 3u;
            if (dep < row_d[x] && prim_id != row_o[x] && row_o[x] >= 0 &&
                row_d[x] - dep > 0.5f * row_s[x]) {
                const float f = expf(-3.5f * (row_d[x] - dep));
                prgb[0] *= f; prgb[1] *= f; prgb[2] *= f;
                row_e[x] *= f;
                clears++;
            }
            prgb[0] += crgb[0] * w;
            prgb[1] += crgb[1] * w;
            prgb[2] += crgb[2] * w;
            row_e[x] += w;
            if (dep < row_d[x]) { row_d[x] = dep; row_o[x] = prim_id; row_s[x] = prim_size; }
#elif VARIANT == 13
            /* degree-4 minimax, Estrin (shorter dependency chain than Horner) */
            if (dep > row_d[x]) {
                const float k = (prim_id != row_o[x]) ? 3.5f : 0.9f;
                const float xf = k * (dep - row_d[x]);
                if (xf < 0.5f) {
                    const float x2 = xf * xf;
                    const float a = 9.999995860e-01f + xf * -9.999585296e-01f;
                    const float b = 4.993304945e-01f + xf * -1.628425497e-01f;
                    w *= (a + x2 * (b + x2 * 3.253463230e-02f));
                } else {
                    w *= expf(-xf);
                }
            }
            prgb = row_rgb + (size_t)x * 3u;
            if (dep < row_d[x] && prim_id != row_o[x] && row_o[x] >= 0 &&
                row_d[x] - dep > 0.5f * row_s[x]) {
                const float f = expf(-3.5f * (row_d[x] - dep));
                prgb[0] *= f; prgb[1] *= f; prgb[2] *= f;
                row_e[x] *= f;
                clears++;
            }
            prgb[0] += crgb[0] * w;
            prgb[1] += crgb[1] * w;
            prgb[2] += crgb[2] * w;
            row_e[x] += w;
            if (dep < row_d[x]) { row_d[x] = dep; row_o[x] = prim_id; row_s[x] = prim_size; }
#else
            /* envelope only: no stores at all */
            clears += (long)(w > 0.0f);
#endif
        }
    }
    if (ex != stack_x) free(ex);
    if (ey != stack_y) free(ey);
}

static wash_splat *sv;
static int sn;
static int band_h, nthreads;

typedef struct { int pad; } dummy;

static void run_range(int lo, int hi) {
    int b;
    for (b = lo; b < hi; b += band_h) {
        int blo = b, bhi = b + band_h - 1, i;
        if (bhi > hi - 1) bhi = hi - 1;
        for (i = 0; i < sn; i++) {
            const wash_splat *sp = &sv[i];
            if (ceilf(sp->sy + sp->radius) < (float)blo) continue;
            if (floorf(sp->sy - sp->radius) > (float)bhi) continue;
            blob(sp->sx, sp->sy, sp->radius, sp->tint, sp->energy, sp->depth,
                 sp->prim_id, sp->prim_size, blo, bhi);
        }
    }
}

#include <pthread.h>
typedef struct { int slot, lo, hi; } tjob;
static void *tmain(void *p) { tjob *j = (tjob *)p; run_range(j->lo, j->hi); return NULL; }

int main(int argc, char **argv) {
    const char *path = "/tmp/splats4k.bin";
    int rep = 3, it, ai;
    FILE *f;
    int n;
    wash_splat *v;
    size_t npx = (size_t)FBW * FBH;
    double best = 1e30;
    band_h = 1080; nthreads = 2;
    for (ai = 1; ai < argc; ai++) {
        if (!strcmp(argv[ai], "--band")) band_h = atoi(argv[++ai]);
        else if (!strcmp(argv[ai], "--threads")) nthreads = atoi(argv[++ai]);
        else if (!strcmp(argv[ai], "--rep")) rep = atoi(argv[++ai]);
        else if (!strcmp(argv[ai], "--file")) path = argv[++ai];
    }
    f = fopen(path, "rb");
    if (!f) return 1;
    if (fread(&n, sizeof(int), 1, f) != 1) return 1;
    v = malloc((size_t)n * sizeof(wash_splat));
    if (fread(v, sizeof(wash_splat), (size_t)n, f) != (size_t)n) return 1;
    fclose(f);
    sv = v; sn = n;
    rgb = calloc(npx * 3, sizeof(float));
    energy = calloc(npx, sizeof(float));
    depth_arr = malloc(npx * sizeof(float));
    owner = malloc(npx * sizeof(int));
    osize = malloc(npx * sizeof(float));
    A = (px28 *)calloc(npx, sizeof(px28));
    H = (px16 *)calloc(npx, sizeof(px16));
    X = (px12 *)calloc(npx, sizeof(px12));
    if (!rgb || !energy || !depth_arr || !owner || !osize || !A || !H || !X) return 1;

    for (it = 0; it < rep; it++) {
        double t0, t1;
        pthread_t th[8];
        tjob jobs[8];
        int t, started[8];
        size_t k;
        for (k = 0; k < npx; k++) {
            depth_arr[k] = 1e30f; owner[k] = -1; rgb[k*3]=rgb[k*3+1]=rgb[k*3+2]=0; energy[k]=0; osize[k]=0;
            A[k].d = 1e30f; A[k].o = -1; A[k].r = A[k].g = A[k].b = A[k].e = A[k].os = 0.0f;
            H[k].r = H[k].g = H[k].b = H[k].e = 0.0f;
            X[k].d = 1e30f; X[k].o = -1; X[k].os = 0.0f;
        }
        clears = 0;
        t0 = now_cpu_ms();
        for (t = 1; t < nthreads; t++) {
            jobs[t].slot = t;
            jobs[t].lo = (int)((long long)FBH * t / nthreads);
            jobs[t].hi = (int)((long long)FBH * (t + 1) / nthreads);
            started[t] = pthread_create(&th[t], NULL, tmain, &jobs[t]) == 0;
        }
        run_range(0, FBH / nthreads);
        for (t = 1; t < nthreads; t++) if (started[t]) pthread_join(th[t], NULL);
        t1 = now_cpu_ms();
        if (t1 - t0 < best) best = t1 - t0;
    }
    printf("variant %d  band %4d  threads %d  fill_cpu %8.2f ms  clears %ld\n",
           VARIANT, band_h, nthreads, best, clears);
    return 0;
}
