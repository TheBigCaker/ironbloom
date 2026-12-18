/* probe: which of the still-open defects did the newest upstream fix? */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef PROBE_Clock
#include <time.h>
#endif

#ifdef PROBE_SScanf
int main(void) {
    float f = -1.0f; int i = -1; char w[16];
    int rc = sscanf("12.5 7 word", "%f %d %s", &f, &i, w);
    printf("sscanf rc=%d f=%.1f i=%d w=%s\n", rc, (double)f, i, w);
    return 0;
}
#endif

#ifdef PROBE_Threads
#include <pthread.h>
static void *worker(void *arg) { *(int *)arg = 42; return NULL; }
int main(void) {
    pthread_t t; int v = 0;
    if (pthread_create(&t, NULL, worker, &v) != 0) { printf("create failed\n"); return 1; }
    pthread_join(t, NULL);
    printf("thread value %d\n", v);
    return 0;
}
#endif

#ifdef PROBE_If0
#if 0
#include <this_header_does_not_exist.h>
#endif
int main(void) { printf("if0 ok\n"); return 0; }
#endif

#ifdef PROBE_Inf
static float big = 1e40f;
int main(void) {
    float f = 1e40;
    double d = 1e400;
    printf("big %f f %f d %f\n", (double)big, (double)f, d);
    return 0;
}
#endif

#ifdef PROBE_Clock
int main(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) { printf("clock failed\n"); return 1; }
    printf("clock ok %ld\n", (long)ts.tv_sec);
    return 0;
}
#endif
