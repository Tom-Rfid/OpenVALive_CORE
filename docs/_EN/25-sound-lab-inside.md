# 25 — The sound lab, inside: compiling, the emulator, how it all links

How the lab is made and how to make it again: the software, compiling the engine for the browser, the page, the FM-1
emulator, and how the two talk. To use it: [24 — The sound lab](24-sound-lab.md).

## 1. The pieces

```
 OpenVALive_CORE (MIT)                                  OpenVALive_FM-1 (MIT) + fm1-base (MPL-2.0)
 ┌───────────────────────────────────────┐            ┌──────────────────────────────────────────┐
 │ core/engines/va, drum, core/api       │            │ targets/fm1: the FM-1's app (va/app)     │
 │   │  emcc                              │            │   │  fm1-base tools/build.py --web         │
 │   ▼                                    │            │   ▼                                      │
 │ tools/sound_lab/ova_web.c ─► ova.wasm  │            │ build/emu/app.wasm  + page, worklet      │
 │   │  build.py (base64 in the page)     │            │ + web.c, web/emu/app.js, app_worklet.js  │
 │   ▼                                    │            │   (the dev sounds)                       │
 │ site/index.html  (the lab)  ──────────── BroadcastChannel "openvalive-dev-sounds" ──►  emu/      │
 └───────────────────────────────────────┘     or a .json file             └──────────────────────┘
```

| Piece | Where | Licence |
|---|---|---|
| The lab's engine (`ova_web.c`) | CORE `tools/sound_lab/` | MIT |
| The lab's page (`lab.html` → `site/index.html`) | CORE `tools/sound_lab/` | MIT |
| Dev sounds in the engines | CORE `core/engines/va/engine_va_presets.c`, `core/engines/drum/engine_drum.c` | MIT |
| Dev sounds in the app | CORE `app/src/dev_sounds.c` | MIT |
| The emulator's exports and its page part | FM-1 `targets/fm1/web.c`, `targets/fm1/web/emu/` | MIT |
| The emulator itself (simulator, page, worklet) | fm1-base `web/emu/`, `host/` | MPL-2.0 |

No GPL in CORE: the lab and the dev sounds are MIT code written for OpenVALive.

## 2. The software

| Software | For | Version used |
|---|---|---|
| Emscripten (`emcc`) | C to WebAssembly: the lab's engine, the emulator | 3.1.6 (Ubuntu package) here; the FM-1's CI takes 3.1.74 |
| Python 3 | `build.py`, `tools/sounds_conf.py`, fm1-base `tools/build.py` | 3.11 and later |
| fm1-base | the FM-1 simulator and its build tool | `git clone --recursive https://github.com/charlesvestal/fm1-base` |
| a recent browser | the page (Web Audio, WebAssembly, BroadcastChannel) | Chrome, Edge, Firefox, Safari |
| Playwright (optional) | testing the pages without a screen | Python `playwright` |

No Node, no npm, no framework: the page is one HTML file with its JavaScript.

**Emscripten too old for fm1-base.** fm1-base passes `-sSTACK_SIZE=…`, a setting versions before 3.1.25 called
`TOTAL_STACK`. With the Ubuntu package (3.1.6), a small `emcc` script ahead in the `PATH` renames it and calls the real
`emcc`:

```python
#!/usr/bin/env python3
# emcc 3.1.6 for fm1-base: renames the settings whose name changed
import os, sys
a = [x.replace('STACK_SIZE=', 'TOTAL_STACK=') if 'STACK_SIZE=' in x and 'ASYNCIFY' not in x else x for x in sys.argv[1:]]
os.execv('/usr/bin/emcc', ['emcc'] + a)
```

With Emscripten 3.1.74 (emsdk, as the CI) none is needed.

## 3. The lab's engine in WebAssembly

`tools/sound_lab/ova_web.c` is a small C file that puts together, in one module:

- the **VA engine** through the C API (`core/api/ols_synth.c`, which takes `core/live/midi_in.c` along);
- the **drum engine** (`core/engines/drum`);
- the **keyboard's reverb**: the same network as `reverb_render` in `app/src/app_audio.c` (four damped combs, two
  all-passes a side, run at half the rate), in floats;
