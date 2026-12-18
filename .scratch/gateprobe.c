#include <stdio.h>
#include <math.h>
float fb_exp_atten_poly(float x);
float fb_exp_atten(float x);
int main(void) {
    static const float gate[5] = {0.5f, 0.5001f, 0.75f, 1.0f, 2.5f};
    int i;
    for (i = 0; i < 5; i++) {
        const float x = gate[i];
        const float w = expf(-x);
        const float p = fb_exp_atten_poly(x);
        const float a = fb_exp_atten(x);
        printf("x=%.8f expf=%.9g poly=%.9g perr=%.3e atten=%.9g eq=%d\n",
               (double)x, (double)w, (double)p,
               (double)(fabsf(p - w) / w), (double)a, a == w);
    }
    return 0;
}
