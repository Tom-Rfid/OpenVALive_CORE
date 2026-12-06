# 23 — Sound levels: six classes, one measure each

Every factory sound should sound about as loud as the others when it is played the way it is made to be played. One
measure does not fit them all: a pad, a bass note, a click and a riser are not judged the same way. The tools in
`tools/levels/` give each sound a **class**; each class has its measure and its rule. What gets set is still each
preset's `VOLUME` (`engine_va_presets.c`) and each kit's (`engine_drum.c`).

## The tools

| File | Job |
|---|---|
| `measure.c` | plays every sound in fixed scenes, offline, through the engine itself, and prints all its measures (one line a sound); `measure kits` for the kits |
| `common.py` | builds and runs `measure.c`, reads and writes a sound's or a kit's `VOLUME` |
| `classes.py` | each sound's class (`SOUND_CLASS`), plus a guess from the measures to cross-check the table |
| `class_sustained.py`, `class_percussive.py`, `class_impulsive.py`, `class_bass.py`, `class_texture.py`, `class_drums.py` | one class each: which measure, which offset, which checks; each runs alone and reports its class |
| `level_all.py` | the main script: calls the six, reports every sound, sets `VOLUME` (`--apply`) |
| `render_demo.c` | a listening file: each sound in a phrase that suits it, followed by a reference already tuned by ear |

Several scripts rather than one: each class keeps its logic and its explanations apart and can be run alone; the main
script only puts them together. All the measures come from one C program, in one pass.

```bash
python3 tools/levels/level_all.py                    # the report: nothing changed
python3 tools/levels/level_all.py --md report.md     # the same as a Markdown table
python3 tools/levels/class_bass.py                   # one class
python3 tools/levels/level_all.py --apply new        # set the sounds added (61 and on)
python3 tools/levels/level_all.py --apply "PAD,ARP"  # set these (tuned by ear before: listen again!)
python3 tools/levels/class_drums.py --apply 606,PSY  # the kits
cc ... -o build/levels_demo tools/levels/render_demo.c ...; build/levels_demo new.wav new
```

`tools/level_sounds.py`, the original method (one measure for all), stays to compare.

## The measures (measure.c)

