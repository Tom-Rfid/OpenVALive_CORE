# 24 — The sound lab: hear, tweak, take a sound away

The sound lab is a web page that runs **the firmware's own engine** in the browser. Pick a sound, it plays in a loop,
and turn its parameters while it plays. When the sound is right, the page gives the C table to paste into the
firmware. Changed sounds can also be played by the FM-1 emulator, without a new firmware.

- The page: `tools/sound_lab/site/index.html`. One file: a double click opens it, no server, nothing to install.
- How it is made (compiling, the emulator, how they talk): [25 — The sound lab, inside](25-sound-lab-inside.md).

---

## Part 1 — In two minutes

1. **Open the page.** Double-click `tools/sound_lab/site/index.html`, or open the "Labo de sons OpenVALive" artifact.
2. **Pick a sound** in the left column. It is laid out like the keyboard: the families of `sounds.conf`.
   Normale / Kids switches firmware. The colour tells where the sound comes from:

   | Colour | The sound |
   |---|---|
   | grey | there since 0.0.3 |
   | blue | came with 0.1 |
   | green | came with 0.3.0 |
   | orange | changed on the studio branch |
   | pink | new on the studio branch |
   | purple | candidate: not in the firmware yet |

3. **Press Jouer (Play).** A phrase made for the sound's family loops (acid line, bass riff, beat…). The demo and the
   tempo can be changed.
4. **Turn the sliders.** The change is heard at once. A changed parameter turns orange; its little ↺ arrow puts it
   back as in the firmware.
5. **Compare.** **Original** plays the firmware's sound, without your changes. Press it again for yours.
6. **Keep it.** Your settings stay in this browser, sound by sound, even after the page is closed.
   **Revenir au son d'origine** (back to the original) clears them.
7. **Take it away.** At the bottom, **Copier la table C** (copy the C table): the sound as the firmware writes it,
   ready to paste into `core/engines/va/engine_va_presets.c`.

There is no need to understand every parameter. The spectrum and the meter show what changes; the ear decides.

---

## Part 2 — Further

### What you hear

It is the firmware's code: the same VA engine (`core/engines/va`), the same drum engine (`core/engines/drum`), the same
reverb as the keyboard (`app/src/app_audio.c`). What differs is the output:

- the sample rate is the computer's sound card's (44.1 or 48 kHz), not the FM-1's 44,117 Hz. Times and pitches stay
  right: the engine works everything out from the rate;
- the delay is as long as the FM-1's (371 ms at most). The SMK-37's is shorter: its long times stop earlier;
- the computer's headphones or speakers are not the FM-1's small speaker, which gives little bass: a bass that sounds
  good here can seem to vanish on the keyboard. In headphones the keyboard sounds as it does here.

If a sound is good here and bad on the keyboard, it is not the sound: it is the speaker, the volume or a keyboard
setting.

### The header

| Item | What it does |
|---|---|
| Jouer / Arrêter | starts or stops the looping demo |
| Démo | the phrase played; **Rien** (none) to play from the keyboard only |
| BPM | the demo's tempo |
| Original | plays the firmware's sound; press again for yours |
| Crête / RMS | the output level in dBFS: the peak (the bar turns red at 0 dB: clipping) and the RMS (the loudness heard) |

### The curves

| Curve | What it shows |
|---|---|
| Live spectrum | what comes out, from the low end (left, 20 Hz) to the top (right, 20 kHz) |
| Filter | the filter's response: its mode (LP, BP, HP, NOTCH), cutoff in Hz, Q (resonance). In grey, where the filter goes at the top of its envelope |
| Amp envelope | attack, decay, sustain, release, with the real times |
| Filter envelope | the same for the filter; orange when it goes down (negative amount), with its range in semitones |

The envelopes are drawn from the engine's real times; the exact shape of the decays is approximate.

### The parameters

Every parameter of the sound, those of the keyboard's SOUND EDIT page, grouped by block. Each line gives:

- the name as the keyboard shows it (hover it for the C name, `VA_P_CUTOFF` for instance);
- the slider, or a list for a choice (waveform, filter mode, modulation source and destination…);
- the value as the keyboard shows it (0 to 100, or -100 to +100 for the bipolar parameters);
- the real unit where there is one:

