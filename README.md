# smk37-dsp-lab

**[Türkçe](README.tr.md)**

Try sounds for the **M-VAVE SMK-37 Pro** on your computer before they reach the keyboard. The engine is
[YANKI](https://github.com/anilalperoner/yanki-smk37-pro)'s: a mono synth (saw / square, a detuned second
oscillator, an MS-20-style screaming low-pass, LFO, glide, filter envelope), a dirty space delay whose echoes bend
when you turn its time, and 16 machine effects. You write a **score**, a plain text file; the lab plays it through the
engine and writes a WAV.

```sh
make                                   # build/smk37-lab (Linux or macOS: a C compiler and make)
build/smk37-lab scores/00-start-here.txt
```

```
# a score
set cutoff 0.5
set dly_fb 0.7
play A2 100 0.3 0.1
ramp cutoff 0.9 1.5
note A2 120
wait 1.5
off
```

The language: [SCORES.md](SCORES.md).

## Hear it

Rendered from the scores in `scores/`, by this lab:

| | |
|---|---|
| [bass glide](docs/audio/01-bass-glide.mp3) | a bass line, the filter envelope on the accents |
| [filter scream](docs/audio/02-filter-scream.mp3) | the cutoff swept, then the peak until it oscillates |
| [space delay](docs/audio/03-space-delay.mp3) | the delay's time turned while the echoes ring |
| [machine room](docs/audio/05-machine-room.mp3) | hum, a ringing cabinet, glitches and a shepard climb, in A minor |

## Why

- **Faster than flashing.** A change, `make`, listen: seconds, not an install.
- **The same code.** `engine/` is YANKI's `app/dsp/`, unchanged, plain C with no platform calls, on fm1-base's maths
  (`vendor/fastmath.h`), built with `-ffp-contract=off` as that maths asks, so the computer computes what the
  keyboard computes.
- **Safe to break.** The lab stops on NaN and reports clipping, with the line of the score.
- **Cost before it ships.** `make cpu` prints what each effect costs against the voice. The keyboard is much slower
  than a computer, so read the ratios: something at twice the voice is heavy there too.

## Make

| | |
|---|---|
| `make` | the lab |
| `make demos` | every score in `scores/` to `build/wav/` |
| `make test` | the same, and fails on NaN or clipping (the CI runs it) |
| `make cpu` | each effect's cost against the voice |

## Your own sound

1. **A sound from the parameters:** copy `scores/00-start-here.txt`, change it, listen. When you like it, the
   values are the knob positions on YANKI.
2. **A new effect or a change to the engine:** edit `engine/fx.c` or `engine/yk.c`, add a score that shows it, run
   `make test` and `make cpu`. Keep it plain C (no `malloc`, no libm: `fastmath.h`; buffers in the pool
   `FX_POOL_CELLS`).
3. **To the keyboard:** copy the changed `engine/` files to YANKI's `app/dsp/` (or to your own firmware on
   [hello-smk37](https://github.com/anilalperoner/hello-smk37)), build, install
   ([smk37-switch](https://github.com/anilalperoner/smk37-switch)). The engine's RAM is fixed: a delay line of
   `YK_DLY_LEN` and the effects' `FX_POOL_CELLS` cells.

## Layout

| Path | What |
|---|---|
| `engine/yk.c`, `yk.h` | the voice and its space delay (YANKI 0.6) |
| `engine/fx.c`, `fx.h` | the 16 machine effects |
| `vendor/fastmath.h` | fm1-base's maths (Charles Vestal, MPL-2.0), at `c8e0599` |
| `lab/lab.c` | the score player |
| `tools/cpu.c` | the cost of each effect |
| `scores/` | the demos and the starting score |

## Credits and licence

By Anıl Öner ([aniloner.com](https://aniloner.com)). The filter after V. Zavalishin's *The Art of VA Filter Design*.
`vendor/fastmath.h` from [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal. MPL-2.0
([LICENSE](LICENSE)). Unofficial; not affiliated with M-VAVE.