All K-weighted (the ear's curve of ITU-R BS.1770), on the mono mix, in dB of full scale.

| Measure | How |
|---|---|
| `phrase` | the original method: C3 G3 C4 G4, velocity 100, 1 s each; each note by its loudest 100 ms; power average |
| `hold` | C3 then C4 held 4 s: the median of the 400 ms windows from 1.5 to 4 s (the level once the attack is over) |
| `chord` | A3 C4 E4 held together, the same median (a pad is played in chords) |
| `short` | the phrase in 25 ms windows (a short sound's crest) |
| `plain`, `low` | the phrase unweighted; the energy under 90 Hz against the whole |
| `speaker` | the phrase after a 130 Hz high-pass (the FM-1's speaker) |
| `gesture` | C4 held 4 s: the mean power of the windows within 20 dB of the loudest (the whole gesture) |
| `vel60`, `vel127`, `c2`, `c6` | the phrase played softly and hard; one note at each end of the keyboard |
| `dur_ms`, `attack_ms` | how long a note sounds, how long it takes to rise |

## The six classes

**T**, the reference: the median of the **sustained** sounds set before (their `hold`/`chord` measure). Each class sits
at an offset from T, in two versions: the **rule** (the theory, in the class's script) and the one **observed** on the
sounds already tuned by ear. Settings use the observed one (`--offsets observed`, the default): the present balance,
checked by ear, stays the reference.

| Class | Sounds | Measure | Rule | Observed | Also checked |
|---|---|---|---|---|---|
| `sustained` | pads, leads, drones, organs | `hold` and `chord` (−4.8 dB for 3 notes), averaged | T | T | velocity 60 / 127, C2 / C6 |
| `percussive` | plucks, stabs, acid lines | `phrase` | T + 1 dB | T + 1.6 dB | the same |
| `impulsive` | < 80 ms: clicks, zaps, drops | `phrase` | T | T + 1.4 dB | peak ≤ −6 dBFS; crest `short` − `phrase` |
| `bass` | basses, subs, booms | `phrase` | T | T + 2.5 dB | low end ≤ BASS's + 3 dB; the speaker |
| `texture` | risers, weather, noise | `gesture` | T − 3 dB | T − 3.1 dB | — |
| `drums` | the kits | a 4-bar pattern | the kits' median | — | peak ≤ 0 dBFS; hats / snare against the kick |

## What the comparison showed (1 Dec 2026)

The rules were tried on the 61 sounds set before (original method + ear), to see where they agree with the ear and
where they go wrong.

- **Sustained and texture: confirmed.** The −3 dB rule for textures lands 0.1 dB from what the ear chose.
- **Percussive: nearly confirmed** (+1 dB expected, +1.6 dB observed).
- **Impulsive: the first rule was wrong.** Measured on 25 ms with T − 2 dB, ZAP, BLIP and TRIBAL would have dropped 7
  to 10 dB: far too quiet. The ear sums loudness over 100 to 200 ms, so a 25 ms window overrates a short sound; the
  original 100 ms window was already close to the ear. The class keeps it, plus a −6 dBFS peak limit: only TRIBAL
  passes it (−3.4 dBFS), it would come down 2.6 dB.
- **Basses: the ear put them 2.5 dB higher** than K weighting says. K weighting turns the low end down, but a bass is
  also heard through its harmonics: the observed offset wins. RUMBLE carries 4 dB more low end than BASS (to check on
  a PA).
- **Pads in chords**: single notes put the new pads level with the old ones; in chords they came out 2 to 4 dB louder
  (more low end, voices adding up more). Hence the `chord` measure. Also found: a square whose pulse width moves off
  50 % carries a slowly swinging DC offset (inaudible, but it eats headroom); PWM PAD keeps a single square.

**With the classes, the sounds set before would move** 0.9 dB on average (sustained), 0.7 dB (percussive), 1.0 dB
(impulsive), 0.4 dB (bass), 1.7 dB (texture). They were **not** changed; those more than 2 dB off are to **listen
to**:

| Sound | Class | What the class would change | Probably why |
|---|---|---|---|
| SWEEP, PAD | sustained | +3.2 / +2.5 dB | their filter / phaser makes them louder at first than held |
| BLEEP | percussive | +3.4 dB | its VOLUME is already at the top (its oscillator was raised) |
| DUB CHORD | percussive | +3.0 dB | a short body thrown into a long echo: the echo is the sound |
| DOWNLIFTER | texture | +3.5 dB | it fades over 8 s: the gesture's mean finds it soft |
| SHAKER, CREAK | texture | −3.7 / −2.8 dB | more present than a background: listen in a loop |
| TRIBAL | impulsive | −2.6 dB | its peak (−3.4 dBFS) |

Kits: 606 sits 2 dB under the median because its kick already reaches 0 dBFS. LOFI's hats are 28 dB under its kick
(lost in a mix?).

## The sounds, sorted (families and classes)

`*`: added on 1 Dec 2026 (dev-sons), set by `level_all.py --apply new`.

| Family | Sounds (level class) |
|---|---|
| F1 ACID | ACID 303 (percussive), SQUELCH (percussive), ACID SQUARE (percussive), ACID DEEP (percussive), ACID SCREAM (percussive), ACID FOLD * (percussive), TALK (percussive) |
| F2 BASS | BASS (bass), SYNTH BASS * (bass), FAT MONO * (bass), SUB (bass), REESE (bass), PSY BASS (bass), FOREST BASS * (bass), DEEP SUB (bass), BOOM (bass), RUBBER (bass), WOBBLE (bass) |
| F3 DRUMS | DRUMS 808 (drums), DRUMS 909 (drums), DRUMS 606 * (drums), DRUMS TIGHT (drums), DRUMS PSY * (drums), DRUMS LOFI (drums), DRUMS IRON (drums) |
| F4 PERC | PLUCK (percussive), HARP * (percussive), BLEEP (percussive), GLASS * (percussive), MUSIC BOX * (percussive), CLICK (impulsive), METAL (percussive), PLATE (percussive), BLIP (impulsive), DROPS (impulsive), TRIBAL (impulsive) |
| F5 LEAD | LEAD (sustained), GOA LEAD (sustained), HOOVER (sustained), ARP (percussive), RAVE SAX (sustained), BRASS (sustained), BAGPIPE (sustained), INIT (sustained) |
| F6 KEYS | STAB (percussive), DEEP STAB (percussive), OB BRASS * (sustained), DUB CHORD (percussive), POLY (sustained), ORGAN (sustained), VINTAGE KEYS (percussive), LUTE (percussive) |
| F7 SOFT | PAD (sustained), PWM PAD * (sustained), STRINGS (sustained), DEEP PAD (sustained), LIVING PAD * (sustained), AIRPORT PAD * (sustained), STRINGS 70 (sustained), CHOIR (sustained), BREATH * (texture), SWEEP (sustained), FLUTE (sustained) |
| F8 FX | RISER (texture), DOWNLIFTER (texture), NOISE (texture), ZAP (impulsive), LASER (impulsive), DUB SIREN (sustained), SHAKER (texture), RAIN (texture), THUNDER (texture) |
| F9 DARK | DRONE (sustained), DUNGEON * (sustained), RUMBLE (bass), WIND (texture), HOLD (sustained), WHALE (sustained), CREAK (texture), GRUNGE (sustained), SCREECH (sustained) |

## Listening: the protocol

1. `build/levels_demo sounds.wav new` (or names): each sound in a phrase that suits it, then a reference tuned by ear
   playing the same phrase (BASS after a bass line, PAD after chords, PLUCK after an arpeggio).
2. Three listens, at one volume: headphones, the FM-1's speaker, then in a loop with drums and a bass.
3. A sound corrected by ear: change its `VOLUME` by hand and say why in the preset's comment (a new `--apply` only
   touches the sounds it is given).