- the **candidates**: functions that lay their settings over `INIT` (`aqua2()`, `acid()`, `aqua1()`).

What it exports, and the page calls:

| Export | Job |
|---|---|
| `ova_init(sr)` | starts the engines at the sound card's rate; the delay as long as the FM-1's (371 ms) |
| `ova_load(n)` | loads a sound: 0..191 synth, 192.. kits, 300.. candidates |
| `ova_note(note, vel)` | a note (velocity 0: released) |
| `ova_render(n)` | n samples (512 at most) into `ova_left()` / `ova_right()` |
| `ova_pcount()`, `ova_pname(id)`, `ova_pget(id)`, `ova_pset(id, v)` | every parameter of the sound loaded (VA or kit) |
| `ova_choices(id)`, `ova_choice(id, i)` | a parameter's named choices, as the SOUND EDIT page (`app/src/sound_edit.c`) |
| `ova_init_value(id)` | `INIT`'s value, to write the C table |
| `ova_reverb(level, hall)` | the keyboard's reverb |
| `ova_name(n)`, `ova_count()` | a sound's name, the number of synth sounds |

The compile (what `build.py` runs, from CORE's root):

```bash
emcc -O3 -I. -Icore/api -DOLS_VA_BUILT='"tools/sound_lab/build/va_all.h"' --no-entry \
     -s STANDALONE_WASM=1 -s ERROR_ON_UNDEFINED_SYMBOLS=1 -s INITIAL_MEMORY=4194304 -s TOTAL_STACK=65536 \
     tools/sound_lab/ova_web.c core/api/ols_synth.c core/live/midi_in.c core/dsp/dsp_runtime.c \
     core/engines/va/*.c core/engines/drum/*.c -o tools/sound_lab/build/ova.wasm
```

- `--no-entry` and `STANDALONE_WASM`: a module with no `main` and no Emscripten JavaScript. It imports nothing; the
  page instantiates it itself with `WebAssembly.instantiate`.
- `va_all.h`: `va_built.h` with every sound at 1, so the lab has every sound, even those a firmware leaves out
  (`sounds.conf`).
- About 55 KB. Ten seconds of sound take a few tens of milliseconds.

## 4. The lab's page

`lab.html` is the template. `build.py` replaces marks in it:

| Mark | Replaced by |
|---|---|
| `__WASM__` | `ova.wasm` in base64: the page needs no other file |
| `__ROWS__` | the sounds: their family in `sounds.conf` and `profiles/kids/sounds.conf`, their version (`catalog.json`), their demo |
| `__FAM__` | the families' order, normal and kids |
| `__VA_ENUM__`, `__DR_ENUM__` | the parameters' C names (`VA_P_*`, `DR_P_*`), read from `engine_va.h` and `engine_drum.h` |
| `__CORE__` | CORE's `git describe` |

How the page plays:

- **Sound.** A 1024-sample `ScriptProcessorNode` calls `ova_render`. It works everywhere, even opened as a local file,
  with no server and no second file (an AudioWorklet would need a separate file and a server).
- **Demo.** The phrases are those of the listening files. Notes land to the sample: rendering is cut exactly at each
  note.
- **Measures.** Peak and RMS are computed on what the engine renders; the spectrum comes from an `AnalyserNode`.
- **Curves.** The filter is the exact response of a 2-pole state-variable filter with the engine's damping
  (`k = 2 − 1.96 × reso`, `core/dsp/svf.h`); the envelopes come from the engine's times (`engine_va_params.c`: 1 ms to
  8 s, exponential).
- **Kept settings.** `localStorage`, one key per sound (`ovalab:<number>`): only the changed parameters.

`catalog.json` says which version brought each sound and which demo suits it. A sound missing from it shows in pink
(new). For a new sound, add its line.

```bash
python3 tools/sound_lab/build.py                                  # -> tools/sound_lab/site/index.html
python3 tools/sound_lab/build.py --emu ../OpenVALive_FM-1/targets/fm1/build/emu   # + the emulator in site/emu/
```

`site/index.html` is in the repository: it opens without compiling anything. Make it again after a change of sound,
parameter or `sounds.conf`.

