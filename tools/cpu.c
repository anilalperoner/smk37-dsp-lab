/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Anıl Öner */
/* What each machine effect costs, against the voice alone, on this computer. The keyboard is far slower than a
 * computer, so read the ratios, not the nanoseconds: an effect at 2x the voice is heavy there too. */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "yk.h"
#include "fx.h"

static int16_t pool[FX_POOL_CELLS], dly[YK_DLY_LEN];

static double ns_per_sample(int only)    /* -1: the voice alone; 0..15: that effect on */
{
    float b[128];
    yk_params_t P;
    long n = 0;
    int s, k;
    clock_t t0;
    memset(&P, 0, sizeof P);
    P.cutoff = .6f; P.peak = .4f; P.dly_time = .4f; P.dly_fb = .35f; P.dly_level = .25f; P.time_mul = 1; P.env = .4f;
    yk_init(dly);
    fx_init(pool);
    fx_attach_delay(dly, YK_DLY_LEN);
    fx_tempo(120.0f, 0.25f);
    for (s = 0; s < FX_SLOTS; s++) {
        fx_slot(s, s);
        fx_set(s, s == only, 0.6f, 0);
    }
    yk_set(&P);
    yk_note_on(45, 100);
    t0 = clock();
    for (k = 0; k < 20000; k++) {
        yk_render(b, 128);
        fx_render(b, 128);
        n += 128;
    }
    return (double)(clock() - t0) / CLOCKS_PER_SEC / n * 1e9;
}

int main(void)
{
    double voice = ns_per_sample(-1);
    int f;
    printf("%-10s %8.0f ns/sample  1.00x\n", "voice", voice);
    for (f = 0; f < FX_N; f++) {
        double t = ns_per_sample(f) - voice;
        printf("%-10s %8.0f ns/sample  %.2fx the voice\n", FX_SHORT[f], t < 0 ? 0 : t, t < 0 ? 0 : t / voice);
    }
    return 0;
}
