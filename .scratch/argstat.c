/* What the depth expf actually gets called with, over the real 4K splat list:
 * how often each of the two expf calls runs, and the distribution of its
 * argument. Load-insensitive (single pass, no timing claimed). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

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

static float *rgb, *energy, *depth_arr, *osize;
static int *owner;

#define NB 24
static long n_atten, n_clear, n_touch;
static long hist_atten[NB], hist_clear[NB];

static void bump(long *h, float x) {
    int b;
    if (x < 0.0f) x = 0.0f;
    b = (int)(x * 4.0f);          /* 0.25-wide bins */
    if (b >= NB) b = NB - 1;
    h[b]++;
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
    span_x = x1 - x0 + 1; span_y = y1 - y0 + 1;
    if (span_x > 256) ex = (float *)malloc((size_t)span_x * sizeof(float));
    if (span_y > 256) ey = (float *)malloc((size_t)span_y * sizeof(float));
    if (!ex || !ey) return;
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
            n_touch++;
            if (dep > row_d[x]) {
                const float k = (prim_id != row_o[x]) ? 3.5f : 0.9f;
                n_atten++;
                bump(hist_atten, k * (dep - row_d[x]));
                w *= expf(-k * (dep - row_d[x]));
            }
            prgb = row_rgb + (size_t)x * 3u;
            if (dep < row_d[x] && prim_id != row_o[x] && row_o[x] >= 0 &&
                row_d[x] - dep > 0.5f * row_s[x]) {
                const float f = expf(-3.5f * (row_d[x] - dep));
                n_clear++;
                bump(hist_clear, 3.5f * (row_d[x] - dep));
                prgb[0] *= f; prgb[1] *= f; prgb[2] *= f;
                row_e[x] *= f;
            }
            prgb[0] += crgb[0] * w;
            prgb[1] += crgb[1] * w;
            prgb[2] += crgb[2] * w;
            row_e[x] += w;
            if (dep < row_d[x]) { row_d[x] = dep; row_o[x] = prim_id; row_s[x] = prim_size; }
        }
    }
    if (ex != stack_x) free(ex);
    if (ey != stack_y) free(ey);
}

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : "/tmp/splats4k.bin";
    FILE *f;
    int n, i;
    wash_splat *v;
    size_t npx = (size_t)FBW * FBH, k;
    int b;
    f = fopen(path, "rb");
    if (!f) return 1;
    if (fread(&n, sizeof(int), 1, f) != 1) return 1;
    v = malloc((size_t)n * sizeof(wash_splat));
    if (fread(v, sizeof(wash_splat), (size_t)n, f) != (size_t)n) return 1;
    fclose(f);
    rgb = calloc(npx * 3, sizeof(float));
    energy = calloc(npx, sizeof(float));
    depth_arr = malloc(npx * sizeof(float));
    owner = malloc(npx * sizeof(int));
    osize = calloc(npx, sizeof(float));
    for (k = 0; k < npx; k++) { depth_arr[k] = 1e30f; owner[k] = -1; }
    for (i = 0; i < n; i++) {
        const wash_splat *sp = &v[i];
        blob(sp->sx, sp->sy, sp->radius, sp->tint, sp->energy, sp->depth,
             sp->prim_id, sp->prim_size, 0, FBH - 1);
    }
    printf("touches %ld  attenuation expf %ld (%.1f%%)  clearing expf %ld (%.2f%%)\n",
           n_touch, n_atten, 100.0 * (double)n_atten / (double)n_touch,
           n_clear, 100.0 * (double)n_clear / (double)n_touch);
    printf("attenuation argument (k*d), 0.25-wide bins:\n  ");
    for (b = 0; b < NB; b++)
        printf("%.2f-%.2f:%.2f%%  ", b * 0.25, (b + 1) * 0.25,
               100.0 * (double)hist_atten[b] / (double)n_atten);
    printf("\nclearing argument (3.5*d), 0.25-wide bins:\n  ");
    for (b = 0; b < NB; b++)
        printf("%.2f-%.2f:%.2f%%  ", b * 0.25, (b + 1) * 0.25,
               100.0 * (double)hist_clear[b] / (double)n_clear);
    printf("\n");
    return 0;
}
