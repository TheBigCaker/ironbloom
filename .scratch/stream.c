/* STREAM-ish bandwidth probe: how fast can this VM move bytes at a given
 * working-set size? That is the ceiling the 4K fill is measured against. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec / 1e6;
}

int main(int argc, char **argv) {
    size_t mb = argc > 1 ? (size_t)atoi(argv[1]) : 232;
    int iters = argc > 2 ? atoi(argv[2]) : 10;
    size_t n = mb * 1024u * 1024u / sizeof(double);
    double *a = malloc(n * sizeof(double));
    double *b = malloc(n * sizeof(double));
    double *c = malloc(n * sizeof(double));
    size_t i;
    int it;
    double best = 1e30, t0, t1;
    if (!a || !b || !c) return 1;
    for (i = 0; i < n; i++) { a[i] = 1.0; b[i] = 2.0; c[i] = 0.0; }
    /* triad: c = a + scalar*b -> 24 bytes of traffic per element */
    for (it = 0; it < iters; it++) {
        t0 = now_ms();
        for (i = 0; i < n; i++) c[i] = a[i] + 3.0 * b[i];
        t1 = now_ms();
        if (t1 - t0 < best) best = t1 - t0;
    }
    /* read-only sum: 8 bytes per element */
    {
        double bestr = 1e30;
        volatile double sink = 0;
        for (it = 0; it < iters; it++) {
            double s = 0;
            t0 = now_ms();
            for (i = 0; i < n; i++) s += c[i];
            t1 = now_ms();
            sink = s;
            if (t1 - t0 < bestr) bestr = t1 - t0;
        }
        (void)sink;
        printf("read   %6zu MB: %8.2f ms  %6.2f GB/s\n", mb, bestr,
               (double)n * 8.0 / (bestr / 1e3) / 1e9);
    }
    printf("triad  %6zu MB: %8.2f ms  %6.2f GB/s (24 B/elem)\n", mb, best,
           (double)n * 24.0 / (best / 1e3) / 1e9);
    free(a); free(b); free(c);
    return 0;
}