## 5. The FM-1 emulator

The emulator comes from fm1-base. Its build tool compiles **the whole FM-1 app** (the same `app.c`, `va/app`,
`va/core`) against a simulated FM-1 (`host/plat_host.c`), to WebAssembly. The page draws the screen, buttons and keys;
sound runs in an AudioWorklet.

```bash
cd OpenVALive_FM-1
python3 ~/fm1-base/tools/build.py targets/fm1 --web      # -> targets/fm1/build/emu/ (app.wasm, page, worklet)
cd targets/fm1/build && python3 -m http.server 8000      # then http://localhost:8000/emu/
```

What the FM-1 adds to it for dev sounds:

| File (FM-1 repository) | Job |
|---|---|
| `targets/fm1/fm1.toml`: `web_cflags = ["-DOLS_DEV_SOUNDS"]` | dev sounds compiled **only** for the emulator |
| `targets/fm1/app.h`: `#define APP_WEB` | fm1-base then includes `targets/fm1/web.c` in the emulator |
| `targets/fm1/web.c` | the exports: `web_dev_sound(sound, id, value)`, `web_dev_forget(sound)`, `web_dev_apply()` |
| `targets/fm1/web/emu/app_worklet.js` | worklet side: takes the page's dev sounds and calls the exports |
| `targets/fm1/web/emu/app.js` | page side: listens to the lab, loads a `.json`, keeps the dev sounds, the **Dev sounds** and **Forget dev sounds** buttons |

The kids target (`targets/fm1-kids`, made by `scripts/profile.sh kids`) takes these files too: its emulator has the
same dev sounds. In the lab it is served in `emu-kids/`, its saved settings kept apart from the normal emulator's
(`build.py` renames their keys).

fm1-base picks these files up by itself: `app.js` and `app_worklet.js` in a target's `web/emu/` folder become the app's
own part of the page and of the worklet.

### The SMK-37 emulator

It lives in the SMK-37 repository (GPL-3.0), `targets/smk37/web/`:

| File | Job |
|---|---|
| `smk_web.c` | the SMK-37's app (`smk37_app.c`, the Live Core, the engines) on a fake SDK and panel, as the host test (`tests/host_test.c`); its exports: the panel (`web_key`, `web_pad`, `web_enc`, `web_fader`, `web_buttons`), the sound (`web_render`, which also runs the control loop once a millisecond of sound), the screen, the LEDs, the pads, the flash, and the dev sounds (`web_dev_*`) |
| `worklet.js` | the AudioWorklet: the sound, and ~30 times a second the screen, the lights and the flash sectors written |
| `index.html` | the panel: Felucca SMK's SMK-37 simulator (Chance Roth, GPL-3.0) as FMini-1 (Guilherme Ruppert, GPL-3.0) restyled it, with OpenVALive's labels and wiring; the dev sounds as on the FM-1 |

`python3 targets/smk37/build.py --web [--profile kids]` (emcc, with smk37_open and fm1-base) → `targets/smk37/build/web/`
(`web-kids/`). The SMK-37's CI builds it at each push, tests it (`tests/emu_test.mjs`) and, on `main`, puts it on the
site: `tom-rfid.github.io/OpenVALive_SMK-37/emu/` and `/emu-kids/`.

## 6. A dev sound's path through the firmware's code

```
lab: a slider moves
  └─ localStorage ovalab:<sound> = { id: value, ... }
  └─ BroadcastChannel "openvalive-dev-sounds": { format, sounds: { "<sound>": { name, params: { "<id>": v } } } }
emulator, page (app.js)
  └─ keeps it all (localStorage "openvalive-dev-sounds"), sends only the sounds that changed
  └─ node.port.postMessage({ type: "app", dev: { sounds } })
emulator, worklet (app_worklet.js)
  └─ per sound: web_dev_forget(sound), then web_dev_sound(sound, id, v) per parameter, then web_dev_apply()
app (va/app/src/dev_sounds.c, built with PLAT_WEB and OLS_DEV_SOUNDS)
  └─ app_dev_sound: engine_va_dev_set (synth) or engine_drum_dev_set (kit); marks the sound
  └─ app_dev_apply: send_preset(track, sound) for each track playing a marked sound, and for A
engines (core/engines, OLS_DEV_SOUNDS)
  └─ engine_va_load_preset: INIT, then the sound's changes, then the dev changes
  └─ engine_drum_load_kit: the 808, then the kit, then the dev changes
```

