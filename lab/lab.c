/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Anıl Öner */
/* smk37-lab: plays a score (a text file) through the SMK-37 sound engine on the computer and writes a WAV.
 *   smk37-lab SCORE.txt [OUT.wav]          (OUT: the score's name with .wav, in the current folder)
 * The engine is the same C the keyboard runs (engine/), built with -ffp-contract=off, so the samples match.
 * The score language: see SCORES.md. */
#include <ctype.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "yk.h"
#include "fx.h"

static int16_t dly[YK_DLY_LEN], pool[FX_POOL_CELLS];
static yk_params_t P;
static struct { int on; float amount, extreme; } slot[FX_SLOTS];

/* -------------------------------------------------------------------------------- WAV --- */
static FILE *wav;
static uint32_t frames, clipped;
static double sum2, cpu_s;
static float peak;

static void put32(uint8_t *p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }

static void wav_close(void)
{
    uint8_t h[44];
    memcpy(h, "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x01\0\x44\xAC\0\0\x88\x58\x01\0\x02\0\x10\0data", 40);
    put32(h + 4, 36 + frames * 2);
    put32(h + 40, frames * 2);
    fseek(wav, 0, SEEK_SET);
    fwrite(h, 1, 44, wav);
    fclose(wav);
}

/* -------------------------------------------------------------------------- parameters --- */
typedef struct { const char *name; size_t off; char kind; } param_t;   /* f: float, b: uint8 */
#define PF(n) {#n, offsetof(yk_params_t, n), 'f'}
#define PB(n) {#n, offsetof(yk_params_t, n), 'b'}
static const param_t PARAMS[] = {
    PF(tune), PF(lfo_rate), PF(lfo_amt), PF(cutoff), PF(peak), PF(dly_time), PF(dly_fb), PF(dly_level),
    PF(glide), PF(env), PF(detune), PF(bend), PB(wave), PB(lfo_wave), PB(lfo_to), PB(throw_on), PB(freeze),
    PB(fb_max), PF(time_mul), PF(flt_throw), PF(peak_add), PF(oct), PB(lfo_sync), PB(dry_kill), PF(dly_samples),
    PF(lfo_hz),
};
#define NPARAMS (sizeof PARAMS / sizeof PARAMS[0])
static const char *const WORDS[][2] = {   /* names for the small numbers */
    {"saw", "0"}, {"sqr", "1"}, {"square", "1"}, {"both", "2"}, {"tri", "0"}, {"pitch", "0"}, {"filter", "1"},
    {"on", "1"}, {"off", "0"}, {"throw", "throw_on"},
};

static const param_t *param(const char *name)
{
    size_t i;
    for (i = 0; i < sizeof WORDS / sizeof WORDS[0]; i++)
        if (!strcmp(name, WORDS[i][0]) && !isdigit((unsigned char)WORDS[i][1][0]))
            name = WORDS[i][1];
    for (i = 0; i < NPARAMS; i++)
        if (!strcmp(PARAMS[i].name, name))
            return &PARAMS[i];
    return NULL;
}

static float pget(const param_t *p)
{
    char *a = (char *)&P + p->off;
    return p->kind == 'f' ? *(float *)a : (float)*(uint8_t *)a;
}

static void pset(const param_t *p, float v)
{
    char *a = (char *)&P + p->off;
    if (p->kind == 'f')
        *(float *)a = v;
    else
        *(uint8_t *)a = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v + 0.5f);
}

static int value(const char *s, float *v)  /* a number, or a word for one */
{
    char *e;
    size_t i;
    for (i = 0; i < sizeof WORDS / sizeof WORDS[0]; i++)
        if (!strcmp(s, WORDS[i][0]) && isdigit((unsigned char)WORDS[i][1][0]))
            s = WORDS[i][1];
    *v = strtof(s, &e);
    return e != s && *e == 0;
}

/* ramps: a parameter moving to a value over the next seconds of rendering */
#define NRAMPS 32
static struct { const param_t *p; float from, to; uint32_t len, at; } ramps[NRAMPS];

static void defaults(void)
{
    memset(&P, 0, sizeof P);
    P.lfo_rate = 0.45f;
    P.cutoff = 0.55f;
    P.peak = 0.35f;
    P.dly_time = 0.45f;
    P.dly_fb = 0.45f;
    P.dly_level = 0.4f;
    P.env = 0.45f;
    P.time_mul = 1.0f;
}

