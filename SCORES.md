# The score language

**[Türkçe](SCORES.tr.md)** · [README](README.md)

A score is a text file, one command a line. A `#` at the start of a line or after a space starts a comment
(`C#3` is a note, not a comment). Time passes only in `wait` and `play`; every other command takes no time.

## Commands

| Command | Does |
|---|---|
| `set NAME VALUE` | set a parameter (below) |
| `ramp NAME TO SECONDS` | move a parameter from where it is to `TO` over the next `SECONDS` of rendering (like turning a knob) |
| `note NOTE [VEL]` | a note on (velocity 1..127, default 100); a note already held: legato, as on the keyboard |
| `off` | the gate closes |
| `wait SECONDS` | render that long |
| `play NOTE VEL SECONDS [GAP]` | `note`, `wait SECONDS`, `off`, `wait GAP` |
| `fx SLOT EFFECT on\|off [AMOUNT] [EXTREME]` | put a machine effect in slot 1..16; amount 0..1 (its knob), extreme 0..1 (its lower pad held: the effect at its edge) |
| `tempo BPM [GRID]` | the tempo the tempo effects lock to; grid in beats (0.25: sixteenths) |
| `key ROOT SCALE` | the key the pitched effects keep to: root `C` … `B` (`C#`, `Eb` …), scale `all major minor harmonic phrygian dorian pentatonic blues` |
| `reset` | the voice's parameters back to the defaults |

Notes: a MIDI number (`45`) or a name (`A2`, `C#3`, `Eb1`; `C4` = 60).

The effects run in slot order after the voice: the chain is voice → slot 1 → slot 2 … → slot 16. One effect can be
in one slot only.

## Parameters

Each 0..1 unless said. The engine smooths them, so a jump does not click.

| Name | | Default |
|---|---|---|
| `wave` | `saw`, `sqr`, `both` | saw |
| `detune` | the second oscillator above the first: a slow beat … an octave | 0 |
| `tune` | semitones | 0 |
| `oct` | octaves added | 0 |
| `bend` | semitones | 0 |
| `glide` | portamento time | 0 |
| `cutoff` | the 2-pole low-pass | 0.55 |
| `peak` | resonance; near 1 it oscillates on its own | 0.35 |
| `env` | how far the filter envelope opens it (velocity opens it further) | 0.45 |
| `flt_throw` | octaves added to the cutoff (− down, + up) | 0 |
| `peak_add` | added to the peak | 0 |
| `lfo_rate` | 0.05 … 40 Hz | 0.45 |
| `lfo_amt` | | 0 |
| `lfo_wave` | `tri`, `sqr` | tri |
| `lfo_to` | `pitch`, `filter` | pitch |
| `lfo_sync` | `on`: a new note restarts the LFO | off |
| `lfo_hz` | the LFO's rate in Hz instead of `lfo_rate` (0: the knob) | 0 |
| `dly_time` | the space delay's time (it glides: a turn bends the echoes) | 0.45 |
| `dly_fb` | feedback; 1 sings on its own | 0.45 |
| `dly_level` | | 0.4 |
| `dly_samples` | the delay time in samples instead of `dly_time` (0: the knob) | 0 |
| `time_mul` | 0.5 / 1 / 2: the delay time halved or doubled (it glides there) | 1 |
| `throw` | `on`: everything into the delay at full | off |
| `freeze` | `on`: the delay loops what it holds | off |
| `fb_max` | `on`: feedback past the edge | off |
| `dry_kill` | `on`: only the delay is heard | off |

## Effects

| Name | | Its knob |
|---|---|---|
| `hum` | ground hum | level |
| `whine` | coil whine | load |
| `brown` | brownout: the supply sags | sags |
| `fan` | fan shear | rpm |
| `emi` | EMI bleed, woken by notes | bursts |
| `drift` | clock drift | wander |
| `packet` | packet loss | loss |
| `underrun` | buffer underrun: rolls halving to a buzz | hiccups |
| `ghost` | vocoder ghost: a machine trying to speak | babble |
| `glitch` | glitch scheduler | chaos |
| `reson` | resonator room: the cabinet rings in key | cabinet |
| `doppler` | doppler pass | passes |
| `bitrot` | bit rot in the delay's memory | rot |
| `markov` | markov echo | echoes |
| `mimic` | mimic | mutation |
| `shepard` | shepard echoes climbing | climb |

## What it prints

```
build/wav/03-space-delay.wav  7.44 s  peak 0.72 (-2.8 dBFS)  rms -15.7 dBFS  0 clipped  engine 267 ns/sample on this computer
```

Exit code 0; 2 a mistake in the score (with its line), 3 the engine gave NaN, 4 the output clipped (above 0 dBFS).