| Parameter | Unit | Scale |
|---|---|---|
| attacks, decays, releases | ms, s | 1 ms to 8 s, exponential |
| Cutoff | Hz | note 20 + 115 × value, about 26 Hz to 20 kHz |
| FEnvAmt | semitones | ±72 (6 octaves) |
| L1Rate, L2Rate | Hz | 0.05 to 30 Hz |
| PhsRate | Hz | 0.03 to 6 Hz |
| Glide | ms | off under 1 %, then 5 ms to 2 s |
| DlyTime | ms | 20 to 371 ms |
| Osc2Crs, Osc2Fin | semitones, cents | ±24 semitones, ±50 cents |

The **Delay** block also holds the keyboard's **reverb**: its level (0 to 7) and size (ROOM, HALL). On the keyboard it
is a global setting, not part of the sound, so it goes neither into the C table nor to the emulator.

For a drum kit the blocks are the kit's: kick, snare, hats, clap and toms, levels, and the kit's output (filter,
drive, bass, treble, volume).

### The page's keyboard

Click the keys, or type on the computer's keyboard: Q S D F G H J K for the white keys, Z E T Y U for the black ones
(AZERTY), W and X for an octave down and up. Choose the **Rien** demo to hear the sound alone.

### The C table

The page writes the sound as `engine_va_presets.c` expects it: only the parameters that differ from `INIT`, in
`static const va_change_t NAME[] = { {VA_P_X, Q(v)}, ... };`. The name comes from the field above it; change it for a
new sound. For a kit the page gives every value of the kit, one per parameter: a kit is written as a `kit_xxx()`
function in `engine_drum.c`.

To put a sound into the firmware:

1. paste the table into `engine_va_presets.c` (in place of the old one for an existing sound);
2. for a new sound: its name in the enum of `engine_va.h` (just before `VA_PRESET_COUNT`), in `VA_PRESET_NAMES`, in
   `PRESET_CHANGES`, in `sounds.conf`, then `python3 tools/sounds_conf.py`;
3. give it a class in `tools/levels/classes.py` and set its level with
   `python3 tools/levels/level_all.py --apply "NAME"` ([doc 23](23-sound-levels.md));
4. `make test`.

### Dev sounds and the FM-1 emulator

A sound changed in the lab is a **dev sound**: a firmware sound with your changes laid over it. The FM-1 emulator can
play them **without a new firmware**: it keeps the firmware as it is and lays the changes over the sound each time it
loads.

1. In the **Émulateurs FM-1 et SMK-37** card (bottom of the page), pick the keyboard (FM-1, FM-1 Kids, SMK-37,
   SMK-37 Kids: normal / kids follows the tab on the left), then **Afficher l'émulateur ici** (show the emulator here): it
   opens in the page, under the card (or **Dans un nouvel onglet**, in a new tab). Then **Switch on** in the emulator.
2. Back in the lab: **Envoyer mes sons de dev** (send my dev sounds). The emulator reloads the changed sounds on the
   tracks and on A that play them, and shows "Dev sounds: 1 changed…".
3. Tick **En direct à chaque réglage** (live, on every change): each slider move goes to the emulator. Play on the
   emulator while you tune in the lab.

It works when both pages are open in the **same browser** and come from the **same site**: the lab's artifact (the
emulator is inside it), or both served from one folder (doc 25). Otherwise: **Enregistrer en .json** (save as .json),
then load the file with the emulator's **Dev sounds** button.

Good to know:

- only firmware sounds go across: the candidates (purple) do not exist in the emulator yet;
- reloading a sound on a track puts back the knobs turned on that track and not saved yet;
- the emulator keeps the dev sounds in the browser and sends them again at every start. **Forget dev sounds** goes
  back to the factory sounds;
- none of this exists in the FM-1's firmware: it is compiled for the emulator only;
- dev sounds are given by parameter number. The lab and the emulator must come from the same CORE (the page shows it
  top left).

### The candidates

The purple sounds are not in the firmware: they are trials (AQUA BASS v1 and v2, ACID BASS). They are tuned like the
others and their C table copies the same way. To add one: a function in `tools/sound_lab/ova_web.c` (see `aqua2()`), a
number from 300 in `ova_load()`, a line in `CANDS` in `lab.html`, then `python3 tools/sound_lab/build.py`.

### Limits

- The engine runs inside the page. On a slow computer the demo can crackle: close other tabs.
- The delay and the reverb are the FM-1's; the SMK-37 has the same ones, with a shorter delay.
- The envelope curves show the right times; the exact shape of the decays is drawn roughly.
- Settings kept in the browser stay in that browser: another computer does not have them. The `.json` carries them.