/* ------------------------------------------------------------------------------ render --- */
static void render(float seconds)
{
    uint32_t n = (uint32_t)(seconds * YK_FS + 0.5f), i;
    float b[128];
    int16_t o[128];
    while (n) {
        uint32_t m = n > 128 ? 128 : n;
        int s;
        clock_t t0;
        for (i = 0; i < NRAMPS; i++)
            if (ramps[i].p) {
                ramps[i].at += m;
                if (ramps[i].at >= ramps[i].len) {
                    pset(ramps[i].p, ramps[i].to);
                    ramps[i].p = NULL;
                } else {
                    pset(ramps[i].p, ramps[i].from + (ramps[i].to - ramps[i].from) * ramps[i].at / ramps[i].len);
                }
            }
        for (s = 0; s < FX_SLOTS; s++)
            fx_set(s, slot[s].on, slot[s].amount, slot[s].extreme);
        t0 = clock();
        yk_set(&P);
        yk_render(b, m);
        fx_render(b, m);
        cpu_s += (double)(clock() - t0) / CLOCKS_PER_SEC;
        for (i = 0; i < m; i++) {
            float x = b[i];
            if (!isfinite(x)) {
                fprintf(stderr, "smk37-lab: the engine gave NaN or infinity at %.3f s\n", (frames + i) / YK_FS);
                exit(3);
            }
            if (fabsf(x) > peak)
                peak = fabsf(x);
            sum2 += (double)x * x;
            if (fabsf(x) > 1.0f) {
                clipped++;
                x = x > 0 ? 1.0f : -1.0f;
            }
            o[i] = (int16_t)lrintf(x * 32767.0f);
        }
        fwrite(o, 2, m, wav);
        frames += m;
        n -= m;
    }
}

/* --------------------------------------------------------------------------- the score --- */
static int note_num(const char *s)        /* 45, A2, C#3, Eb1 */
{
    static const int SEMI[7] = {9, 11, 0, 2, 4, 5, 7};   /* A B C D E F G */
    char *e;
    long v = strtol(s, &e, 10);
    int n;
    if (e != s && *e == 0)
        return v >= 0 && v <= 127 ? (int)v : -1;
    if (toupper((unsigned char)s[0]) < 'A' || toupper((unsigned char)s[0]) > 'G')
        return -1;
    n = SEMI[toupper((unsigned char)s[0]) - 'A'];
    s++;
    if (*s == '#')
        n++, s++;
    else if (*s == 'b')
        n--, s++;
    v = strtol(s, &e, 10);
    if (e == s || *e)
        return -1;
    n += 12 * ((int)v + 1);               /* C4 = 60 */
    return n >= 0 && n <= 127 ? n : -1;
}

static int fx_num(const char *s)
{
    int i, j;
    for (i = 0; i < FX_N; i++) {
        for (j = 0; s[j] && FX_SHORT[i][j] && toupper((unsigned char)s[j]) == FX_SHORT[i][j]; j++) {}
        if (!s[j] && !FX_SHORT[i][j])
            return i;
    }
    return -1;
}

static const struct { const char *name; uint16_t mask; } SCALES[] = {
    {"all", 0xFFF}, {"major", 0xAB5}, {"minor", 0x5AD}, {"harmonic", 0x9AD}, {"phrygian", 0x5AB},
    {"dorian", 0x6AD}, {"pentatonic", 0x4A9}, {"blues", 0x4E9},
};

static int line_no;
static const char *score_name;

static void fail(const char *what) __attribute__((noreturn));
static void fail(const char *what)
{
    fprintf(stderr, "%s:%d: %s\n", score_name, line_no, what);
    exit(2);
}

static int held_note = -1;