To remember:

- **Nothing in the firmware.** Without `OLS_DEV_SOUNDS` the tables and functions do not exist. The FM-1 and SMK-37
  firmware are built without it: their code does not change.
- **The firmware is not rebuilt** for a sound: the sound's table stays the firmware's, the changes are laid over it at
  each load.
- **A sound is reloaded** the normal way (`send_preset`, the `EV_PRESET` event): its notes stop, and the knobs turned on
  that track and not saved go back to the sound.
- **By number.** Sounds and parameters are given by number. Sound numbers never move (`bank.h`); parameter numbers
  change if one is added in the middle of an enum: the lab and the emulator must come from the same CORE.
- `tests/dev_sounds_test.c` (in `make test`) checks the overlay: laid on as a sound loads, taken away, cleared, for a
  sound and a kit.

## 7. How the lab and the emulator talk

`BroadcastChannel` sends a message to every page **of the same site** open in **the same browser**. The lab sends on
the `openvalive-dev-sounds` channel, the emulator listens. So they must be served together:

| Where | The lab | The emulator | They talk? |
|---|---|---|---|
| the "Labo de sons" artifact | `index.html` | `emu/`, shown inside the lab's page | yes (in a new tab the browser may partition them: use the emulator shown in the page) |
| GitHub Pages | `tom-rfid.github.io/OpenVALive_CORE/lab/` (CORE's CI, `ci.yml`, at each push to `main`) | `tom-rfid.github.io/OpenVALive_FM-1/emu/` and `/emu-kids/` (the FM-1's CI, `build.yml`) | yes: two repositories, but one site (`tom-rfid.github.io`) to the browser |
| a folder served locally | `site/index.html` | `site/emu/` (`build.py --emu …`) | yes: `cd tools/sound_lab/site && python3 -m http.server 8000` |
| the lab as a file, the emulator online | `file://…` | `tom-rfid.github.io/…/emu/` | no: use the `.json` |

The `.json` file holds the same as the message: save it in the lab, load it with the emulator's **Dev sounds** button.

## 8. Everything from scratch

```bash
# the repositories, side by side
git clone -b sound-lab --recursive https://github.com/Tom-Rfid/OpenVALive_FM-1
git clone --recursive https://github.com/charlesvestal/fm1-base ~/fm1-base
cd OpenVALive_FM-1

# 1. the emulator, with dev sounds
python3 ~/fm1-base/tools/build.py targets/fm1 --web

# 1b. the kids emulator (its folder made by scripts/profile.sh)
sh scripts/profile.sh kids && python3 ~/fm1-base/tools/build.py targets/fm1-kids --web

# 2. the lab (in the va/ submodule's CORE), with both emulators next to it
python3 va/tools/sound_lab/build.py --emu targets/fm1/build/emu --emu-kids targets/fm1-kids/build/emu

# 3. both, served together
cd va/tools/sound_lab/site && python3 -m http.server 8000
# lab: http://localhost:8000/      emulator: http://localhost:8000/emu/

# 4. the tests
cd ../../.. && make test                                       # CORE (in va/)
cd .. && FM1_BASE=~/fm1-base sh tests/run_tests.sh             # FM-1
```

## 9. Pitfalls

- **Table names.** The FM-1 builds the whole DSP in one file (`ols_dsp.c`). Two `static`s of the same name in two
  engines collide there: the dev sounds' are `va_dev_*` and `dr_dev_*`.
- **Ubuntu's Emscripten package** is too old for fm1-base: the script of part 2, or emsdk.
- **Opening the emulator as a file** does not work: WebAssembly in a worklet needs an HTTP server. The lab alone opens
  as a file.
- **The first time**, the emulator waits for **Switch on** (the browser starts no sound without a click). Kept dev
  sounds go out as soon as it starts.
- **The missing `reader/words.js`** (a 404 in the console) is normal: it is the screen reader's voice, absent without
  fm1-reader.
