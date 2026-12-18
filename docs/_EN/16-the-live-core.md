# 16 — The Live Core: loops, CAPTURE, scenes, Creative Engine

The Live Core (`core/live/`) is what makes OpenVALive an instrument rather than a synth. It is portable C99
with no allocation and no C library. The same code runs on the FM-1, in the desktop app, in the browser emulator
and in the tests. This page explains how it works and how to use it in your own host.

## The pieces

| File | Job |
|---|---|
| `live_types.h` | time units (96 ticks per quarter note), notes, patterns, a tiny random generator |
| `clock.c` | the master clock: internal tempo or MIDI clock in, a free-running counter for CAPTURE |
| `pattern.c` | a loop: up to 96 notes sorted by time, 1 step to 12 bars |
| `live.c` | tracks, transport, the sequencer and the mix (the render) |
| `live_record.c` | REC (overdub) and CAPTURE |
| `live_history.c` | undo / redo, clear, Creative Engine and Euclid on a track |
| `live_scenes.c` | scenes, Morph, hold overrides, stutter |
| `live_motion.c` | the motion lanes: a bar of 1/16 values per track, played in time as the engine's MOTION source |
| `live_cmd.c` | commands from the event queue; the MIDI front door (`ols_live_input`) |
| `creative.c` | the Creative Engine: pure functions on a pattern |
| `project.c` | a whole live set as bytes (flash, file), with a CRC |
| `midi_in.c`, `event_queue.h` | MIDI parser, lock-free queue between the UI and the audio |

Engines (`core/engines/`) plug in through `engine.h`. `bank.h` lists every sound (17 synth presets, 3 drum kits)
and switches a track between the VA engine and the drum engine.

## Time, to the sample

A tick is 1/96 of a quarter note (5.2 ms at 120 BPM). The renderer asks the clock how many samples remain until
the next tick and cuts its block there. The notes of that tick start on their exact sample, whatever the
platform's block size (256 on the FM-1, 512 on a PC). The test `test_sample_accurate_notes` checks this to the
sample.

The control rate of the VA engine (every 32 samples) carries over between calls. A block cut at any point sounds
bit-for-bit the same as one call (`test_va_split_render`).

Swing moves the off-beat 16ths later, by up to two thirds of a step. Each note can also have a **chance**
(0–100 %, rolled once per pass) and a **ratchet** (2–4 quick hits inside its length).

MIDI clock in (24 pulses per quarter = 4 ticks each) plays smoothly between pulses at the measured tempo, and
catches up if it falls behind. MIDI clock out sends a pulse every 4 ticks, plus start and stop; with the transport
stopped the pulses go on at the tempo (on the free-running counter), so a machine shows the tempo before START.

**Motion lanes** (`live_motion.c`): each track has four lanes of 16 values (one per 1/16 of a bar, round and round),
each aimed at a destination of its engine (`motion_dst`, va: `VA_DST_*`). At each step the transport reaches, a lane's
value goes to the engine's `motion_lane(dst, v)`: it rides on the sound there, 0.5 = none, as a matrix slot at half
depth would (CUTOFF ±30 semitones), without changing the sound. A lane aimed at 0 is the engine's `motion`, the VA's
MOTION source (the one lane of projects version 2). `LIVE_MOTION_WRITE` (target, b = the lane, id = its destination,
v) gives the lane's step playing now the value (a lane off, or aimed elsewhere, starts flat at it), heard at once;
`LIVE_MOTION_CLEAR` (b = 0 all, lane + 1 one) switches lanes off and gives their destinations back. Stopped, a lane
keeps its last value. Projects version 3 keep the four lanes and their destinations.

## Undo per track, loops on the grid

- **Undo / redo per track**: the 8-step history is shared, but each step knows its track. A track's UNDO takes its own
  newest step and leaves the other tracks alone; `OLS_TRACK_ALL` takes the newest step of any track
  (`ols_live_undo_track`, `LIVE_UNDO` with a target).
- **Mutes on the bar**: `LIVE_MUTE_TOGGLE` mutes at once; unmuted while playing, the track comes back on the next bar
  (`unmute_bar`; toggled again before it: it stays out; stopped: at once).
- **Loops (stutter) per track**: a loop runs on one track or on all (`ols_live_stutter_track`). A new length while
  one runs on the same tracks divides it again, as a DJ loop does: the same start, the playhead going on in it (past
  the new length: back to its start). Let go, it stops on the next 1/16 (no note cut in its middle) and the music is
  back where it is in time, with the bar and the MIDI clock (a DJ "slip"); `id = 1`: at once (panic).