static void command(int argc, char **v)
{
    float x = 0;
    int n;
    if (!strcmp(v[0], "set") && argc == 3) {
        const param_t *p = param(v[1]);
        if (!p)
            fail("unknown parameter (see SCORES.md)");
        if (!value(v[2], &x))
            fail("not a number");
        pset(p, x);
    } else if (!strcmp(v[0], "ramp") && argc == 4) {
        const param_t *p = param(v[1]);
        float sec = 0;
        int i;
        if (!p || !value(v[2], &x) || !value(v[3], &sec) || sec <= 0)
            fail("ramp NAME TO SECONDS");
        for (i = 0; i < NRAMPS && ramps[i].p && ramps[i].p != p; i++) {}
        if (i == NRAMPS)
            fail("too many ramps at once");
        ramps[i].p = p;
        ramps[i].from = pget(p);
        ramps[i].to = x;
        ramps[i].len = (uint32_t)(sec * YK_FS);
        ramps[i].at = 0;
    } else if (!strcmp(v[0], "note") && (argc == 2 || argc == 3)) {
        n = note_num(v[1]);
        if (n < 0)
            fail("a note: 0..127 or a name like A2, C#3");
        x = argc == 3 ? strtof(v[2], NULL) : 100;
        yk_note_on(n, (int)x);
        fx_note(n, (int)x);
        held_note = n;
    } else if (!strcmp(v[0], "off") && argc == 1) {
        yk_note_off();
        held_note = -1;
    } else if (!strcmp(v[0], "wait") && argc == 2) {
        if (!value(v[1], &x) || x < 0)
            fail("wait SECONDS");
        render(x);
    } else if (!strcmp(v[0], "play") && argc >= 4 && argc <= 5) {   /* play NOTE VEL SECONDS [GAP] */
        float len = 0, gap = 0;
        n = note_num(v[1]);
        if (n < 0 || !value(v[2], &x) || !value(v[3], &len) || (argc == 5 && !value(v[4], &gap)))
            fail("play NOTE VEL SECONDS [GAP]");
        yk_note_on(n, (int)x);
        fx_note(n, (int)x);
        render(len);
        yk_note_off();
        render(gap);
    } else if (!strcmp(v[0], "fx") && argc >= 4 && argc <= 6) {     /* fx SLOT EFFECT on|off AMOUNT [EXTREME] */
        int s = atoi(v[1]) - 1, f = !strcmp(v[2], "none") ? FX_NONE : fx_num(v[2]);
        if (s < 0 || s >= FX_SLOTS || f < 0)
            fail("fx SLOT(1..16) EFFECT on|off [AMOUNT] [EXTREME]; EFFECT: hum whine brown fan emi drift packet "
                 "underrun ghost glitch reson doppler bitrot markov mimic shepard, or none");
        fx_slot(s, f);
        slot[s].on = !strcmp(v[3], "on");
        if (argc >= 5)
            slot[s].amount = strtof(v[4], NULL);
        slot[s].extreme = argc == 6 ? strtof(v[5], NULL) : 0;
    } else if (!strcmp(v[0], "tempo") && (argc == 2 || argc == 3)) {   /* tempo BPM [GRID beats] */
        fx_tempo(strtof(v[1], NULL), argc == 3 ? strtof(v[2], NULL) : 0.25f);
    } else if (!strcmp(v[0], "key") && argc == 3) {                  /* key ROOT SCALE */
        char root[8];
        int r, i;
        snprintf(root, sizeof root, "%.3s0", v[1]);
        r = note_num(root);
        if (r < 0)
            fail("key ROOT(C..B) SCALE");
        for (i = 0; i < (int)(sizeof SCALES / sizeof SCALES[0]) && strcmp(SCALES[i].name, v[2]); i++) {}
        if (i == (int)(sizeof SCALES / sizeof SCALES[0]))
            fail("scales: all major minor harmonic phrygian dorian pentatonic blues");
        fx_key(r % 12, SCALES[i].mask);
    } else if (!strcmp(v[0], "reset") && argc == 1) {
        defaults();
        memset(ramps, 0, sizeof ramps);
    } else {
        fail("unknown command (set ramp note off wait play fx tempo key reset)");
    }
}

int main(int argc, char **argv)
{
    char line[512], out[512];
    FILE *f;
    const char *b;
    double secs;
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "usage: smk37-lab SCORE.txt [OUT.wav]\n");
        return 2;
    }
    score_name = argv[1];
    f = fopen(argv[1], "r");
    if (!f) {
        perror(argv[1]);
        return 2;
    }
    if (argc == 3) {
        snprintf(out, sizeof out, "%s", argv[2]);
    } else {
        char *dot;
        b = strrchr(argv[1], '/');
        snprintf(out, sizeof out, "%s", b ? b + 1 : argv[1]);
        dot = strrchr(out, '.');
        if (dot)
            *dot = 0;
        strncat(out, ".wav", sizeof out - strlen(out) - 1);
    }
    wav = fopen(out, "wb");
    if (!wav) {
        perror(out);
        return 2;
    }
    fwrite((uint8_t[44]){0}, 1, 44, wav);
    defaults();
    yk_init(dly);
    fx_init(pool);
    fx_attach_delay(dly, YK_DLY_LEN);
    for (int s = 0; s < FX_SLOTS; s++)
        fx_slot(s, FX_NONE);
    fx_tempo(120.0f, 0.25f);
    fx_key(0, 0xFFF);
    while (fgets(line, sizeof line, f)) {
        char *v[8], *t;
        int n = 0;
        line_no++;
        for (t = line; *t; t++)          /* a comment: # at the start or after a space (C#3 is a note) */
            if (*t == '#' && (t == line || t[-1] == ' ' || t[-1] == '\t')) {
                *t = 0;
                break;
            }
        for (t = strtok(line, " \t\r\n"); t && n < 8; t = strtok(NULL, " \t\r\n"))
            v[n++] = t;
        if (n)
            command(n, v);
    }
    fclose(f);
    if (held_note >= 0)
        yk_note_off();
    wav_close();
    secs = frames / YK_FS;
    printf("%s  %.2f s  peak %.2f (%.1f dBFS)  rms %.1f dBFS  %u clipped  engine %.0f ns/sample on this computer\n",
           out, secs, peak, 20 * log10f(peak > 1e-9f ? peak : 1e-9f),
           10 * log10(frames ? sum2 / frames + 1e-18 : 1e-18), clipped, frames ? cpu_s / frames * 1e9 : 0.0);
    return clipped ? 4 : 0;
}
