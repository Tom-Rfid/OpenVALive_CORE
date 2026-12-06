# 12 — Forking guide

OpenVALive is meant to be forked: your own instrument on the FM-1, a different UI, a new engine, another
board. This page lists what to change so your fork builds, publishes and installs cleanly, and stays easy to
merge with upstream.

## 1. Fork and build

1. Click **Fork** on GitHub.
2. Enable Actions in your fork (Actions tab). The `tests` and `build` workflows run as they do here.
3. Enable Pages: **Settings → Pages → Build and deployment → Branch: `gh-pages`**. After the next push to `main`,
   your site (emulator + web installer + manual) is at `https://<you>.github.io/<repo>/`.

## 2. Give your firmware its own identity

In [OpenVALive_FM-1](https://github.com/Tom-Rfid/OpenVALive_FM-1)'s `targets/fm1/fm1.toml` (a firmware fork starts from a device repository; an engine or a Live Core change starts here):

| Key | Change to |
|---|---|
| `id_prefix` | **a new `FM-1_` + digits value**, unused by any other firmware. The installers use it to recognise the package; two firmwares with the same identity confuse users and update tools. |
| `name` | your firmware's name (file names, screen, splash) — also `APP_NAME` in `targets/fm1/app.h` |
| `usb_manufacturer`, `usb_product` | how the FM-1 shows up on the computer |
| `repo`, `install`, `site` | your repository and Pages URLs |
| `author`, `tagline`, `description`, `tags`, `screenshot` | your firmware's card |

Also change `SET_MAGIC` in `app/src/app_state.c` if your settings format differs, so a device that ran
OpenVALive before loads defaults instead of misreading your data.

## 3. Where to make changes

| You want to... | Change | Keep untouched if possible |
|---|---|---|
| the sounds: which ones, their order, the families, the sounds at start | `sounds.conf` (section 3b) | the sound numbers (`bank.h`) |
| a new sound engine | add `core/engines/<name>/` ([07](07-writing-an-engine.md)) | `core/dsp/` APIs |
| a different UI on the FM-1 | `app/src/ui_*.c` | `app_audio.c` (the real-time rules) |
| other knobs / MIDI CCs | `KNOB_PARAM` in `app_state.c`, `midi_in_map_cc` in `app.c` | — |
| another board | a new `targets/<board>/` or `connectors/<board>/` | `core/` |
| better DSP | `core/dsp/*` + a test in `tests/` | function names and signatures |

The more your changes live in **new files**, the easier it is to pull upstream fixes (`git pull upstream main`).

## 3b. The sounds: `sounds.conf`

`sounds.conf` (at the top of this repository) lists every sound by its name as the screen shows it, family by family:

```
[PERC]
PLUCK
~METAL        # built, hidden at start (the SOUNDS screen offers it again)
-CLICK        # not built: left out of the firmware (~190 bytes of flash each)

[START]
T1 = ACID 303
A = LEAD      # a synth sound
PADS = DRUMS 808
```

- **The order**: inside a family, the lines are PRESET's order; the families' order is OCT- / OCT+'s (F1 first).
  The nine families (ACID BASS DRUMS PERC LEAD KEYS SOFT FX DARK) keep their names; their order and their sounds are
  free, each keeps at least one sound.
- **Every sound** is in one family (with `-` if you don't want it). A drum kit with `-` is not offered (its code stays:
  the drum engine is one).
- **[START]**: the sounds at power-on (T1–T4, A, the SMK-37's pads), before any settings are saved; a setting or a line
  that holds a sound left out takes its line's sound here.
- After a change: `python3 tools/sounds_conf.py`. It stops on a mistake (a name it does not know, a sound twice or in
  no family, a family missing or with nothing built, a start sound left out) and writes `app/src/sound_conf.h` and
  `core/engines/va/va_built.h`; `tests/run_tests.sh` fails while they do not match the file.
- **A keyboard's own file**: copy `sounds.conf` into the keyboard's repository (`targets/<board>/sounds.conf`), write
  its headers there with `python3 va/tools/sounds_conf.py targets/<board>/sounds.conf --app
  targets/<board>/sound_conf.h --va targets/<board>/va_built.h`, and build with `APP_SOUND_CONF` and `OLS_VA_BUILT`
  naming them (`-DAPP_SOUND_CONF='"…/sound_conf.h"' -DOLS_VA_BUILT='"…/va_built.h"'`).
- **Sound numbers are fixed for good** (`core/engines/bank.h`): synth sounds 0–191, drum kits from 192, USER 1–8 from
  208. A new synth sound takes the next free number at the end of `va_preset_t`; the settings, the live sets and the
  USER sounds' origins never move. To add one: its table in `engine_va_presets.c`, its name, a line in `sounds.conf`,
  then `python3 tools/level_sounds.py` to set its level.

## 3c. Themes: `profiles/` (electro, kids...)

A **theme** is a firmware built for one use: the same engine, Live Core, screens and controls, with its own sounds,
boot picture and settings at start. Electro (the acid / techno sounds of the root `sounds.conf`) is the default; each
other theme is a folder under `profiles/`:

| File | What it is |
|---|---|
| `profile.h` | its name, the paths of its headers, MAX VOLUME and SCALE LOCK at start (`OLS_PROFILE_MAX_VOL`, `OLS_PROFILE_SCALE`) |
| `sounds.conf` | its sounds, as the root one, but its **own families** (1 to 9, up to 10 letters each) and only the sounds it names are built |
| `sound_conf.h`, `va_built.h` | written by `python3 tools/sounds_conf.py --profile <name>` (the tests check they match) |
| `splash.png`, `splash_data.h` | its boot picture (240 × 240) and the header `tools/make_splash_picture.py` makes from it (a palette and runs, about 14 KB); the firmware writes "KIDS  V_x.y.z" under it |
| `draw_splash.py` | (kids) draws `splash.png` from the fonts, as validated |

A theme is chosen when the firmware is built, with `OLS_PROFILE_<NAME>` (`profiles/select.h` maps it to its folder):
on the FM-1, `sh scripts/profile.sh kids` then `build.py targets/fm1-kids`; on the SMK-37, `build.py --profile kids`.
Each release has one firmware per theme. A theme's own synth sounds are added to the engine like any other (numbers
0–191 are room for all themes) and left out of the others (`-` in the root `sounds.conf`).

Settings keep the theme that saved them: installing another theme over them starts with that theme's sounds, hidden
sounds, pad kit, MAX VOLUME and SCALE LOCK; the octaves, MIDI, drum keys, EQ, USER sounds and live sets are kept.

**Kids** (`profiles/kids`): 8 families (MAGIC, ANIMALS, TOYS, BAND, SOFT, BASS, CARTOON, DRUMS), 54 sounds of which 20
are its own (SPARKLE, WAND, BUBBLES, RAINBOW, MEOW, BIRD, FROG, BEE, DUCK, TOY PIANO, XYLO, BOING, ACCORDION, TUBA,
BOUNCE BASS, FALL, SLIDE, HONK, ZIP, SPLASH: all made by the synth engine, no samples); MAX VOLUME 70 % and SCALE LOCK
PENTA at start. A new theme: a folder with `profile.h` and `sounds.conf`, one `#elif` in `profiles/select.h`, its name in
the device repositories' theme lists (tests and CI).

## 4. Rules that keep it working

- Run `FM1_BASE=~/fm1-base sh tests/run_tests.sh` before pushing; CI runs it anyway.
- Respect the `core/` rules ([CLAUDE.md](../../CLAUDE.md)): float only, no libc, no malloc, no expensive math per
  sample.
- Never block in `app_render` (it is the audio interrupt).
- Licences: your additions can be any licence compatible with MIT; keep the existing notices; don't paste GPL
  code (Felucca, Dexed) unless your fork becomes GPL ([09](09-licences.md)).

## 5. Releasing

```bash
echo 0.2.0 > VERSION
git commit -am "Release 0.2.0" && git tag v0.2.0 && git push --tags
```
CI builds and publishes the GitHub release (firmware, installer files, desktop apps, site zip) and the site.
`bash scripts/update-prebuilt.sh v0.2.0` then refreshes `prebuilt/` in the repository.

## 6. Giving back

Fixes and engines that help everyone are welcome upstream: one topic per pull request, measurements included
(CPU on the FM-1 if DSP), docs and `STATUS.md` updated. See [CONTRIBUTING](../../CONTRIBUTING.md).

## 7. Listing your firmware

fm1-base keeps a list of firmwares built on it (open an issue with its "List your firmware" form), and FM-1
firmware hubs read `firmware.json` (written by every build).