## REC and CAPTURE

- **REC** (overdub): a note enters the loop when its key is released, with its real length and its timing as
  played; the take plays back as you played it while it runs. A whole take (REC on to REC off) is one undo step.
- **QUANTIZE** (`L->quantize`: `OLS_QUANT_OFF`, `OLS_QUANT_16`, `OLS_QUANT_AUTO`, the default; `L->quant_force`,
  0..100 %, 60 by default; `LIVE_QUANTIZE` b = the mode, id = the force): when a take ends (REC off, the punch let
  go, STOP, CAPTURE), its notes are recalled to the grid, in two steps:
  1. the take's first note goes on the nearest 16th, and the whole take moves as much: the gaps between the notes
     stay as played;
  2. each note goes FORCE % of the way to its own grid line (0 %: as played, 100 %: on the grid). A note a third of
     a step or more from it (a triplet, a push) stays where it is; a flam (two hits within 5 ticks, 26 ms at
     120 BPM) moves as one, and so does a slide (hits each less than 9 ticks after the last: a glissando across
     the keys keeps the rhythm it was played with). A hit never lands on or before the one before it, and a note
     never lasts into the next one of its pitch (very short, close notes stay clean).

  AUTO also finds rolls: two hits or more (a fast double too), each less than 3/4 of a 16th after the last; their grid is the 32nd or
  the 16th triplet, whichever their pace is nearer. 1/16 keeps the 16th everywhere. The take's notes carry a mark
  (`chance`'s top bit) until it ends, so the notes already in the loop never move. The host keeps QUANTIZE and its
  force (OPTION CONTROL on the FM-1 and the SMK-37): a live set does not change them.
- **CAPTURE**: the last 128 notes are always kept, recording or not, transport running or not. CAPTURE walks back
  from the newest note of the selected track and stops at a silence of 1.5 bars, or at 8 bars. It rounds the
  length to 1, 2, 4 or 8 bars, then:
  - if the transport **ran**, the notes keep their place in the bars;
  - if it was **stopped**, the first note becomes the downbeat and the transport starts at the point of the
    phrase where you are now. The loop carries on in time with your playing.
- **A take** (`LIVE_LOOP_MARK` at the press, `LIVE_CAPTURE_ARM`, then `LIVE_CAPTURE` with b = 1; EDIT tapped on the
  FM-1 and the SMK-37, `live_record.c`): bar line to bar line.
  - It starts on the bar line nearest the press, half a bar either side: late in a bar, the next "1"; early in a
    bar, that bar's "1", and what was played since is in (the ring keeps it). A note an 8th or less before the "1"
    is on it (a pickup).
  - It ends on the bar line nearest the press that ends it (EDIT, another line, a menu button). A bar line still to
    come: the take runs to it (the bar being played is finished). A press just after a bar line: it ends on it, and
    the notes played since are the loop's next round, from its start.
  - Any length, 1 to 12 whole bars (12 end it by itself). `el_len` is its length so far (the bar being played
    counts), `el_ref` the track's loop (an empty track: the longest that plays) for the guides the screen shows.
  - Its "1" is the bar it started on: the loop's tick 0, at the left of the track line, wherever the take started
    (`pat.phase`, whole bars: the transport's tick where a round starts, mod the length; a live set keeps it).
  - The empty tracks take its length and its "1" (the first loop sets them all); a track with notes keeps its own.
  - No note: nothing done. One undo step. `el_seq` counts the takes ended, `el_done` says how (1 a loop, 2 nothing).
- **GRAB** (`LIVE_CAPTURE` with b = 2, after `LIVE_LOOP_MARK`; EDIT held 0.4 s): a take made after the fact. The
  phrase just played on the selected track (back to a silence of a bar, 12 bars at most) becomes the loop, from the
  bar line at its first note (a pickup an 8th before counts) to the bar line nearest the press, as above. Stopped:
  the last phrase (CAPTURE b = 0).

## Undo

The history is one ring of 8 steps. Undo **swaps** the saved pattern with the track's pattern, so the same slot
then holds what redo needs: 8 × 0.8 KB in all. These gestures save a step: a REC take, CAPTURE, CLEAR, a length
change, every Creative Engine gesture and Euclid.

## Scenes, Morph, hold effects

- A **scene** stores every parameter of every track (16-bit), the mutes and each track's engine kind.
- **Morph** (0..1) between two scenes: continuous parameters are interpolated and switches (waveform, mode)
  flip half-way; the mutes stay as the player left them (a scene change's cross-fade, XFADE, takes the new scene's
  mutes half-way). Engines smooth every parameter change (5 ms), so Morph never clicks. A track whose engine kind
  changed since the scene was stored is left alone.
- **Overrides** are named by **role** (`OLS_ROLE_CUTOFF`, `_DRIVE`, `_DELAY_MIX`...). "Filter shut on every
  track" therefore works on synths and drums, and skips an engine without that role. Releasing an override
  restores the value it found.
- **Stutter** repeats the slice just heard (1 bar..1/32) on every track. On release, the music is where it would have
  been, like a beat repeat.

## The Creative Engine

Never start from an empty grid: play something, then reshape it. Every operation keeps the material of the loop
(its pitches, velocities and groove). `amount` 0..1 sets the strength; on the FM-1 it comes from key velocity.

| Gesture | What it does |
|---|---|
| MUTATE | moves some notes to other pitches of the loop, accents/ghosts, a step earlier/later (never the downbeat) |
| HUMANIZE | ±6 ticks and ±18 velocity at most |
| FILL | adds notes in empty steps, from the loop's pitches, more likely towards the end |
| SIMPLIFY | removes the weakest notes (off-beat and quiet first), never empties the loop |
| ROTATE, REVERSE, TRANSPOSE | shift by steps, play backwards, semitones / octaves |
| EXPAND / CONTRACT | twice as long and slow / half as long and fast (they undo each other) |
| CHANCE | off-beat notes get a probability; beats always play |
| RATCHET | some notes become 2–4 quick hits |
| EUCLID | k hits spread over n steps (3/8 = tresillo), on the last note played |

All of them are pure functions (`creative.h`) and are tested for order, range and identities
(`rotate +3 −3`, `reverse` twice, `expand` + `contract`).

## Live sets (projects)

`ols_project_save` writes "OLSP" version 4: tempo, swing, quantize (a bit for older readers, not read back), then per track the mute, gain, engine kind
(the loop's phase in whole bars above it), every parameter and the loop, then the scenes, then the motion lanes (per
track: a bit a lane, then each lane on: its destination and its 16 steps), and a CRC-32 at the end. Versions 1 to 3
still load (3 without the phase, 2 with one lane, 1 without the lanes). `ols_project_load` checks everything
before it changes anything. A set made with fewer parameters (0.1's 40) loads what fits. On the FM-1 a set takes
two flash objects. On the desktop it is the file `openvalive.set`.

## Using it in your own host

```c
ols_live_t live;                 /* ~16 KB, no allocation */
engine_va_t va[4]; engine_drum_t drum[4]; ols_slot_t slot[4];
ols_engine_t eng[4];
for (int t = 0; t < 4; t++) {
    engine_va_init(&va[t], delay_ram[t], DELAY_LEN);
    engine_drum_init(&drum[t]);
    slot[t].va = &va[t]; slot[t].drum = &drum[t];
    eng[t] = ols_slot_engine(&slot[t], OLS_KIND_VA);
}
ols_live_init(&live, eng, 4, sample_rate);
ols_bank_attach(&live, slot);
ols_bank_select(&live, slot, 3, OLS_SOUND_FIRST_DRUM);      /* track 4: DRUMS 808 */

/* audio thread */
while (evq_pop(&queue, &e)) ols_live_apply_event(&live, &e);
ols_live_render(&live, left, right, frames);

/* UI thread: never touch `live`, send commands */
push(EV_LIVE, LIVE_CAPTURE, ...);
```

The rule is the same as for engines. Only the audio side changes the Live Core. The UI sends `EV_LIVE` commands
through the queue and only reads the state to draw it.

## CPU

| Case | Cost (PC benchmark, relative to one synth voice) |
|---|---|
| a silent track | almost nothing: an engine with no voice and no tail sleeps |
| four idle tracks | about one eighth of a 4-voice pad |
| the Live Core itself (clock, sequencer, mix) | a few % of a voice |

On the FM-1, a synth voice costs about 5 % of the CPU. Four busy tracks are kept under budget by the voice
limits (4 + 1 + 2 + 4 = 11). Above 90 %, the busiest track drops a voice.
