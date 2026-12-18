# 19 — FM-1 ↔ SMK-37: the controls side by side

The shared app (`app/`) is written for the FM-1's panel; the SMK-37 maps its own controls onto it
(`targets/smk37/smk37_app.c` in OpenVALive_SMK-37: `BUTTON_MAP`, `ENCODER_MAP`, `smk_screen_key`, the pads).
**Rule:** a gesture added to the app is added here, and checked on both (FM-1 simulator script, SMK-37 host test).
Same behaviour on both; the SMK-37 only adds what it has more (pads, faders, wheels, pedal, more keys).

## Buttons (same names on both panels)

| App button | FM-1 | SMK-37 | Alone | Held (layer) |
|---|---|---|---|---|
| `B_FX` (`BTN_PAGES`) | FX | FX | next knob page (MAP CONTROL's order; **DIST** in green, on a synth line or A, comes after USER) | white keys 1–8: that page at once (SOUND, MOOD, LIVE, SETUP, USER, DIST, EQ — DRUM EQ on a drum track —, MOVE), the one shown lit; valid on release: 1st black key the wheel BEND / PAN (SMK-37), 3rd black key **FX RESET** (the line as made: its effects off, unmuted, octave 0, level at unity; "FX RESET T1") |
| `B_SEL` (`BTN_TRACKS`, `BTN_VALIDATE`) | SEL | NOTE REPEAT | takes a waiting sound | tracks layer: mutes 1–4 and **MO** (MUTE OTHERS: the selected track alone; again: the mutes as they were) at once (a track unmuted while playing blinks fast, its key and its line, until it comes back on the next bar; **2nd black key: UNMUTE ON** BAR / LP, the next bar or the start of the track's own loop, its phrase from its "1", kept with the settings), A VOL, then ROTATE < / >, REVERSE, EUCLID 3..8 (valid on release); black keys MUTE ALL, LOOP EDIT (at once), CLEAR TRACK; held + SELECT: "SWAP TRACK" / "SELECT LINE" in the title, OCT- / OCT+ give it up; blinks fast while a sound waits for it (+SEL) |
| `B_SEQ` (`BTN_PERFORM`) | SEQ | SEQ | tapped: a loop lets go | perform layer, title "∞ DIV / FILTER": loops 1–5 valid on release (1/32 by OCT+), SLICER (the selected track; OCT- / OCT+ its length) and the other effects at once, in groups: time, filters, sound, cuts |
| `B_ARP` | ARP | ARP | on A: arpeggio mode | creative layer (white keys 1–12: MUTATE HUMANIZE FILL SIMPLIFY TRANSP -1 / +1 EXPAND CONTRACT CHANCE RATCHET OCTAVE - / +); held + K1..K4, the loop playing: **MOTION REC** (that knob's lane, below); held + 1st black key: **MOTION CLEAR** |
| `B_GLO` | GLO | BT | — | scenes layer: 1–8 LOAD (an empty scene: EMPTY in red, nothing done), 9–16 SAVE (pink); a scene keeps every track's sound and the mutes, not the loops; GLO + SEL: MAP CONTROL; GLO + PLAY: chain |
| `B_HOME` | HOME | PATCH | panic | PANIC / RESTART / STOP, **FADE IN / FADE OUT** (white keys 5 / 6), **RISER 4 / 8 BARS** (white keys 9 / 10), OPTION CONTROL (white key 7), SOUNDS (white key 8), LOOP EDIT (4th black key), and on the right the quick settings: CLOCK IN (12), CLOCK OUT (13), FULL MIDI (14), DRUMS ORIGINAL / GM (15 / 16, kept at once): valid on release (set-up keys blue) |
| `B_SAVE` | SAVE | PARA | — (alone: nothing) | title "T1 SAVE SOUND" (the selected track, "A" on A); valid on release: white keys 1–8 LOAD USER 1–8 into that track, 9–16 SAVE its sound as USER 1–8, 6th black key, between LOAD 8 and SAVE 1, **SAVE ALL** (the live set: the four tracks, A, the loops, the 8 scenes, the settings; blinks when something is to be saved). The live set is also kept by itself: stopped, 3 s after the last change (not after a SAFE START until SAVE ALL) |
| `B_ENV` / `B_LFO` | ENV / LFO | SCALE / CHORD | UNDO / REDO | — |
| `B_EDIT` | EDIT | GLOBE | **tapped while playing: LOOP REC**: it starts on the bar line nearest the press (late in a bar: the next "1"; early: that bar's "1", what was played since is in; a note an 8th before the "1" is on it); the line paints green from there, its bars on the right with the next guide, a multiple of the track's loop ("3/4 BARS" orange, "4 BARS" mint: the length that fits). **EDIT again** (or a menu button, another line) ends it on the bar line nearest that press: late in a bar, the bar is finished first. Any length 1..12 bars (at 12 it ends by itself; the empty tracks take its length, the others keep theirs); no note: nothing ("NO NOTE"); "LOOP CAPTURED T1 5 BARS"; ENV undoes it. From the take armed to its end, the line's own old loop goes quiet. **Held 0.4 s: GRAB**: the phrase just played (back to a silence of a bar) becomes the loop, from the bar line at its first note to the bar line nearest the press (no take armed before; stopped: the last phrase, the transport starts with it). In a menu: the row's default; blinks while recording | LOOP EDIT: EDIT + keys = chord |
| `B_PLAY` / `B_REC` | PLAY / REC | PLAY / REC | transport / record (REC and LOOP REC only while playing) | SEL + PLAY tap tempo, SEL + REC metronome; **REC held + keys (any key, playing): PUNCH**: the track's old loop goes quiet and what the playhead passes is replaced by what you play, until REC is let go ("PUNCH DONE"; ENV undoes it; REC then does not toggle recording) **REC held + K1..K4**: MOTION REC (no punch, no record toggle); |
| `B_OCTDN` / `B_OCTUP` | OCT− / OCT+ | OCT− / OCT+ | octave; family jump; loop ×2 / ÷2 | — |
| — | — | KNOB BANK = SHIFT | — | SHIFT + K1–K4: LIVE page; SHIFT + SELECT: SOUND EDIT; SHIFT + pad (SCENES): store the scene; SHIFT + pad (CLIPS): delete the clip |
| — | — | FADER BANK | faders: levels → macros → USER | — |
| — | — | < (Bluetooth) | TAP tempo | held 0.5 s: MAP CONTROL |
| — | — | > (PAD/STEP) | pads: CLIPS → DRUMS → PERFORM → SCENES → MIDI | — |
| — | — | MODE pad (top right) | the same: a tap = the next mode (its colour) | held alone 0.4 s: the pads' map on the screen in place of the scope (letting it go keeps the mode). CLIPS: a clip pad tapped = SINGLE, again = stop, held then REC = LOOP (in time); REC + pad = record, at once |
| — | — | REC pad (bottom right) | — | REC + pad, REC let go first: record a clip / save a scene / choose the pads' drum kit |

## Knobs

| App encoder | FM-1 | SMK-37 |
|---|---|---|
| `EN_SELECT` | SELECT | encoder 1 |
| `EN_PRESET` | PRESET | encoder 2 (PRESETS) |
| `EN_K1`..`EN_K4` | K1–K4 | encoders 3–6 |
| `EN_ALGO` | ALGO (tempo) | encoder 7 (PAGE) |
| master | MASTER pot | encoder 8 |

## Keys under a layer

| | FM-1 (27 keys, F3–G5) | SMK-37 (37 keys, C3–C6) |
|---|---|---|
| layer slots 1–16 | the 16 white keys F3 … G5 | the first 16 white keys C3 … D5 |
| black keys (`BLACK_KEY[]`) | F#3 G#3 A#3 C#4 D#4 F#4 … (11) | C#3 D#3 F#3 G#3 A#3 … (the n-th black = the FM-1's n-th) |
| SEL + 1st black key: MUTE ALL | F#3 | C#3 (and the 13th playing pad in SCENES) |
| SEL + 6th white key: A VOL (valid on release) | D4 | A3 (and the 14th playing pad in SCENES) |
| SEL + 3rd black key: LOOP EDIT (at once) | A#3 | F#3 |
| SEL + 4th black key: CLEAR TRACK (valid on release) | C#4 | G#3 |
| drum PERC keys (OPTION CONTROL) | PERC 1–4: G#3 D#4 G#4 D#5 | PERC 1–6: D#3 G#3 D#4 G#4 D#5 G#5 (`APP_PERC_FIRST` / `APP_PERC_COUNT`) |
| key lights | the keys' LEDs | the screen keyboard (KEYS ON SCREEN), while a layer is held |

## Knob pages (FX, both)

SOUND → MOOD → LIVE → SETUP → USER → **DIST** (synth lines and A) → EQ → **MOVE** (synth lines and A) → DRUM EQ (drum
lines), in MAP CONTROL's order (each page can be moved or hidden there; a map saved before, OLM3 / OLM4, left in the
default order takes this one; an order of its own gets MOVE after EQ). From LIVE, DIST is 3 presses of FX away.

**FX held on A**: T1..T4 follow A's knob (LEVEL, DIST, MOOD...). FX held on a LEVEL (LIVE K4 or DIST K4): every line, A
included, goes to the same level in 5 steps. FX held on DIST: every synth track and A.

**Knob steps**: the values fall on round steps: 5 % (DRIVE, CRUSH, ENV, FX, MOOD, MORPH, SWING, PUMP, the effects), 2 %
(levels, CUTOFF, RESO, PAN), TEMPO mapped on a knob 1 BPM, EQ 1 dB. The BPM encoder: 1 BPM. The SMK-37's MASTER encoder:
1 % a step (the FM-1's MASTER is a pot). The motion lane (ARP + K) keeps 1/64.

| Page (colour) | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| **DIST** (green) | MODE: TUBE (soft, the drive of every sound before), HARD (hard clip), FOLD (wavefolder) | DRIVE | CRUSH | LEVEL (the line's, the same as LIVE K4; the sound's VOLUME stays in SOUND EDIT) |
| **MOVE** (yellow) | TYPE: TREMOLO (the level rises and falls), GATE (cut in rhythm), PSY SWEEP (a resonant filter opened and shut, the psy "wah"), PHASER, FLANGER | RATE: 1/2, 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32, on the tempo (it stays on the bar) | DEPTH (GATE: how long it stays open, 10..90 %) | MIX: 0 off (no CPU) |

Each synth track (and A) keeps its own DIST and MOVE: they are the sound's parameters (saved with it and in live sets;
a scene keeps DIST, not MOVE, which stays as it is when a scene comes back). FX held on MOVE: every synth track and A.
With DRIVE at 0 the mode changes nothing.

## The creative layer in detail (ARP held, both)

On a track, a white key is taken when ARP is let go first (mint), given up when the key is let go first; on A it acts
at once. Each gesture is one UNDO step (ENV). The **FORCE** (CREATIVE FORCE in OPTION CONTROL; shown at the right of the title on A) says how
strong a gesture is: a fixed 0–100 % (50 % at power-on), or VEL (as hard as the key is hit).

| Key | Gesture | What the FORCE does |
|---|---|---|
| 1 MUT | MUTATE: some notes move to other pitches of the loop, velocities and steps nudged | how many |
| 2 HUM | HUMANIZE: small timing and velocity variations | how much |
| 3 FIL | FILL: notes added in the gaps, louder towards the end | how many |
| 4 SMP | SIMPLIFY: the weakest notes (quiet, off-beat) go first, the downbeats stay | how many |
| 5 / 6 RO< RO> | ROTATE: the loop shifted one step left / right | — |
| 7 REV | REVERSE | — |
| 8 / 9 T-1 T+1 | TRANSPOSE one semitone down / up | — |
| 10 EXP / 11 CON | EXPAND (twice as long, twice as slow) / CONTRACT (half) | — |
| 12 CHA | CHANCE: the off-beat notes get a probability (100 % down to 40 % at full FORCE), the beats always play | how low; **0 %: every note plays again** |
| 13 RAT | RATCHET: some notes become 2–4 quick hits | how many (up to 40 % of the notes); **0 %: every ratchet removed** |
| 14 / 15 O- O+ | OCTAVE down / up | — |
| 1st black MCL | MOTION CLEAR: the selected track's motion lane off | — |

**The motion lanes** (ARP or REC held + K1..K4, the loop playing): four per synth track, one per knob, each a bar of
1/16 values round and round. While the button is held, each step the playhead passes takes the knob's value: turn it
during a bar and the movement plays again on every bar. Each knob's lane acts where **MOTION K1..K4** (OPTION CONTROL)
says: CUTOFF, RESO, DELAY, PW at first, or PITCH, OSC2, LEVEL, MIX, F.ENV, the LFO rates. It rides on the sound there
(50 % = no change, "MOTION CUTOFF +20%"), the sound itself does not change and no matrix slot is taken. Held, ARP and
REC show the four lanes on the knob bars (destination in cyan, the change now). On the screen, the track's line shows
its first lane as its ground, step by step, brighter where it goes up: **cyan while playing, violet stopped**.
ARP + the 1st black key (MCL) clears the track's lanes. Stopped: "PLAY TO RECORD"; on A: nothing to record into (A
keeps no loop). REC held for the knobs does not toggle recording when let go. The lanes are saved in the live set
(SAVE ALL), with their destinations; a set so full that it would not fit leaves its last lanes out.

## Fades and risers (HOME, both)

| HOME + | What |
|---|---|
| white key 5: FADE IN | from silence up over 4 bars (stopped: the music starts with it) |
| white key 6: FADE OUT | the whole mix down to silence over 8 bars, then STOP (the level back for the next PLAY) |
| white keys 9 / 10: RISER | white noise through a band-pass sweeping up and getting louder, to the bar line 4 / 8 bars on, cut on the "1" |

Again while one runs: off (the level back at once). Lit while they run. The times come from the tempo when asked.

## LOOP EDIT (HOME + 4th black key, both)

The selected track's loop as a roll (the notes, the bars, the playhead), one note chosen (yellow). **FX** goes through
three modes, named in the title (the legend at the bottom says "FX MODE"):

| Mode | SELECT | K1 | K2 / K3 / K4 | EDIT | REC |
|---|---|---|---|---|---|
| NOTE | the note before / after | its start by the 16th | length / velocity / pitch | tapped: a note a 16th after; held + keys: a chord | the note out |
| FINE | the same | its start by the 32nd | the same | the same | the same |
| BAR | the bar (a dark band) | — | — | COPY: the bar onto the next (its notes replaced; past the end, the loop grows a bar, up to 12) | QUANTIZE the whole loop (QUANT's force; QUANT OFF: to the 16th) |

The lit buttons act in LOOP EDIT (FX, SEL, ENV, LFO, PLAY, EDIT, REC); an unlit menu button leaves. **ENV / LFO**: UNDO /
REDO without leaving. **SEL held**: white keys 1–4 mute / bring back T1..T4 (stopped, or in PLAY's solo: they join the
solo), white key 5 MO (the others held quiet; again: back); SEL held + SELECT: the loop of another track; SEL tapped
alone leaves. **PLAY** from stop: this loop alone (and the tracks SEL added); playing: everything goes on. Leaving: the
mutes come back as they were when LOOP EDIT opened (an unmute on the next bar).

## Settings (OPTION CONTROL, both)

| Row | Values | What |
|---|---|---|
| PLAY MODE | **LIVE** (default) / FULL MIDI | LIVE: the keys and pads play the sounds inside (and go out on MIDI). FULL MIDI: they only send MIDI (local off), for a DAW or another synth; also SEL + 16th white key |
| DRUM KEYS | ORIGINAL / GM | the drum keys' map |
| PERC 1–4 (FM-1) / 1–6 (SMK-37) | 10 percussions | what each drum D# / G# plays |
| KEYS ON SCREEN | ON / OFF | the screen keyboard while a layer is held |
| HELP AT START | ON / OFF | after the logo, two help pages in turn every 3 s: KEY COLOURS (blue, pink, mint) and IN PLAY (EDIT tapped: FULL LOOP AT END, held: PART LIVE LOOP; REC: LIVE OVERDUB). Notes leave them up; SEL (NOTE on the SMK-37) turns them off for good (HELP AT START OFF, that press does nothing else); any other button or a knob closes them (and does its job). A logo cut short (a key, a button) skips them; after three rounds (18 s) they go by themselves |
| QUANTIZE | OFF / 1/16 / **AUTO** (default) | when a take ends (REC off, CAPTURE, STOP), its first note goes on the 16th and the whole take with it, then each note FORCE % of the way to its grid line; a note a third of a step or more away stays (triplets, pushes), a flam moves as one. AUTO: rolls (3 hits or more, closer than 3/4 of a 16th) go to the 32nd or the 16th triplet. A setting, not a live control (kept with the settings, not the live set) |
| QUANT FORCE | 0..100 % by 10, **60 %** (default) | how far each note goes: 0 % as played, 100 % on the grid. 60 %: a note played 30 ms late ends 12 ms late, in time and still played. EDIT on either row: AUTO at 60 % |
| MAX VOLUME | 20..100 % by 5, **100 %** (default) | the MASTER's ceiling: past it, turning MASTER up changes nothing (the header shows what comes out). For parents, or anyone who wants a safe level; kept with the settings (SAVE ALL, or leaving OPTION CONTROL), whatever live set is loaded. EDIT: the theme's (100 % on electro, 70 % on kids) |
| SCALE LOCK | OFF / MAJOR / MINOR / PENTA / PENTA MIN / BLUES (from C), the theme's at start (electro OFF, kids PENTA) | a synth line's key plays the scale's note at or below it: with PENTA every key sounds right with the others. Drum lines and MIDI in are not changed. Kept with the settings. EDIT: the theme's |
| CREATIVE FORCE | VEL / 0..100 % by 10, **50 %** | the creative gestures' strength (was ARP + K1); until power-off |
| DELAY TIME | **SYNC** / FREE | SYNC: every synth sound's DELAY TIME knob picks a note length at the tempo (1/32, 1/16T, 1/16, 1/8T, 1/16D, 1/8, 1/4T, 1/8D, 1/4, 1/4D, 1/2; longer than the delay can hold: the longest that fits), following the tempo; FREE: seconds, as before |
| REVERB | **OFF**, 15 .. 100 % | the master reverb (the four tracks and A, after the slicer, before the EQ); OFF costs nothing |
| LIMITER (FM-1) | OFF / **0 DB** (default) / +3 / +6 / +9 DB | the gain before the output limiter; MASTER turns red in the header while it takes more than 1 dB off |
| SPEAKER BASS (FM-1) | OFF / LOW / **MID** (default) / HIGH | without the jack, for the built-in speaker: a 130 Hz low cut, and "virtual bass" (the harmonics of the lows under 150 Hz added above the cut) so the kicks no longer saturate it. With the jack: nothing changes |
| REVERB SIZE | **ROOM** / HALL | its length and brightness |
| MOTION K1..K4 | PITCH .. DELAY; **CUTOFF, RESO, DELAY, PW** | where each knob's motion lane acts (ARP or REC held + that knob); until power-off |
| M-FLASHER MODE (SMK-37) | TURN | the chip's update mode, for M-Flasher (a backup, a restore, a firmware from any computer): PRESET turned once shows "TURN AGAIN", turned again within 3 s the keyboard leaves the instrument ("UPDATE MODE" on the screen) and waits for M-Flasher; switch it off and on to come back. Replaces SEQ + REC at power-on, which stopped the MIDI update |
| T1–T4, A NEW SOUND | SAME PAGE / a page | the knob page a new sound brings |

**MIDI clock** (HOME + white keys, valid on release): 12th **CKI** CLOCK IN (follows a MIDI clock: start, continue,
stop, the tempo measured), 13th **CKO** CLOCK OUT (24 pulses a beat and START / STOP; the pulses go on with the
transport stopped, so a machine shows the tempo before START). Both are kept by SAVE ALL (they come back at power-on).
SEL held + PRESET: MIDI IN channel, or CLOCK only (a drum machine leads without playing its notes).

## Lights

**Battery** (the header): no icon nor figure, a 3-pixel bar under the header's line, from the middle out to both sides as
it is full, between the left edge of MASTER's "100%" and as far to the left. Green, orange under 40 %, red under 15 %,
red blinking under 10 %. Plugged in (FM-1: USB; SMK-37: a computer has opened the USB MIDI port): pale yellow dashes run
out from the middle, 3 s to the ends. BPM, MASTER and CPU stay in sight over the title messages.

**A** plays every sound a track can, the drum kits included (a line like the others, without recording).

**Sound families** (SOUNDS, F1..F9): electro ACID, BASS, DRUMS, PERC, LEAD, KEYS, SOFT, FX, DARK (as before); kids SOFT (the
pianos), BASS, DRUMS, BAND, ANIMALS, MAGIC, NOEL, TOYS, CARTOON.

Buttons: **FX**, **SEL** and **SEQ** lit (SEQ blinks while an effect is latched, flickers while a loop runs);
offered but not on = dim, on = lit, a few blink fast (MUTE ALL…), nothing breathes; **EDIT** lit while playing
(blinking while recording); **SAVE** blinks while it saves (each part only if it changed; on the SMK-37 all at once,
the sound faded out a moment); something to save: SAVE + its 6th black key (SAVE ALL) blinks.
Screen keyboard (and the FM-1's keys where they can): Colours: **yellow** pressed; **violet** something on (a track playing, an effect running…); **mint** offered, not on; **pink** valid on release (let the button go first to take it: the title shows an arrow up and a push button); **mint / pink in turn** valid on release and on now (A VOL running…); **blue** the set-up screens (SOUNDS, LOOP EDIT, OPTIONS); **red** a muted track (SEL).

Key names on the screen (3 characters at most, 5x7 pixels, written top to bottom, a word read across the keys' first letters; white keys at the bottom, under the black keys, black keys at the top; a dark orange line, 2 pixels, left of each C):

| Layer | White keys 1 → 16 | Black keys |
|---|---|---|
| SEL | M/1 U/2 T/3 E/4 (MUTE) · MO · AV · RO< RO> REV · — · E3 E4 E5 (yellow) E6 E7 E8 | 1st MA · 2nd BAR / LP (UNMUTE ON, lit on LP) · 3rd LE (blue, violet key) · 4th CLR (red) |
| SEQ | L1 L2 L4 L8 L16 · SLC (violet) DLY (yellow) · FL- FL+ (orange) · DRV CRU (yellow) · BRK SOL DRM OUT (red) · OFF | — |
| GLO | 1–8, LOAD across 3–6 · 1–8, SAVE across 3–6 (yellow) | — |
| ARP | MUT HUM FIL SMP · T-1 (red) T+1 (green) · EXP CON CHA RAT · O- (red) O+ (green) | 1st MCL (red) |
| HOME | PNC · RST (green) · STP (red) · 7th OPT · 8th SND · 12th CKI · CKO · MID · ORG · GM | 4th LE |
| FX | SND MOO LIV SET USR EQ (DEQ on drums) DST, in their pages' colours | 1st PAN (SMK-37) · 3rd RST (red) |
| SAVE | 1–8, LOAD across 3–6 · 1–8, SAVE across 3–6 (yellow) | 6th ALL |
| REC | RST | — |

## Only on the SMK-37 (its own controls, nothing the FM-1 needs)

| SMK-37 | What | On the FM-1 |
|---|---|---|
| 16 pads: MODE + REC set-up pads, 14 playing pads | CLIPS (SINGLE / LOOP), DRUMS (their own kit, MIDI ch 10, rolls by pressure), LIVE 1 = PERFORM (14 effects), LIVE 2 (mutes 1–4, MUTE ALL, RESTART, CLEAR TRACK, LOOP REC, UNDO, REDO, MOD wheel's job, A VOL, loop 1/2, next knob page; REC switches LIVE 1 ↔ 2), SCENES (scenes, mutes, MUTE ALL, A VOL), MIDI (channel 16) | PERFORM, SCENES, mutes, MUTE ALL, A VOL, and LIVE 2's other gestures: the same on the keys and buttons (SEL, HOME, EDIT, ENV / LFO, FX). **CLIPS, the MIDI pads, the pad rolls, LIVE 2's one-pad layout, its MOD and 1/2 have no FM-1 equivalent** |
| 4 faders | levels, macros, USER slots (FADER BANK) | the knobs (LIVE / MOOD pages, MAP CONTROL) |
| pitch wheel, mod wheel | BEND or PAN (on A too), DRIVE (mappable; the title says "MOD DRIVE") | — |
| sustain pedal | holds the notes | — |
| MIDI OUT (TRS jack) | notes, clock | USB MIDI only |
| 10 more keys, velocity curve | C3–C6 | 27 keys F3–G5 |
| SHIFT (KNOB BANK) | SHIFT + K1–K4: LIVE page; SHIFT + SELECT: SOUND EDIT | ARP + SEL: SOUND EDIT (also on the SMK-37); LIVE page: FX pages |

## Only on the FM-1

| FM-1 | On the SMK-37 |
|---|---|
| a LED in each key (the layer's slots lit) | the screen keyboard (KEYS ON SCREEN) |
| the built-in speaker (LIMITER, SPEAKER BASS) | headphones / line out |
| MASTER pot | encoder 8 |

**Rule for what comes next:** the common functions are what the FM-1 can do (its 14 buttons, 27 keys, 6 knobs). A
new gesture first gets a place on the FM-1; when it cannot (it needs a pad, a fader, a pedal), it is SMK-37 only and
goes in the table above.
