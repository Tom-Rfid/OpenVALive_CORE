# Changelog

# v0.4.7 — 20 December 2026 (with OpenVALive FM-1 and SMK-37 0.3.7; 0.3.5 and 0.3.6 were previews only)

- BEAT GRID remade: the kit in 6 rows of families (KICK, SNARE, HATS, TOMS, CYMBALS, PERC; in a row each instrument its
  colour and height, K3 picks it), every row on the screen; a cursor: SELECT the step, PRESET the row, EDIT a hit;
  K1 cuts a step in 1-4 hits (x2 32nds, x3 a triplet, x4 64ths: the note's ratchet), K2 its velocity; SEL clears the
  row on the bar; the bars (1-12) shown at the bottom. Live Core: NOTE_EDIT_STEP_RATCHET, NOTE_EDIT_STEP_VEL.
- Every instrument (BEAT GRID) and octave (NOTE GRID) its own lane in its row, the cursor on any (PRESET goes lane by
  lane), every lane the same height; short row names, wider steps; the title shows the cursor's beat.step; EDIT held +
  SELECT moves a hit; ALGO puts the cursor's hit in (right) / out (left); the keys: by default a key goes on the
  cursor's step in its own lane (again: out), FX then AUTO (a key writes and the cursor moves on; EDIT a rest), then 16
  KEYS (the white keys the lane's steps, as a TR). A light line between the families; a softer hit drawn dimmer; the
  title's framed boxes: the bar, the cursor's beat.step, its hit's velocity and cut. NOTE GRID: K3 moves its three
  octaves (the SMK-37's keys reach further).
- NOTE GRID (STEP REC on a synth track, FX): the same grid, a row a note, three octaves in lanes and colours, chords.
- The electro sound families back in their order (ACID, BASS, DRUMS, PERC, LEAD, KEYS, SOFT, FX, DARK): only the kids'
  were to change.

- MOVE, a knob page (FX + white key 8, after EQ; synth lines and A, each its own, FX held: all): TREMOLO, GATE, PSY
  SWEEP, PHASER, FLANGER on the tempo (RATE 1/2 .. 1/32, DEPTH, MIX; 0: off, no CPU). Four VA parameters at the end
  (66); a scene keeps the first 62 (MOVE stays as it is); MAP CONTROL "OLM5" (OLM3 / OLM4 maps take MOVE after EQ).
- HOME: FADE IN (4 bars), FADE OUT (8 bars, then STOP), RISER 4 / 8 bars (noise up to the bar line, cut on the "1").
- After a firmware update, the tracks take their sounds as the new firmware has them (they kept the old firmware's
  until a sound was chosen); the loops and scenes stay. The live set keeps the build's mark (the header's reserved
  word): a set saved by another build, or before the mark, reloads the sounds once.
- The loops (LOOP 1 BAR .. 1/32) repeat the slice just heard, not the one starting (what is ahead is not known yet).
- A VOL: LEVEL blinks on the page that shows it while the levels move; "LEVELS EVEN" when there is nothing to do (it
  evens the LEVEL knobs, not the sounds' loudness).
- OPTION CONTROL: a MOD WHEEL CAL row for a target that asks (APP_WHEEL_CAL: the SMK-37).
- The keys' names under SEQ: LOOP spelt across the loop lengths (L 1, O 2, O 4, P 8, 16).
- The mod wheel at rest says "MOD FILTER 0%" (its mode stays shown), not "OFF".
- LOOP EDIT's screen: the note names on the left of the roll (a light band on the black keys' rows), the knobs named
  under their values (K1 POS, K2 LEN, K3 VEL, K4 NOTE as C4), two lines of what the buttons do.
- LOOP EDIT: FX goes through NOTE (by the 16th), FINE (by the 32nd), BAR (COPY a bar onto the next, QUANTIZE the loop);
  ENV / LFO undo / redo inside; SEL held: mutes, MO, another track's loop (SEL tapped: out); PLAY from stop: this loop
  and the tracks SEL added; the mutes back on leaving; the lit buttons act, the unlit ones leave.
- The mod wheel (SMK-37) does DRIVE by default (MORPH did nothing without two scenes; older maps on MORPH move to it), on
  A too; its title says "MOD DRIVE 40%". The pitch wheel bends A too (it bent only the tracks); its title says
  "PITCH +1.5" (semitones).
- A plays the drum kits too (a line like the tracks, without recording): its own drum engine; BOING DRUM, TAIKO and
  POP DRUM in the electro firmware too (the DRUMS family: the kits, TALKING DRUM and the three).
- LOOP EDIT opened by SEL + the 3rd black key stays open when SEL is let go (it left at once).
- Saved user sounds of any older size are kept (the new parameters at INIT's); a live set too full for the flash leaves
  all its motion lanes out (was: all but the first).
- FX held on A: T1..T4 follow A's knob; FX held on a LEVEL (LIVE K4 or DIST K4): every line, A included, to the same
  level in 5 steps; FX held on DIST: every synth track and A.
- DIST K4 is the line's LEVEL (the same as LIVE K4); the sound's VOLUME stays in SOUND EDIT.
- Knob steps on round values: 5 % (drive, crush, env, FX, mood, morph, swing, pump, effects), 2 % (levels, cutoff,
  reso, pan), TEMPO 1 BPM, EQ 1 dB; the SMK-37's MASTER 1 % a step.
- Knob pages: DIST after USER (SOUND MOOD LIVE SETUP USER DIST EQ); MAP CONTROL "OLM4" (an OLM3 map in the default order
  takes the new one).
- FM-1 (`APP_OUT_LIMITER`, `APP_SPEAKER`): LIMITER (OFF / 0 / +3 / +6 / +9 dB, MASTER red while it limits) and SPEAKER
  BASS (OFF / LOW / MID / HIGH: a 130 Hz low cut without the jack, with virtual bass) in OPTION CONTROL; settings "OLSK"
  (OLSJ migrates).
- The battery: a bar under the header's line, from the middle out, between MASTER's "100%" and as far left; green,
  orange, red, blinking under 10 %; plugged in, pale yellow dashes run out in 3 s. BPM, MASTER and CPU stay in sight
  over the title messages.
- Kids sound families in a new order: SOFT, BASS, DRUMS,
  BAND, ANIMALS, MAGIC, NOEL, TOYS, CARTOON.

# v0.4.4 — 12 December 2026 (with OpenVALive FM-1 and SMK-37 0.3.4)

- Kids: three cartoon drums to play on the keyboard (A), BOING DRUM (a cartoon spring), TAIKO (a manga "don") and
  POP DRUM (a toy "pon"), with TALKING DRUM, in DRUMS: the family was all kits, which A leaves out, so the keyboard
  skipped it (the normal firmware: left out).

# v0.4.3 — 12 December 2026 (with OpenVALive FM-1 and SMK-37 0.3.3)

- The sound lab sends its dev sounds to the SMK-37's emulator too (FM-1, FM-1 Kids, SMK-37, SMK-37 Kids).
- Kids: PIANO, a plain piano for the children who play the real one, and FM PIANO, an 80s FM electric piano (SOFT;
  left out of the normal firmware); LEAD in BAND.
- The automatic save that fails (the flash refusing) waits twice as long each time, up to 4 minutes: "SAVE FAILED" no
  longer every 15 s on a keyboard left alone.

# v0.4.2 — 11 December 2026 (with OpenVALive FM-1 and SMK-37 0.3.2)

- Drums, every key of every kit checked: the four toms tuned up (80 / 105 / 150 / 210 Hz from 64..185, a boom on a
  small speaker), with a stick on the skin and the skin's second mode, brought down to the snare's level and shorter;
  the second snare (E, GM 40) its own sound, higher, drier and snappier than the first (D); PIGGY's and LOFI's hats
  heard again through their dark filter.
- The kicks no longer saturate: a rounder body (its tanh 1 + 1.8 x click, from 3.5) at a lower level (x1.15, from
  1.54), and the punch kept with a faster pitch drop and a louder click.

# v0.4.1 — 11 December 2026 (with OpenVALive FM-1 and SMK-37 0.3.1)

- **Sound lab** (`tools/sound_lab`, online at https://tom-rfid.github.io/OpenVALive_CORE/lab/): the firmware's engines in WebAssembly in one page that opens
  without a server. A sound loops while every parameter turns, with real units, the filter and envelope curves, a live
  spectrum, a peak / RMS meter, an A/B with the original, the keyboard's reverb, and the sound written as a C table for
  `engine_va_presets.c`. Candidates: AQUA BASS v2 (wetter, still dynamic), ACID BASS. Docs 24 and 25 (EN, FR).
- **Dev sounds** (`OLS_DEV_SOUNDS`, the lab and the browser emulator only, never in a firmware): factory sounds changed
  without a new firmware, laid over a sound or a kit as it loads (`engine_va_dev_set`, `engine_drum_dev_set`,
  `app/src/dev_sounds.c`); the FM-1 emulator takes them from the lab. Test: `tests/dev_sounds_test.c`.

- Ten new synth sounds: PSY PLUCK, ACID 303 DIST, ROLLING BASS (ACID), TALKING DRUM (DRUMS), SUPERSAW (LEAD), SHIMMER PAD,
  TAPE PAD, AAH PAD (SOFT), PSY FX (FX), SPACE DRONE (DARK), levelled by class. FLUTE moves to LEAD, BREATH to FX, SWEEP
  to DARK (11 a family at most). TRIBAL: a round, fat hand drum that keeps its attack.
- Drums: the kick rounded into a tanh as hard as its click (harmonics: punch, heard on a small speaker), a louder 6 ms
  click; snare +4 dB, clap +3 dB, hats +6 dB, rim (they sat 6 to 15 dB under the kick); brighter hats get more noise
  (sizzle). The kits retuned apart: 808 long round boom, 909 punchy and noisy, TIGHT short and dry, 606 small and
  bright, PSY the hardest kick, driven. Kit volumes levelled (tools/levels --kits).

- Kids sounds that were a click (TRIBAL, OINK, BUBBLES, BIRD, DUCK, XYLO, HANDCLAP, ZIP, SPLASH) or cut short (TOY PIANO,
  MEOW, FROG, BOING, SPARKLE, JINGLE): their envelope times were read as if linear; the engine's run 1 ms .. 8 s,
  exponentially (0.3 = 15 ms). Retimed to their real lengths (0.15 .. 0.9 s), the release as long as the decay (a
  tap no longer cuts them). A test: every one-shot sound still sounds 150 ms after a 100 ms tap.

- **STEP REC** (`app/src/step_rec.c`): REC at STOP on a track. Synth tracks: a note or a chord a step (a window of a
  1/16 at the tempo with the metronome, else 70 ms; a key held from the step before joins only if held through it;
  brushes under 25 ms dropped), SEL a rest or a tie, EDIT a step back. Drum tracks: the BEAT GRID, 16 steps on the
  white keys. Live Core: `LIVE_NOTE_EDIT` gains `SET_LENGTH`, `STEP_CLEAR`, `STEP_ADD`, `STEP_TOGGLE`.
- HOME + white key 4: the metronome (the Live Core's, as SEL + REC).
- LOOP EDIT: PLAY from STOP plays the loop alone (the others held quiet); a red playhead.
- The header's battery, for a target that defines `APP_BATTERY()` (and `APP_BATTERY_READING()` for OPTION CONTROL).
- Settings OLSJ: `pad_ch` / `pad_note` (`APP_MIDI_PADS`), a channel and a note per MIDI pad of a target (the
  SMK-37's MIDI mode); OLSI read. A sound on an empty or muted track: at once, no check mark.
- A theme may set `OLS_PROFILE_WAVE`, the boot light's colours (kids: the KIDS letters').

# v0.4.0 — 7 December 2026 (with OpenVALive FM-1 and SMK-37 0.3.0)

In short: motion lanes (four a track), LOOP REC bar line to bar line, GRAB, PUNCH, a loop's "1" at the left of the
line, QUANT for slides, DELAY SYNC and a master reverb, the live set kept by itself, the FX / SEL / ARP / HOME
layers rearranged (FX: the knob pages at once; SEL: MUTE OTHERS, UNMUTE ON BAR / LOOP), Morph leaving the mutes
alone, themes (kids), SCALE LOCK, MAX VOLUME.

## 6 December 2026 — Morph leaves the mutes alone

- The Morph knob (and the mod wheel on MORPH) moved the sound between the two last scenes and brought back their
  mutes: every track muted, a turn of MORPH and they played again. Now it moves the sound only; a scene recall and
  XFADE's cross-fade still take the scene's mutes.

## 6 December 2026 — FX, SEL, ARP and HOME rearranged

- **FX** + white keys 1–7: the knob pages at once (SOUND, MOOD, LIVE, SETUP, USER, EQ or DRUM EQ, DIST), named in
  their colours on the screen keyboard; FX RESET on the 3rd black key ("FX RESET T1"), the wheel BEND / PAN on the 1st.
- **SEL**: MO (MUTE OTHERS) after the mutes; ROTATE < / >, REVERSE (from ARP); EUCLID 3..8 on white keys 11–16.
- **ARP**: MUTATE HUMANIZE FILL SIMPLIFY TRANSP -1 / +1 EXPAND CONTRACT CHANCE RATCHET OCTAVE - / + (keys 1–12).
- **HOME**: the quick settings on the right: CLOCK IN, CLOCK OUT, FULL MIDI (from SEL), DRUMS ORIGINAL / GM (from FX).
- A track unmuted while playing blinks fast (keys, screen keyboard, SMK-37 pads, its number and notes on the line)
  until it comes back.
- SEL + the 2nd black key: UNMUTE ON BAR / LOOP (LIVE_UNMUTE_LOOP): an unmute while playing waits for the next bar or
  for the start of the track's own loop (a loop of whole bars); kept with the settings.

## 5 December 2026 — DELAY SYNC, master reverb, unmutes on the bar

- **DELAY TIME: SYNC** (OPTION CONTROL, the default): the DELAY TIME knob picks a note length at the tempo (1/32 ..
  1/2, triplets and dotted), following it; FREE: seconds as before. VA: `engine_va_delay_sync`, VA_DELAY_SYNC_NAMES.
- **REVERB** (OFF, 15..100 %) and **REVERB SIZE** (ROOM / HALL) in OPTION CONTROL: a master reverb (Freeverb style:
  four combs on the mono sum, two all-passes a side, at half rate, ~7 KB of 16-bit lines); OFF costs nothing.
- **A track unmuted while playing comes back on the next bar** (its number blinks until then; again before it: it
  stays out; stopped: at once). Muting stays immediate.
- Settings: DELAY SYNC, REVERB and REVERB SIZE in the CLOCK byte's free bits.

## 4 December 2026 — motion lanes v2

- Four motion lanes a synth track: **ARP or REC held + K1..K4**, the loop playing, records that knob's lane, aimed
  where **MOTION K1..K4** (OPTION CONTROL) says (CUTOFF, RESO, DELAY, PW at first). It rides on the sound (50 % =
  none), no matrix slot taken. ARP / REC held show the four lanes on the knob bars; the track's line shows its first
  lane as its ground (cyan playing, violet stopped). ARP + MCL clears them.
- CREATIVE FORCE moves from ARP + K1 to OPTION CONTROL.
- Engine API: `motion_lane(dst, v)`. Projects version 3 (four lanes and their destinations; versions 1 and 2 load).

## 6 December 2026 — the live set kept by itself, clearer layer names

- The live set is saved by itself (as SAVE ALL): stopped, 3 s after the last change, at most every 15 s; what was
  made stopped is there at the next start. Not after a SAFE START (the set in the flash stays until SAVE ALL).
- GLO + an empty scene: "SCENE n EMPTY" in red, nothing done (it said taken).
- Key names: MUTE across SEL's keys 1–4 (M/1 U/2 T/3 E/4); GLO and SAVE: LOAD across keys 3–6 of the left eight,
  SAVE (yellow) across keys 3–6 of the right eight, the numbers 1–8 below. SAVE's title: "T1 SAVE SOUND" (the
  selected track, A on A). Let go to take it: an arrow up and a push button (was the button's name).

## 6 December 2026 — a loop's "1" at the left of the line

- A LOOP REC take or a GRAB started on a bar that isn't a multiple of its length (a 3-bar loop from bar 5, a 2-bar
  one from bar 4): its first bar is now the loop's start, at the left of the track line, as played (the notes at the
  left showed nowhere: the line followed the transport's bars). The live set keeps it (project version 4; 1 to 3
  load).

## 6 December 2026 — QUANT keeps slides and fast notes clean

- A slide across the keys (hits each less than 9 ticks apart) moves as one when a take is quantized: its rhythm as
  played. A hit never lands on or before the one before it (a fast double stays two notes); a note never lasts into
  the next one of its pitch. AUTO's rolls start at two hits.

## 5 December 2026 — perform loops divide again, let go at once; a muted track comes back with its loop

- A loop length while a loop runs (another LOOP key, SEQ + OCT): it divides the running loop, as a DJ loop: same
  start, the playhead going on in it. Let go: on the next 1/16 (no note cut), the music back where it is in time (a DJ "slip").
- LOOP REC / GRAB on a muted track: the track comes back.

## 4 December 2026 — the first loop sets the empty tracks

- A LOOP REC take or a GRAB: every empty track takes its length (the first loop sets them all, REC on them then
  records in that length); a track with notes keeps its own.

## 4 December 2026 — LOOP REC bar line to bar line, GRAB on EDIT held

- **EDIT tapped**: the take starts on the bar line nearest the press and ends on the bar line nearest EDIT again
  (half a bar either side; late in a bar, the bar is finished first). Any length 1..12 bars. The line shows its bars
  and the next guide, a multiple of the track's loop ("3/4 BARS" orange, "4 BARS" mint). The elastic take (crossings,
  play-back by itself) and FREE LOOP (EDIT tapped twice) are gone.
- **EDIT held 0.4 s: GRAB**, the phrase just played becomes the loop, from the bar line at its first note to the bar
  line nearest the press. New command `LIVE_LOOP_MARK` (EDIT pressed), `LIVE_CAPTURE` b = 2 (GRAB); `el_seq` /
  `el_done` say how a take ended.
- PUNCH: the old notes on the tick where it starts go too (one could be left after a whole loop).

## 4 December 2026 — PUNCH on REC held

- **REC held + keys** (any key, playing): PUNCH, the old loop quiet and replaced as the playhead passes, until REC is
  let go. REC + white key 1 (RESET) is gone: SEL's CLEAR TRACK does it.
- EDIT (GLOBE) is LOOP REC only: held, it no longer punches ("HOLD = PUNCH" gone); the old loop goes quiet when the
  take is armed (on release).

## 3 December 2026 — FREE LOOP (EDIT tapped twice), "HOLD = PUNCH"

- EDIT tapped twice within 0.4 s (no note between): FREE LOOP, measured by nothing, no crossing: from its first note
  to EDIT, to the nearest whole bar (1 to 12: 3, 5, 7 too); it becomes the track's length, the next take's reference.
  The line yellow, "FREE 3 BARS" on its right (`LIVE_CAPTURE_ARM` b = 2).
- EDIT held 0.4 s without a note: "HOLD = PUNCH / PLAY TO REPLACE" in orange (a punch, not a LOOP REC); let go
  without playing, nothing happens (it used to arm a LOOP REC).
## 3 December 2026 — branch dev-kids: themes (profiles/), the kids theme, SCALE LOCK

- **Themes**: a firmware per theme, chosen at build time (`OLS_PROFILE_<NAME>`, `profiles/select.h`); electro (the root
  `sounds.conf`) by default. A theme brings its sounds (own families, only the sounds it names are built), its boot
  picture and its settings at start. Forking guide 3c (EN / FR).
- **Kids** (`profiles/kids`): 20 new synth sounds made by the engine (SPARKLE, WAND, BUBBLES, RAINBOW, MEOW, BIRD, FROG,
  BEE, DUCK, TOY PIANO, XYLO, BOING, ACCORDION, TUBA, BOUNCE BASS, FALL, SLIDE, HONK, ZIP, SPLASH), 8 families, 54 sounds;
  the toy-block boot picture; MAX VOLUME 70 % and SCALE LOCK PENTA at start. Electro leaves the 20 out: its demo is
  bit-identical (`cmp`). Their levels set by the classes (`OLS_THEME=kids`); BIRD, XYLO, TOY PIANO, SPLASH still 1.5 to
  3 dB under: to hear.
- **SCALE LOCK** (OPTION CONTROL): OFF, MAJOR, MINOR, PENTA, PENTA MIN, BLUES from C; a synth line's key plays the
  scale's note at or below it. EDIT on SCALE LOCK or MAX VOLUME: the theme's value.
- Settings OLSI keep their theme (`theme`): another theme's start with this theme's sounds and limits.
- `tools/make_splash_picture.py`: a 240 × 240 picture -> a palette and runs, drawn by `app/src/splash.c` band by band.
  `tools/splash_preview.c` takes `-DOLS_PROFILE_KIDS`.
- Tests: each theme's sounds play and end; `sounds_conf.py --check` checks every theme.

## 3 December 2026 — OPTION CONTROL: MAX VOLUME (branch dev-sons)

- A ceiling for MASTER, 20..100 % by 5 (100 % by default: none): past it, MASTER turns up nothing; the header shows
  the level that comes out. Kept in OLSI (`max_vol`, 0 = none): older settings read as 100 %. Applied in `write_output` (one word the UI sets, the audio reads). For every device and
  every sound set. Tests: FM-1 simulator (`menus.txt`: 80 % → `master_cap` 3277).

## 3 December 2026 — branch dev-sons: sounds.conf, sound numbers fixed for good, settings OLSI (dev-sounds dropped)

- `sounds.conf` (from the dev-sounds branch, now on dev-sons with its 81 sounds): the sounds by name, family by
  family: PRESET's order, the families' order, `~` hidden at start, `-` left out of the firmware (its table not
  compiled), the sounds at start (T1–T4, A, the pads). `tools/sounds_conf.py` checks it (also: 11 sounds a family at
  most, the SOUNDS screen's squares) and writes `app/src/sound_conf.h` and `core/engines/va/va_built.h`; the tests
  check they match. A keyboard may bring its own (`APP_SOUND_CONF`, `OLS_VA_BUILT`). Docs: the forking guide's 3b.
- Sound numbers fixed for good: synth sounds 0–191 (room for every theme's sounds), drum kits from 192, USER from 208 (`bank.h`). Settings **"OLSI"**
  (80 bytes: `hidden` 27 bytes, QUANT, CLOCK, MAX VOLUME): from dev-sons' OLSH (74 synth sounds, 7 kits), OLSG,
  OLSF and every older format, each sound to its number. dev-sounds' own "OLSH" (another layout under the same name)
  is not read: its settings go back to the defaults.
- dev merged into dev-sons (QUANTIZE AUTO, M-FLASHER MODE, the elastic LOOP REC): QUANT takes the byte evo kept free
  for it, before CLOCK. The demo is bit-identical (`cmp`).

## 3 December 2026 — LOOP REC: an elastic take (4 → 8 → 12 bars)

- The take keeps the track's own length (an empty track: the longest loop that plays) and grows by that length when
  played across the point it started from: 4 → 8 → 12 bars (`OLS_MAX_BARS` is now 12). A note an 8th or less after
  that point is the phrase's end on the "1": no more bars. Ended before it, the end folds onto the loop's start.
- Silent at that point, the take plays itself back; a note played then reopens it (the play-back stops at once); a
  round untouched or 12 bars end it by itself ("LOOP CAPTURED T2 8 BARS"). One undo step.
- On the screen: the line green, orange once it grows, the bars it would have on its right ("8 BARS", "8 BARS >"
  while it plays itself back). With no loop anywhere, LOOP REC is as before (1, 2, 4 or 8 bars at EDIT).

## 3 December 2026 — LOOP REC and the punch: the track's old loop goes quiet

- From EDIT pressed (LOOP REC armed, or held for a punch) until the take ends, the selected track's old notes are
  silent (`LIVE_QUIET`): only the keys and the take's own notes sound; the other tracks play on. The punch's notes
  play when the loop comes round. EDIT, a menu button, STOP or another line ends it.
- Another line selected during a LOOP REC take ends the take on its own track (ENV undoes it).

## 2 December 2026 — OPTION CONTROL: M-FLASHER MODE (a target with APP_UPDATE_MODE: the SMK-37)

- The chip's update mode on demand, for M-Flasher: PRESET turned twice within 3 s. Nothing at power-on (SEQ + REC
  there stopped the MIDI update). Tried on the SMK-37: M-Flasher sees it, FLASH-SMK37.bat still updates it.

## 1 December 2026 — QUANTIZE AUTO and its force, in OPTION CONTROL (tried on the keyboard 2 Dec: it works)

- A take's notes are recalled to the grid when it ends (REC off, the punch let go, STOP, CAPTURE): its first note on
  the 16th and the whole take moved as much, then each note FORCE % of the way to its grid line (60 % by default);
  a note a third of a step or more away stays (triplets, pushes), a flam moves as one. While the take runs it plays
  as played; the take and its recall are one undo step.
- QUANTIZE: OFF / 1/16 / AUTO (default): AUTO finds rolls (3 hits or more, each closer than 3/4 of a 16th) and draws
  them to the 32nd or the 16th triplet. The old QUANTIZE (1/16, the whole way, at the key's release) is gone.
- QUANTIZE and QUANT FORCE (by 10 %) are OPTION CONTROL rows, kept with the settings (a live set leaves them): SETUP's
  K3 and SEL's 7th white key (QNT) are free. The desktop app's `i` goes OFF / 1/16 / AUTO.

## 1 December 2026 — branch dev-sons (on dev-tribal, with evo): 13 sounds, 2 kits, the level classes

- **Sounds** (inspired by the other FM-1 firmwares, made with this engine): PWM PAD, SYNTH BASS, FAT MONO, FOREST BASS,
  AIRPORT PAD, BREATH, OB BRASS, HARP, GLASS, DUNGEON, MUSIC BOX, ACID FOLD (DIST FOLD), LIVING PAD (MOTION ready);
  kits **DRUMS 606** and **DRUMS PSY**. 81 factory sounds, the families re-sorted (up to 11 a family, WHALE to DARK).
- SOUNDS screen: 10 or 11 squares fit (smaller), the place in two digits ("10/11").
- Settings **OLSH** (64 bytes: `hidden` for 96 sounds): OLSF (0.1.x) and OLSG (dev-tribal) migrate; the USER sounds
  move past the two new kits (`sound_moved`). **Fixed**: dev-tribal read OLSF's `hidden` as 9 bytes (it is 10): the
  PERC keys, EQ, pages and USER origins came one byte off.
- **Preset tables on 16 bits** (`Q(v)`, as live sets keep the parameters): 4 bytes a change instead of 8, 5 KB less
  flash (the 13 sounds had taken the SMK-37's image to 0x52000, past its 0x51000 limit). Not bit-identical: the 33 s
  demo differs at −50.6 dB from the slow phase drift of detuned oscillators (each value within 1/65535).
- **tools/levels**: the level classes (sustained, percussive, impulsive, bass, texture, drums), one script each and a
  main one, `measure.c`, `render_demo.c` (a listening file); docs 23 (EN / FR). The sounds set before are not changed:
  the report lists the ones to listen to.

## 1 December 2026 — branch evo: DIST page, motion lanes, creative FORCE, MIDI clock kept (preview, not released)

- **DIST** page (green, the last in FX's turn; synth lines and A, each its own): MODE TUBE / HARD / FOLD, DRIVE, CRUSH,
  VOLUME. The VA's 62nd parameter `DrvMode` (`OLS_MAX_PARAMS` 62): TUBE is the tanh every sound had (bit-identical:
  `cmp` of the demo), HARD a clip at ±1, FOLD a triangle wavefolder on a third of the drive gain; the level kept by
  `va_drive_comp`. MAP CONTROL "OLM3" (an "OLM2" map loads, DIST added last).
- **Motion lanes** (`core/live/live_motion.c`): ARP held + K2, the loop playing, draws the selected synth track's bar
  of 1/16 values; it plays as the sound's MOTION source (a sound without a MOTION slot gets MOTION → CUTOFF +50 % in
  its first free matrix slot); ARP + the 1st black key (MCL) clears it. Saved in live sets: "OLSP" version 2 (version
  1 still loads).
- **Creative FORCE**: ARP held + K1 sets how strong the creative gestures are (VEL, 0–100 % by 10 %, 50 % at
  power-on), shown at the right of the title; the key's velocity only with VEL. 0 % undoes CHANCE and RATCHET.
- **MIDI clock**: CLOCK IN / CLOCK OUT (SEL + white keys 8 / 9) kept by SAVE ALL (the settings' last padding byte; the
  one before kept free for QUANT); CLOCK OUT goes on with the transport stopped.
- Tests: drive modes (`presets_test`), clock out and motion lanes (`live_test`, 222 checks); FM-1 simulator: DIST,
  FORCE, CLOCK OUT after a reboot, `motion.txt`.

# v0.3.0 — 27 November 2026 (with OpenVALive FM-1 and SMK-37 0.1.0)

## 26 November 2026 — MOOD per track, FX held aligns the tracks, a sound taken in green; BLEEP +20 %, METAL -10 %

- MACRO is now MOOD, and each track has its own (ENERGY, SPACE, TENSION, DENSITY: the Live core keeps them per
  track; LIVE_MACRO's target is a track or all). The knobs on the selected track (USER's effects on SEL TRK, LEVEL,
  PAN, MOOD) keep their value per track.
- FX held + a knob, on every page but SETUP (SOUND included, A too: it follows, or leads when selected): the knob turns the selected track as usual and every
  other track goes toward that value, each at its own pace, on it after five detents ("ALL 1/5" .. "ALL ON IT"); the
  bars are mint while FX is held (white on SETUP).
- A sound taken (SEL): no "SOUND" message; the title as it waited, green, still, a check mark (1.2 s as before).
- BLEEP 20 % louder (its oscillator: its volume was at the top), METAL 10 % softer.

## 26 November 2026 — a target may shorten the delay buffers

- APP_DELAY_LEN: a target short of RAM gives its tracks shorter delay buffers; the delay knob keeps its span
  (16382 samples), only the longest times clamp, so every sound stays the same (bit-identical with 16384).

## 20 November 2026 — the sounds levelled by measure; the slicer on a track; SEL and SEQ rearranged

- Every synth sound levelled by measure (`tools/level_sounds.py`: a K-weighted level, each note by its loudest 100 ms,
  to the median, 3 dB of headroom at the peak): 50 of 59 within 0.1 dB; it replaces the levels set by ear today.
- SLICER: the selected track only (on A, the whole mix as before); OCT- / OCT+ while it runs: 1/4 … 1/64.
- SEL layer: A VOL on the 6th white key, CLEAR TRACK on the 4th black key (red name), LOOP EDIT on the 3rd black key
  (at once). SEL + SELECT: "SWAP TRACK" / "SELECT LINE" in the title; OCT- / OCT+ give it up.
- SEQ layer in groups: the loops, SLICER, DELAY (time), FILTER shut / open, DRIVE, CRUSH, the cuts, OFF; the names
  coloured by group. FX: the drum keys ORIGINAL / GM on the 6th / 7th white keys.
- SEQ lit with FX and SEL; SAVE no longer lit for something to save (its SAVE ALL key blinks).
- The C lines on the screen keyboard 2 pixels wide.
- A setting kept at once (HELP AT START...) is written with the sound paused and tried again if the flash refuses.
- SAVE can go in one step behind a fade (APP_SAVE_ONE_GO, the SMK-37).

## 20 November 2026 — bigger key names on the screen keyboard

- The keys' names on the screen keyboard in a 5x7 font (was 3x5): easier to read. The black keys are 20 % shorter
  from the bottom, so the white keys' names sit under them.

## 20 November 2026 — LOAD USER takes the sound at once

- SAVE + white key 1–8 (LOAD USER) puts the sound on the line at once, also while its loop plays (it waited for SEL,
  as a sound turned on PRESET does).

## 20 November 2026 — sound levels evened out

- Louder: DEEP SUB, ARP and DUB CHORD by 20 %; RUBBER, PLUCK, POLY, VINTAGE KEYS, LUTE and the whole F7 family (PAD,
  STRINGS, DEEP PAD, STRINGS 70, CHOIR, SWEEP, FLUTE, WHALE) by 10 %.
- Softer: PSY BASS by 20 %; the whole F9 family (DRONE, RUMBLE, WIND, HOLD, CREAK, GRUNGE, SCREECH) by 5 %.

## 20 November 2026 — the help pages go by themselves; GOA LEAD and METAL 10 % lower; MODE held shows the pads' map

- The help pages go by themselves after three rounds (six pages, 18 s).
- GOA LEAD and METAL 10 % lower.
- SMK-37: MODE held alone a moment shows the pads' map on the screen, in place of the scope (each pad in its colour
  with its short name, MODE and REC framed); letting it go keeps the mode, a tap still changes it. (CORE: a target may
  draw in place of the scope, APP_SCOPE_OVERLAY.)

## 20 November 2026 — nine new families; SEL on the help pages turns them off

- The 65 sounds in nine families, the most played first in each: ACID, BASS, DRUMS, PERC (short tones), LEAD, KEYS
  (stabs, chords, keys), SOFT, FX, DARK (drones and the harsh ones); USER last. The sounds' numbers in saves are kept.
- On the help pages SEL (NOTE on the SMK-37) turns HELP AT START off for good ("SEL: NO HELP AT START"), and that
  press does nothing else (no tracks layer); another button closes them.

## 20 November 2026 — LOOP REC on EDIT, SAVE on A, sounds

- EDIT tapped while playing arms a loop take: the first note starts it (the line paints green), EDIT again or a menu
  button ends it, and everything played since the first note becomes the loop, to the end of the take (Live Core:
  LIVE_CAPTURE_ARM, LIVE_CAPTURE b = 1). EDIT held + notes is still the punch, over what was there.
- SAVE + SU1–SU8 on A keeps A's own sound (it took the last track's).
- CLICK, DROPS and BLIP longer and louder, DUB CHORD as loud as the other chords, RAVE SAX brassier (two saws, the
  filter blown open on the attack, the pitch scooping up, drive).

## 20 November 2026 — help page KEY COLOURS redrawn

- KEY COLOURS shows do ré mi (do# ré# neutral) in each colour; pink reads ON RELEASE, LET GO BTN MENU FIRST, THEN KEY,
  with green arrows up.

## 20 November 2026 — help pages at start

- After the logo, two help pages in turn every 3 s: KEY COLOURS (blue set-up screens, pink on release, mint ready)
  and IN PLAY (EDIT: push FULL LOOP AT END, hold PART LIVE LOOP; REC: LIVE OVERDUB, adds notes on top). Notes and
  SEL (NOTE on the SMK-37) leave them up; any other button or a knob closes them and does its job. A logo cut short
  skips them. OPTION CONTROL: HELP AT START ON / OFF (in a byte that was padding: the settings format stays OLSF).

## 20 November 2026 — key names on the screen keyboard

- The screen keyboard writes each key's name, 3 characters at most, stacked down the key in a 3x5 font (white keys
  at the bottom, every name starting on the same line; black keys at the top). Some names are coloured: E3–E5 and
  SV1–SV8 yellow, STP / FX's RST / T-1 / O- red, HOME's RST / T+1 / O+ green. A dark orange line marks each C.
- SAVE ALL moves to the 6th black key (F#4 on the FM-1, C#4 on the SMK-37), between LOAD 8 and SAVE 1.

## 20 November 2026 — WORLD family, RAVE SAX, LUTE, FLUTE, BAGPIPE, DROPS (65 sounds)

- New family **WORLD** (instruments in the module's electro / underground style): RAVE SAX, LUTE, FLUTE, BAGPIPE.
  DROPS (water drops) joins MINIMAL. Nine factory families F1–F9, then USER shown as "US".
- Settings OLSF: the drum kits and USER sounds 5 higher, OLSE / OLSD moved (hidden sounds, USER origins too).

## 20 November 2026 — USER sounds named after their origin

- A USER sound shows the factory sound it was made from: "U3 ACID 303" (in place of "F9 USER 3"); one kept before
  shows "U3 -- NA --". Settings OLSE (OLSD moved, the origins unknown).

## 20 November 2026 — SLICER, LOOP 1/32 by OCT+, effects at once

- PERFORM key 6 is the **SLICER** (the whole mix cut in 1/16s on the beat, smoothed edges). LOOP 1/32 has no key:
  OCT+ from LOOP 1/16 reaches it, OCT- comes back.
- On a track, only the loops are valid on release (SEQ let go first); the effects and breaks (SLICER, filters, delay,
  DRIVE, CRUSH, BREAK, SOLO...) act at once: hold = while held, tap = latched.

## 20 November 2026 — 12 new sounds (60), families by style and dynamics

- New: PLATE (struck metal sheet), DUB CHORD, DEEP STAB, DEEP PAD, RUMBLE (deep, dub, underground), BOOM (808-style
  bass), RUBBER, BLEEP, CLICK (minimal), SQUELCH (between acid and techno), GOA LEAD, HOOVER (psytrance, rave).
- Families: ACID, BASSES, DRUMS, PUNCH (leads, stabs, keys: GOA LEAD, HOOVER, ARP join), MINIMAL (RUBBER, BLEEP,
  CLICK, BLIP, METAL), UNDER (deep, dub, underground), SFX (ZAP and LASER join the transitions), SOFT, USER.
- Settings OLSD: the drum kits and USER sounds 12 higher, older settings moved (hidden sounds too).

## 20 November 2026 — CAPTURE only on an empty track, METAL rings

- CAPTURE's green line (EDIT blinking fast) starts only on a track without a loop: after a REC take, the next note
  no longer starts it. Simulator script capture.txt.
- METAL rings on while held and after (longer decay and release, a little chorus and echo).

## 20 November 2026 — STAB, PLUCK, RISER

- STAB and PLUCK hold with the keys (a body after the attack, a longer release) instead of a 200 ms blip; RISER is
  heard at once (shorter attack, the filter a little open).

## 20 November 2026 — CAPTURE shows what it takes; clips in less RAM

- Playing on the selected track (not recording), from the first note the line paints green as the playhead goes (what
  CAPTURE would take: you see when the loop comes round), the red infinity sign shows and EDIT blinks fast; CAPTURE
  (EDIT tapped) puts the line back at once. A stop, REC or another line ends it too.
- Clips keep their notes in one pool (160 notes for the 14): 3 KB of RAM less.

## 20 November 2026 — REC + key 1: RESET

- REC is a layer too: REC + the leftmost white key, REC let go first, RESETs (clears) the selected track's loop (ENV
  undoes it). REC alone now acts on release.

## 20 November 2026 — families: PSY BASS with the basses, PSY before USER

- PSY BASS joins the basses (F2) and holds as long as the key. The psy hits (ZAP, LASER, BLIP, METAL, ARP) go to F8,
  just before USER: ACID, BASSES, DRUMS, PUNCH, SFX, UNDER, SOFT, PSY, USER.

## 20 November 2026 — no breathing

- Lights and the screen keyboard: offered but not on = dim (steady), on = lit, a few blink fast (MUTE ALL...);
  nothing breathes any more (keys, buttons, A VOL).

## 20 November 2026 — boot screen on the FM-1, hints, HOME set-up keys, sounds

- Fixed: on the FM-1 a key played at power-on did not end the boot screen (keys read between frames).
- "REC (arrow down) PLAY FIRST": green, 1.6 s. A layer button held, its title gone: the header stays empty.
- Stopped: the tracks' notes mint. CAPTURE: "LOOP CAPTURED T1" in green, the line cyan a moment.
- The red infinity sign shows while EDIT is held playing (a loop being made), in place of PLAY.
- HOME: OPTIONS on white key 7, SOUNDS on 8, LOOP EDIT on the 4th black key.
- SOUNDS screen: the families' names stay on their lines, the chosen sound's name on top.
- SCREECH 20 % lower; PSY BASS redone (two saws, strong sub, driven, a little sustain).

## 20 November 2026 — scroll bars, NEXT PAGE

- MAP CONTROL, OPTION CONTROL and SOUND EDIT show a scroll bar on the right when their list is longer than the screen.
- The menus' last line is "→ NEXT PAGE" (was MENU); on it, the help says "<- PRESET ->".

## 20 November 2026 — SAVE ALL is a key

- SAVE alone saves nothing any more: SAVE + the 1st black key = **SAVE ALL** (blinking when something is to be
  saved). Every SAVE-layer key is valid on release (SAVE let go first): LOAD USER 1–8, SAVE USER 1–8, SAVE ALL.
- On a screen keyboard: LOAD keys violet when they hold a sound, grey when empty.

## 20 November 2026 — SAVE in steps, lights by meaning

- SAVE goes in steps a fifth of a second apart (settings, live set, USER sounds, map), each written only if it
  changed: no long freeze of the sound and the screen. SAVE blinks while it saves.
- A mute, the track chosen, RESTART, REC / punch no longer count as changes to save (`live.changes`): SAVE no longer
  lights after a mute.
- Lights: FX and SEL lit; ARP, SEQ, GLO breathe over 2 s (the other buttons offered at the mid level); EDIT lit while
  playing. Screen keyboard: yellow pressed, violet on, mint offered, pink valid on release, mint / pink both, blue
  set-up screens, red muted. A VOL valid on release.

## 20 November 2026 — LOAD / SAVE keys, the screen keyboard shows what is pressed, pad kit, SINGLE / LOOP clips

- GLO and SAVE layers alike: white keys 1–8 **LOAD** (scenes; USER sounds onto the selected line), 9–16 **SAVE**
  (pink on a screen keyboard). Titles "LOAD n" / "SAVE n". SAVE + keys 1–8 used to save: now 9–16.
- Screen keyboard: a key held is yellow; SEL's mute keys red while muted; the set-up keys go red to blue over 2 s.
- OPTION CONTROL: a new sound's page "SAME PAGE" (was KEEP); SEL + 16th key says PLAY MODE LIVE / FULL MIDI.
- Clips: SINGLE (once) or LOOP (latched, `CLIP_LATCH`). `T_PADS`: the pads' own drum kit (`set.pad_kit`, in the
  settings' padding: same format).

## 20 November 2026 — clips, boot screen, "∞ DIV / FILTER"

- `app/src/clips.c` (targets with `APP_CLIPS`): 14 clips, phrases taken on a line (a track or A) from its first
  note, length rounded to the beat, at most 4 bars / 48 notes; played back on the audio side (`EV_CLIP`), now or on
  the next beat, looping, on the line's sound, not recorded in the loop. The line being taken goes green on screen.
- The boot screen goes at the first key, pad or button, even pressed in its first half second (it was missed then).
- PERFORM's title: an infinity sign, "DIV / FILTER".
- OPTION CONTROL: **PLAY MODE** LIVE (default) / FULL MIDI (the keys and pads only send MIDI; was CONTROLLER).
- Doc 19: settings, what only one of the two has, the FM-1 sets the common functions.

## 20 November 2026 — breathing keys, brighter glow (FM-1)

- A layer held: the keys it offers breathe (a second up and down: the dim pulse swept 0.5–4 µs, the mid level at the
  top; `APP_DIM_LEVELS` targets), and their fill on a screen keyboard too; otherwise the glow at its brightest
  (4 µs, was the low glow 1.6 µs). HOME's set-up keys breathe instead of blinking.

## 20 November 2026 — names per target, HOME set-up keys moved, titles, REC / CAPTURE while playing

- `APP_BUTTON_NAMES`, `APP_ALGO_NAME`, `APP_PRESET_NAME`: the screen names the target's buttons (SMK-37: NOTE,
  GLOBE, PARA, PATCH, BT, SCALE, CHORD, PAGE, PRESETS) in the menus' help, the layers' "let go" and "+SEL".
- HOME + white keys 8 / 9 / 10 (from the 2nd F): SOUNDS, LOOP EDIT, OPTIONS (were 14–16); HOME's keys lit, the
  set-up ones blinking slowly, violet on a screen keyboard.
- Titles: a gesture taken shows its name in green with a check mark (0.7 s), given up in red (0.7 s); any key
  pressed clears the title shown.
- REC and CAPTURE only while playing ("PLAY FIRST" at STOP). SOUNDS help: OCT -/+.

## 19 November 2026 — valid on release on SEL, lights, drum levels, the infinity sign

- SEL layer: CLEAR .. CONTROLLER (white keys 6–16) valid on release (`KEY_ARMED_SEL`), the mutes stay at once.
  Muted tracks blink fast, MUTE ALL lit (fast blink: all out). SEL blinks fast while a sound waits for it.
- The infinity sign replaces PLAY while loops play (not while recording, not at STOP).
- Drums: the kick +10 % (engine); on a drum track every D# key 10 % softer, every G# 20 % (`app_play_vel`).
- CAPTURE says "ENV: UNDO".

## 19 November 2026 — LOOP EDIT chords, UNDER, recording sign, one pause for SAVE

- LOOP EDIT: EDIT held + keys add notes at the note's place (chords); EDIT tapped still adds one a 1/16 later.
- Family F7 renamed UNDER (underground). The red infinity sign shows with the pink line (from the first note),
  just left of REC (it was under the MASTER figure). EDIT blinks at 200 ms while recording (seen on the SMK-37's LEDs).
- `APP_SAVE_BEGIN` / `APP_SAVE_END`: a target can wrap the whole SAVE in one audio pause.

## 19 November 2026 — 12 sounds, families by character

- TALK, PSY BASS, ZAP, LASER, BLIP, METAL, ARP, CHOIR, NOISE, RISER, DOWNLIFTER, SHAKER (48 sounds, 43 synth).
  Families by character: F1 acid, F2 psy, F3 basses, F4 drums, F5 punch, F6 SFX, F7 dark, F8 soft, F9 USER.
  Settings OLSC (OLSB moved: drum kits, USER and hidden sounds 12 up; `hidden_from`).

## 19 November 2026 — the take's pink starts at the first note

- Recording: the line turns pink from the first note taken (or the punch), not from REC pressed, so the take's start
  is seen coming back round: when to stop. The playhead is green only over that pink (or a running loop).

## 19 November 2026 — lights checked, PAN target

- Lights, every layer checked in the FM-1 simulator (keys and screen keyboard): SAVE held now lights keys 1–8 (lit:
  a USER sound kept there); FX held lights key 14 while the wheel pans; FX and SAVE pressed show their title like
  the other layers. The set-up screens (SOUNDS, MAP / OPTION CONTROL, SOUND EDIT, LOOP EDIT) light their buttons
  (`menu_lights`: the menu buttons and PLAY dim, the ones acting there lit) and all close with any menu button.
- MAP CONTROL target **PAN** (a track in the stereo field, notched in the middle): the FM-1 pans with a knob.

## 19 November 2026 — 5 sounds, 9 families, MAP CONTROL / OPTION CONTROL, master EQ, PERC keys

- Sounds: THUNDER, RAIN, CREAK, STRINGS 70, VINTAGE KEYS (36). Families F1 acid, F2 basses, F3 drums, F4 leads,
  F5 keys, F6 pads, F7 textures, F8 SFX, F9 USER (SCREECH moved to leads). Settings OLSB (older ones moved: the
  drum kits and USER sounds 5 up, hidden sounds too). `tests/presets_test.c`: every synth sound plays and ends.
- Drums: the original map's D# / G# keys each their own percussion (`set.perc`, PERC_KEYS 6, `APP_PERC_FIRST` /
  `APP_PERC_COUNT`); new BELL HIGH / BELL LOW (agogo: the cowbell higher), TRI MUTE, TAMBOURINE, CLAVES.
- Master EQ (`core/dsp/eq3.h`: low shelf, peak, high shelf, ±12 dB; nothing while flat), the EQ page (orange).
- MAP CONTROL (`control_map.c`, map OLM2): the knob pages' order and which are shown; MACRO, LIVE, EQ, USER knobs
  mappable (a default slot keeps its page's own behaviour); EDIT: a row's default. OPTION CONTROL: DRUM KEYS,
  PERC, KEYS ON SCREEN, the page a new sound brings per line (`new_sound_page`). MENU rows go SOUNDS → MAP →
  OPTIONS in turn.
- The playhead is green over a red (loop) or pink (recording) line. SEQ tapped lets a loop go even from another
  track (it could stay stuck).

## 19 November 2026 — A VOL, MUTE ALL on a black key

- SEL + the first black key (`KEY_MUTE_ALL`, F#3): MUTE ALL (fast blink while all are out); white key 5 is free.
- SEL + the fourth black key (`KEY_AVOL`, C#4): **A VOL** (`avol_key` / `avol_tick`): the playing tracks' levels and
  A's go to one level (4 tracks: the 2 middle ones averaged; 2 or 3: the 2 loudest), linearly over the longest loop
  playing, then it stops; again or a LEVEL turned by hand stops it. The key: 2 s swell (lit, dim, off, dim). "A VOL"
  at the right of the SEL title (`ui.msg_right`). `BLACK_KEY[]` for targets. Host expects: level, a_level, avol.
- SOUNDS: the place line shows "3/5" under the family names.

## 19 November 2026 — SOUNDS and SETTINGS screens tidied

- SOUNDS: the chosen sound's place (F4 3/5), family and ON / HIDDEN under the title, the name lined up with the
  squares; family names in their colour; help line SEL ON (green) / OFF (red), OCT + (green) / - (red), arrow down
  MENU: OUT (`help_menu_out`). SETTINGS: DRUM KEYS shows the two FX keys as the screen keyboard does (violet the one
  in use, `key_chip`), KEYS ON SCREEN ON green / OFF red; CONTROL MAP title shows "OpenVALive" whole again.

## 19 November 2026 — SOUNDS: one line a family, a MENU line

- `src/sound_fav.c`: families F1–F7 on lines (label green / blue / red line = all / some / none offered, a square a
  sound), SELECT the line, PRESET the sound; the last line MENU goes to SETTINGS with PRESET or OCT, and SETTINGS
  has a MENU line back. The chosen line shows the chosen sound's name; below, its position (F4 3/5). Any menu button (HOME FX ARP SEQ GLO SAVE, `MENU_BUTTONS`) closes a set-up screen and saves.

## 19 November 2026 — SOUNDS (favourites)

- `src/sound_fav.c`: HOME + key 14, the sounds PRESET offers (`set.hidden`, settings OLSA; older ones keep everything
  offered). PRESET and the OCT family jumps go through `offered_step` / `family_step`: hidden sounds and empty
  families skipped, everything offered again if all is hidden. Set-up keys: slow blink, red on a screen keyboard.
## 19 November 2026 — STAB, POLY, DRUM EQ, track pan

- STAB and POLY (31 sounds; settings OLS9, older ones moved by themselves).
- The drum engine's two-band EQ (`DR_P_BASS`, `DR_P_TREBLE`) and the DRUM EQ page (red, drum lines only).
- `LIVE_PAN`: a track's pan (ramped, no zipper); `APP_WHEEL`: FX + key 14 switches a target's pitch wheel to PAN.
## 19 November 2026 — first tests on the SMK-37: titles held, ARP %, recording shown, drums louder

- A layer button held: what its keys last said stays on top until the button is let go or another message comes.
- Armed gestures show an arrow up and the button (↑ ARP) instead of "LET GO ARP"; ARP shows the % the key gives
  ("RANDOM 64%"), a tap chooses it, ARP let go takes the last one chosen.
- Recording a loop: a red infinity sign left of the tempo; the recorded line turns pink where the playhead records,
  and back as it passes once recording stops.
- MORPH with fewer than two scenes recalled: its bar red, no value. BARS on A: "A HAS NO LOOP" (it changed track 4).
- The boot screen stays 3 s unless a hand moves (the first 0.5 s ignored).
- Drums: kits +30 %; clap, cowbell and triangle −20 %.
- `APP_KEY_LAYER`: a pad's own layer replaces whatever button is held (the pads never follow a held layer).
## 18 November 2026 — sound families

- The sounds in 7 families, shown before the name: F1 acid, F2 basses, F3 drums, F4 leads and keys, F5 pads,
  F6 textures, F7 USER. While a sound is chosen (PRESET just turned, or a sound waiting for SEL), OCT- / OCT+ jump
  to the previous / next family's first sound.
## 18 November 2026 — 7 new sounds: acid, drum & bass, dub

- ACID SQUARE, ACID SCREAM, ACID DEEP after ACID 303; REESE, WOBBLE, DEEP SUB with the basses; DUB SIREN with the
  textures. Numbered after INIT; the drum kits and USER sounds 7 higher (settings OLS8, older ones moved by themselves).
## 18 November 2026 — LOOP EDIT

- HOME + key 15: **LOOP EDIT** of the selected track's loop, a note at a time (a small piano roll): SELECT goes from
  note to note, a key gives it its pitch, K1–K4 position / length / velocity / pitch, REC takes it out, EDIT adds one;
  the whole edit is one UNDO step. The Live Core does it (`LIVE_NOTE_EDIT`), playing or not.
## 18 November 2026 — two drum maps, a fourth tom, the keys on screen, the settings rows

- Drum keys send General MIDI notes (to the loop, MIDI OUT, a computer): the ORIGINAL map (made to be played: D#
  and G# chosen among COWBELL CLAP TRIANGLE RIM PEDAL HAT, by default COWBELL and TRIANGLE; the toms high to low F G
  A B) or GM's (36..47, every octave). FX + white key 15 / 16, FX let go first: ORIGINAL / GM, kept at once.
- The drum engine reads GM's map (six toms on four voices by pitch: a floor tom added; cymbals on the open hat; 56
  cowbell, 80 / 81 triangle); a note GM does not name plays as its place in 36..47. Live Core: 190 checks.
- The CONTROL MAP menu gets settings rows (DRUM KEYS, DRUM D#, DRUM G#, KEYS ON SCREEN), scrolled; HOME + white key
  16 opens it on them; kept when it closes. Settings "OLS7" (OLS6 and older migrated).
- Keys on screen (`APP_KEYS_SCREEN`, on for a target without key lights): a layer button held shows its keys in
  place of the scope: dark grey = nothing, half filled in mint with a mint outline = it does something now, violet =
  on, blinking = between half filled and dark grey. A target draws its own keyboard (`APP_SCREEN_KEYS`,
  `APP_SCREEN_FIRST`, `APP_SCREEN_KEY`: the SMK-37's 37 keys from C).

## 18 November 2026 — DRUMS 909, ACID 303, drum keys lit

- DRUMS 909 (after DRUMS 808): a higher, shorter kick with its click, a cracking snare, bright metallic hats, from
  the drum engine's own voices. ACID is named ACID 303. Settings "OLS5": the sounds saved past DRUMS 808 move one
  up (OLS4, OLS3 and OLS2 migrated).
- On a drum track, the kicks (C) and the open hat (A#) blink every half second; the snares (D, E) and the closed
  hat (F#) are lit.
- G# (the second closed hat) is now a triangle (two high inharmonic partials, a long ring), on the cowbell's voice
  (no RAM for an 11th): GM 44 stays the pedal hat, GM 80 / 81 play the triangle. Live Core: 190 checks.
- Desktop: `--preset ACID` still finds ACID 303 (the first word is enough).
- PRESET shows the sounds in a played order (`SOUND_ORDER`): ACID 303, BASS, SUB, the five kits, LEAD, PLUCK,
  BRASS, ORGAN, PAD, STRINGS, SWEEP, GRUNGE, SCREECH, DRONE, WIND, HOLD, WHALE, INIT, then USER 1-8. The sound
  numbers (in saves) do not change. Track 1 starts on ACID 303.
- The scope has an auto-gain (x1 to x8: down at once, up slowly): a quiet sound shows its shape too.
- The synth sounds are then numbered in that order too (ACID 303 = 0 ... INIT = 16); settings "OLS6" (OLS5 and
  older moved to the new numbers).

## 18 November 2026 — HOME and FX gestures, readable bars

- HOME + white key 1 / 2 / 3, HOME let go first: PANIC / RESTART (`LIVE_RESTART`: every track from its start;
  with a MIDI clock in, the clock keeps them) / STOP ALL. HOME alone does nothing more.
- FX + white key 1, FX let go first: the selected line's reset (its effects off, unmuted, octave 0, level unity).
- A gesture given up is said when its button is let go (name in red, 1 s), not while it is held.
- Every bar white on grey, its value bold black; MACRO cyan.
- `OLS_COLD` (clang's minsize) on the Live Core's control side (commands, gestures, undo, capture, scenes stored, the drum hit set-up,
  project save / load): smaller flash, never on what runs per sample or per tick; results unchanged.

## 18 November 2026 — recording a muted track, the bottom line, quieter messages

- REC or PUNCH on a muted track: its old loop goes (undoable) and it plays again. Live Core: 188 checks.
- The selected track's number in bold yellow; A bold when selected.
- A gesture's title stays while ARP / SEQ / GLO is held; given up: its name in red 0.5 s (no NOT TAKEN).
- A waiting sound: dark orange, +SEL green, blinking with the track.
- Bottom line: the page on the left; on the right an arrow and the next page, each in its colour.
- The engines' init zero their state with a loop: the "static const zero" copies cost ~4.6 KB of flash (same
  result, bit-identical).

## 18 November 2026 — SEL validates, PUNCH, GLO on release, lights

- Buttons: SEL holds the tracks layer, takes a waiting sound (+SEL) and, held with SELECT, points at a line (from
  A: swaps); FX turns the knob pages. `BTN_VALIDATE` joins `BTN_TRACKS` / `BTN_PAGES` / `BTN_PERFORM`.
- PUNCH (`LIVE_PUNCH`): EDIT held + a note while playing records over the selected track, replacing the notes the
  playhead passes (one loop length at most), until EDIT is let go; one undo step. EDIT tapped: CAPTURE (on release).
  Live Core: 186 checks.
- GLO + key on a track: taken when GLO is let go first, like ARP / SEQ. "LET GO .." in green; taken: mint 0.5 s;
  given up: orange behind 0.5 s. A SEQ effect taken: white on green on the bottom line, 0.5 s.
- OCT- / OCT+ resize a running loop (no SEQ needed), lit when they can. A loop running: SEQ flickers; recording:
  EDIT flickers. ENV lit with something to undo, LFO with something to redo.
- Values over the bars: one colour, grey violet. SETUP pink, USER violet. VOX gone from the bottom line.

## 18 November 2026 — look before you act (ARP / SEQ on a track), loop size on OCT

- On a track, ARP / SEQ + white key only names the gesture; ARP / SEQ let go first (the key held) applies it,
  the name in mint for 0.5 s; the key let go first gives it up (NOT TAKEN). A SEQ effect taken stays on (the same
  gesture again: off). On A, and on the SMK-37's perform pads, the keys act at once as before.
- SEQ tapped while a loop runs lets it go (on A: every loop). SEQ held + OCT- / OCT+: the loop twice as long /
  half as long; OCT- lit unless 1 BAR, OCT+ lit unless 1/32.

## 18 November 2026 — A swaps with a track, page colours, LOOP on EDIT

- From A (SEL lit), SEL held + SELECT on a synth track, SEL let go: A and the track swap every sound parameter
  (effects included) and their octaves; the loop stays. ENV on that track swaps back, LFO again, while nothing
  newer happened on it (`live.undo_top` unchanged). A drum track does not swap.
- A target may set `BTN_TRACKS` / `BTN_PAGES` (the FM-1 does: its platform's B_FX is the printed SEL).
- Page colours on knob names, bars and the page name: SOUND accent, MACRO white (dark orange values), LIVE mint,
  SETUP violet, USER pink. Values centred, bold orange, in the bar's contrast colour where it is filled.
- A running LOOP: its track turns red and EDIT flickers. The waiting sound says +SEL.
- LIVE LEVEL shows 0..100 over the whole knob (x1.5 at the top, 67 = unity).
- BARS longer: the new bars play the loop again (`pattern_repeat`), no silent hole. Live Core: 183 checks.
- The split value colour needs no buffer (the SMK-37's heap was 1.4 KB short).
- Turning the knob page no longer writes KNOBS + the page in the header: the colours and the name bottom right show it.

## 18 November 2026 — an octave per line, A live only, LOOP in sight

- OCT- / OCT+ move the selected line's octave: T1..T4 and A each keep their own (settings "OLS4", OLS3 migrated:
  every line gets the old octave). SAVE + white key keeps the octave with the USER sound; choosing that sound
  (PRESET, then SEL when the loop plays) brings it back.
- A is live only: no UNDO / REDO there (ENV / LFO say NO UNDO / NO REDO and stay dark).
- A running LOOP (1 BAR .. 1/32): white on red on the bottom line for as long as it runs, SEQ flickers fast.
- T1..T4 everywhere (the track change no longer says TRACK 1); VOX shows the voices sounding only.

## 18 November 2026 — three buttons turn, presets as tables

- FX holds the tracks layer (mutes, all four, clear, quantize, clock, Euclid; FX + PLAY tap tempo, FX + REC
  metronome, FX + PRESET MIDI channel), SEQ the perform layer, SEL turns the pages on release, takes a waiting
  sound, points at a line with SELECT (GLO + SEL: CONTROL MAP, ARP + SEL: SOUND EDIT). `BTN_TRACKS`,
  `BTN_PERFORM`, `BTN_PAGES` in `openvalive_app.h` say which button holds which role.
- The VA presets are tables of changes instead of calls: the same values in the same order (every preset checked
  identical, demo render bit-identical), about 3 KB less flash.

## 18 November 2026 — sound on SEL, pointing at a line, the header

- A sound turned on PRESET for a track whose loop plays waits: the track blinks red, the sound is red with "+VAL" in
  mint, SEL takes it, another track gives it up. An empty track still changes at once.
- SEL held + SELECT: point at a line (1-4, A) in violet; SEL let go selects it.
- Header: MASTER % (dark orange) over the CPU load (dark blue, red past 80 %); PLAY green, REC red.
- The boot screen stays 2 s more, or until a key, a button or a knob moves.
- Messages: SEL shows MUTE 1 2 3 4 ALL; a track key MUTE n / UNMUTE n.

## 18 November 2026 — the live line, per-track gestures

- **A, the live line**: a fifth line under the four tracks (SELECT past track 4). Selected, the keys play a sound of
  its own (chosen on PRESET, kept in the settings), live over the loops and not recorded, with an **arpeggiator**
  (ARP tapped: UP, DOWN, UP/DOWN, RANDOM, on the 16ths of the tempo). Its voice has no delay (no RAM for one).
- **Per track**: with a track selected, the perform effects, CLEAR, UNDO / REDO and the Creative Engine act on it
  alone; with A selected, on every track. The Live Core's undo history is per track (`ols_live_undo_track`).
- **Loops let go on the grid**: a perform loop plays to the end of its slice before the music comes back (it used
  to jump at once, out of time); HOME and ALL FX OFF still stop it at once.
- **Buttons**: SEL is the tracks layer (MUTE 1-4, MUTE ALL 4 (A plays on; A is let go), CLEAR, QUANTIZE, CLOCK
  IN / OUT, EUCLID 3..8, CONTROLLER), SEQ the knob pages (GLO + SEQ: CONTROL MAP, ARP + SEQ: SOUND EDIT).
- **Lights**: dim = available now, lit = on; a latched effect blinks.
- **Screen**: the value written over its bar (a line saved for A), the selected track in violet, A in mint, MACRO
  mint, SETUP violet, the version in the CONTROL MAP.
- Tested: 181 Live Core checks, the FM-1 simulator (96 checks), the SMK-37 host test (47).

## 17 November 2026 — one repository becomes three

OpenVALive is split: this repository keeps the core, the shared app (`app/`, from `targets/fm1`), the
connectors and the tests, with their history. The FM-1 firmware is OpenVALive_FM-1 (the old repository, renamed), the
SMK-37 firmware OpenVALive_SMK-37 (GPL-3.0). The entries below describe the whole project as it was.

## V0.4 (in progress) "Modulation"

Tested by 170 Live Core checks, the FM-1 simulator (80 checks) and the SMK-37 host test (47); the demo render is
bit-identical (a sound without modulation runs exactly the code it ran before).

### VA engine
- **Modulation matrix**, 4 slots per sound: source (LFO1, LFO2, filter env, amp env, velocity, pressure, key,
  random per note, motion) -> destination (pitch, osc 2, PW, cutoff, reso, level, osc mix, filter env amount, LFO
  rates, delay) x amount (-100..+100 %). Control rate: a few multiply-adds per voice every 32 samples.
- **LFOs locked to the tempo**: FREE or 4 bars .. 1/32 (dotted and triplets), on the bar (the Live Core gives
  every engine the tempo and the beat). **RETRIG** (the first key restarts the cycle) and **ONE** (one cycle, then
  hold: an extra envelope).
- 16 parameters at the end (61 in all): saved sets and 0.3 user sounds load; `OLS_MAX_PARAMS` 61.
- Engine API: optional `clock` (tempo + beats) and `motion` (a lane the Live Core will play).

### FM-1 and SMK-37
- **SOUND EDIT** page (ARP + SEL; SMK-37: SHIFT + SELECT too): every parameter of the track's sound, named
  choices for the VA (waveforms, modes, LFO lengths, the matrix's sources and destinations); the keys still play.

## V0.3 "SMK-37" — 2026-11-17

Built by CI for the SMK-37 Elite and Pro, tested on the host with a fake SDK (47 checks); not yet run on a real
SMK-37. The FM-1 firmware is the V0.2 one, rebuilt (identity `FM-1_77000300`).

### CONTROL MAP (FM-1 and SMK-37)
- A **USER** knob page and a **CONTROL MAP** menu (GLO + SEL; on the SMK-37, hold the Bluetooth button) to give
  each control a target: track level, macros, MORPH, SWING, PUMP, effects (FILTER, RESO, DRIVE, DELAY, CHORUS,
  CRUSH, DECAY on one track, the selected one or all), a sound knob, TEMPO, BEND, aftertouch, a MIDI CC (0–127).
- SMK-37: 10 slots: K1–K4, the 4 faders (a third FADER BANK, USER, LED blinking), the pitch and mod wheels.
- Kept in the flash (its own object: FM-1 0xD4000; SMK-37 in the sectors already reserved).

### SMK-37 Elite / Pro (`targets/smk37`, GPL-3.0)
- The FM-1 app on M-VAVE's `smk37_open` SDK (route C, approved by the owner): M-VAVE's scanner reads each key's and
  pad's factory calibration; their screen driver; our audio interrupt, pads and storage.
- **37 keys** with velocity; the white keys are the layers' 16 slots while GLO / ARP / SEQ / FX / SAVE is held.
- **16 RGB pads**: PERFORM (the 16 perform effects; **pressure sets how far** filter, delay, drive and crush go) or
  PLAY (PAD/STEP: notes, drums from C2; pressure = aftertouch). Colours show the layer and what runs.
- **4 faders**: track levels, or (FADER BANK) the macros ENERGY SPACE TENSION DENSITY.
- Pitch wheel ±2 semitones, **mod wheel = MORPH**, pedal = sustain, 8th encoder = MASTER, SHIFT + K1–K4 = LIVE page,
  SHIFT + ENV = REDO, Bluetooth button = TAP (Bluetooth off).
- **MIDI OUT jack**: clock, start/stop and notes, as over USB: a Roland T-8 follows.
- Linux build (`build.py`: the SDK's compile flags and linker script, a package writer ported from `Package.cs`),
  Windows flash script (`FLASH-SMK37.bat`), host test in `tests/run_tests.sh`, CI builds both models.

### FM-1
- The canvas is 240 × 80 (the tallest band drawn): 31 KB of RAM back.
- Release zip for Windows (`OpenVALive-FM1-X.Y.Z.zip`): browsers often refuse a bare `.bat`.
- Release button: Actions > build > Run workflow with "release" ticked.

### Docs
- New: 20 SMK-37 (controls, install, T-8 sync, test plan), EN + FR. 17: route C decided.

## V0.2 "Live Core" — 2026-11-17

Tested by 152 unit checks and the fm1-base simulator (75 checks); not yet flashed on a real FM-1.

### Live Core (`core/live`)
- Master clock: internal tempo, MIDI clock in (smooth between pulses) and out, start/stop, swing.
- Sample-accurate sequencing: the render is cut at every tick (96 PPQN).
- Four tracks, each with its own loop length (1 step to 8 bars), mute and level; chance and ratchet per note.
- REC (overdub, optional 1/16 quantize), **CAPTURE** (the last phrase becomes the loop, in time, even with the
  transport stopped), undo/redo (8 steps).
- 8 scenes, **Morph** between two scenes, hold overrides by role (filter, drive, delay), stutter 1/4..1/32.
- **Creative Engine**: Mutate, Humanize, Fill, Simplify, Rotate, Reverse, Transpose, Expand, Contract, Chance,
  Ratchet, Euclid.
- Live sets ("OLSP" v1, CRC-32): sounds, loops, scenes, tempo; sets from 0.1-sized engines load.

### Sound
- Parameter smoothing (5 ms) in the VA engine: no clicks from knobs, MIDI CCs or Morph.
- An engine with no voice and no tail sleeps: four idle tracks cost almost nothing.
- **Phaser** (4 stages, feedback) in the VA engine; 3 new parameters at the end (saved sets stay compatible).
- **17 VA presets**: INIT, BASS, PAD, LEAD, ACID, STRINGS, BRASS, PLUCK, ORGAN, SUB, SWEEP, WIND, HOLD, WHALE,
  SCREECH, GRUNGE, DRONE.
- **DRUM engine**, all synthesised (808 family): kick, snare, clap, closed/open hat with choke, 3 toms, rim, cowbell;
  kits 808, TIGHT, LOFI, IRON. GM notes and an every-octave layout for the keys.
- Engine API: roles and macros, so performance gestures and knobs work on every engine; a sound bank.

### FM-1
- New controls: SELECT track, ALGO tempo, PLAY, REC, EDIT = CAPTURE, ENV/LFO = undo/redo, SEL knob pages
  (SOUND / LIVE), layers on the white keys (ARP creative, GLO scenes, FX perform, SEQ tracks).
- **Controller mode** (local off): keys and knobs only send MIDI (channel = track, CC 74 71 75 94).
- Following another machine (Roland T-8, a DAW): MIDI in time-stamped where it lands (steady tempo), MIDI IN
  channel ALL / 1..16 / CLOCK only (hold SEQ, turn PRESET), program change n recalls scene n + 1.
- Expression: key pressure and MIDI channel pressure open the filter and deepen the vibrato; sent out as
  channel pressure.
- The built-in speaker gets a 130 Hz low cut (headphones keep the full sound).
- **User sounds**: SAVE + white key 1–8 keeps a track's sound as USER 1–8 (saved in flash, on any track).
- **Metronome** (SEQ + REC) with a one-bar **count-in** for REC from stop; **tap tempo** (SEQ + PLAY).
- **Safe start**: HOME held at power-on skips loading the saved set.
- **DJ-style performance**: perform effects latch on a tap and last while held; LOOP 1 bar..1/32, FILTER SHUT/OPEN,
  DELAY THROW, DRIVE, CRUSH, BREAK, SOLO, DRUMS ONLY, ALL OUT, ALL FX OFF; tracks taken out come back on the next
  bar; scenes recalled while playing land on the next bar, as a cut or a 1/2/4-bar cross-fade (auto-Morph).
- A SETUP knob page for preparation: MIDI IN, XFADE, QUANTIZE, BARS.
- **Instrument macros** (MACRO page): ENERGY, SPACE, TENSION, DENSITY move many parameters of every track at once
  (by role, on top of the stored sounds) and the density of the loops.
- **PUMP**: sidechain from the drum track to the others (LIVE page).
- **Scene chain** (song mode): GLO + PLAY plays the stored scenes in turn, 4/8/16 bars each.
- ACID gets **accents**: velocity opens the filter (new VA parameter VEL FILTER).
- Underground / grunge sounds, all synthesised: HOLD (ship's hold), WHALE, SCREECH, GRUNGE, DRONE, and the
  DRUMS IRON kit; a **bitcrusher** in the VA engine (bits and rate).
- Screen: track and sound, tempo and transport, the four loops with playheads, knob pages.
- SAVE keeps the whole live set (two new flash objects); updating from 0.1 keeps the 0.1 sound on track 1.
- Firmware identity is now **FM-1_77** (FM-1_42 is MODELAR's); `fmhub.json` for The Firmware Hub.

### Computer
- The desktop app runs the Live Core: four tracks, drums, every gesture on the keyboard, `openvalive.set` files,
  a 4-track `--demo`.

### Docs
- New: 16 the Live Core, 17 publishing (Firmware Hub, releases, SMK-37), 18 future modes and forks (EN + FR).
- Manual, using the FM-1, desktop app rewritten for V0.2; new screenshots.


## V0.1 "Foundations" — 2026-11-17

First version, validated on a real FM-1.

### DSP core
- PolyBLEP oscillators (saw, PWM square, triangle), sub, noise.
- Trapezoidal ZDF state variable filter (LP, BP, HP, Notch).
- Exponential ADSR envelopes, 4-shape LFOs, rational tanh saturation.
- int16 delay with filtered feedback, Juno-style stereo chorus (I, II, I+II).
- Fixed (compile-time) or run-time sample rate.
- libm (PC) or fastmath (FM-1), builds without a C library.

### VA engine
- 4 voices, poly or mono legato with glide, voice stealing, load shedding.
- 40 normalised parameters, 4 presets (INIT, BASS, PAD, LEAD).
- Split into small files (api, params, presets, voices, render); audio bit-identical to the first version.

### Live core
- MIDI parser (running status, USB-MIDI), CC mapping.
- Timestamped SPSC event queue.

### FM-1
- App on fm1-base: velocity keys, encoders, presets, octave, oscilloscope (~11 ms window), CPU load, save,
  MIDI in USB/TRS, MIDI out USB, voice shedding. Code split into `src/`.
- Measured on the device: 4 % idle, ~5 % per voice, 26 % worst case.
- Manual and landing page for the fm1-base site; screenshots generated by a simulator script.

### Computer
- Desktop app for Windows / Linux / macOS (miniaudio; WinMM and ALSA MIDI; computer keyboard; offline render).
- C API with a tested example; PC simulator (demo, sweep, benchmark).
- Daisy Seed and Teensy templates (untested).

### Tooling
- 11 automatic tests; CI building the release firmware, browser emulator, web-installer site, desktop apps and
  releases (nightly, preview, tags).
- Automatic Windows install (WSL, build, Python 3.12, flash), WSL scripts, `scripts/update-prebuilt.sh`.
- `prebuilt/` with the firmware, installer, desktop apps and site.
- Documentation: 16 documents in English (`docs/_EN`) and French (`docs/_FR`).
