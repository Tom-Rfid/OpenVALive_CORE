/* SPDX-License-Identifier: MIT
 * OpenVALive sound lab: the firmware's own synth engine (ols_synth: the VA sounds), its drum engine and the app's
 * master reverb (app/src/app_audio.c reverb_render, the same network) compiled to WebAssembly for the lab's page
 * (lab.html). The page renders blocks with ova_render(), plays notes with ova_note() and reads and turns every
 * parameter of the sound loaded with ova_pget() / ova_pset(). build.py compiles it (docs/_EN/25-sound-lab-inside.md). */
#include "core/api/ols_synth.h"
#include "core/engines/va/engine_va.h"
#include "core/engines/drum/engine_drum.h"

#define MAXN 512
static ols_synth_t syn;
static engine_drum_t dr;
/* the delay's RAM: as long as the FM-1's (16384 samples at 44117.6 Hz = 371 ms, app_state.c DELAY_LEN), so DELAY TIME
 * spans the same times at the page's sample rate */
#define FM1_DELAY_S (16384.0f / 44117.647f)
static int16_t delay_ram[24000];
static int drum;                                /* the sound loaded is a drum kit */
static float init_p[VA_P_COUNT];                /* INIT's values (a sound is written as its changes over INIT) */
static float out_l[MAXN], out_r[MAXN];

/* ---- candidates: sounds not in the firmware yet, set over INIT (sound numbers 300..) */
#include <math.h>
static float T(float sec) { return logf(sec * 1000.0f) / logf(8000.0f); }           /* envelope times, 1 ms .. 8 s */
static float LR(float hz) { return logf(hz / 0.05f) / logf(600.0f); }               /* LFO rates, 0.05 .. 30 Hz */
static float CH(int i, int n) { return ((float)i + 0.5f) / (float)n; }              /* a choice i of n */
static float DT(float sec) { return logf(sec / 0.02f) / logf(FM1_DELAY_S / 0.02f); }      /* delay time, 20 .. 371 ms */
#define P(x, v) ols_synth_set_param(&syn, VA_P_##x, (v))

/* AQUA BASS, second take: wetter (more resonance, a phaser bubbling, a darker delay, a slow tide on the filter, a
 * little upward "bloop" of pitch on each note) and still dynamic (a short filter envelope and the velocity on it) */
static void aqua2(void)
{
    P(MONO, 1); P(GLIDE, .22f); P(OSC1_WAVE, .85f); P(OSC2_WAVE, .5f); P(OSC2_COARSE, (24.f + 12) / 48.f);
    P(MIX_OSC2, .25f); P(MIX_SUB, .45f); P(CUTOFF, .22f); P(RESO, .8f); P(KEYTRACK, .5f);
    P(FENV_AMT, .76f); P(F_ATTACK, 0); P(F_DECAY, T(.14f)); P(F_SUSTAIN, .06f); P(VEL_FILTER, .6f);
    P(MOD1_SRC, CH(3, 10)); P(MOD1_DST, CH(1, 12)); P(MOD1_AMT, .54f);
    P(LFO2_RATE, LR(.35f)); P(LFO2_WAVE, CH(0, 4)); P(LFO2_CUTOFF, .22f);
    P(PHASER_RATE, .25f); P(PHASER_DEPTH, .75f); P(PHASER_MIX, .5f);
    P(CHORUS_MODE, CH(2, 4)); P(CHORUS_MIX, .55f);
    P(DELAY_TIME, DT(.25f)); P(DELAY_FB, .35f); P(DELAY_TONE, .3f); P(DELAY_MIX, .15f);
    P(A_ATTACK, T(.004f)); P(A_DECAY, T(.5f)); P(A_SUSTAIN, .7f); P(A_RELEASE, T(.12f));
    P(DRIVE, .3f); P(VOLUME, .75f);
}
/* ACID BASS: a 303-style square, the accent opening the filter */
static void acid(void)
{
    P(MONO, 1); P(GLIDE, .3f); P(OSC1_WAVE, .5f); P(PW, .5f); P(MIX_OSC2, 0); P(MIX_SUB, .3f);
    P(CUTOFF, .2f); P(RESO, .72f); P(KEYTRACK, .3f); P(FENV_AMT, .72f); P(F_ATTACK, 0); P(F_DECAY, T(.2f)); P(F_SUSTAIN, 0);
    P(VEL_FILTER, .75f); P(VEL_SENS, .35f);
    P(A_ATTACK, 0); P(A_DECAY, T(.5f)); P(A_SUSTAIN, .7f); P(A_RELEASE, T(.03f)); P(DRIVE, .45f); P(VOLUME, .75f);
}
/* AQUA BASS, first take (11 Dec), to compare */
static void aqua1(void)
{
    P(MONO, 1); P(GLIDE, .2f); P(OSC1_WAVE, .85f); P(OSC2_WAVE, .5f); P(OSC2_COARSE, (24.f + 12) / 48.f); P(MIX_OSC2, .3f);
    P(MIX_SUB, .5f); P(CUTOFF, .24f); P(RESO, .68f); P(KEYTRACK, .5f); P(FENV_AMT, .72f); P(F_ATTACK, 0); P(F_DECAY, T(.16f));
    P(F_SUSTAIN, .1f); P(LFO2_RATE, LR(.35f)); P(LFO2_WAVE, CH(0, 4)); P(LFO2_CUTOFF, .18f); P(A_ATTACK, T(.005f));
    P(A_DECAY, T(.6f)); P(A_SUSTAIN, .75f); P(A_RELEASE, T(.12f)); P(CHORUS_MODE, CH(2, 4)); P(CHORUS_MIX, .5f);
    P(DELAY_TIME, DT(.25f)); P(DELAY_FB, .3f); P(DELAY_MIX, .12f); P(DRIVE, .25f); P(VOLUME, .75f);
}

/* ---- the master reverb: app/src/app_audio.c, the same network (four damped combs, two all-passes a side, run at
 * half the rate), on floats here */
#define REV_COMBS 4u
static const uint16_t REV_COMB_LEN[REV_COMBS] = { 558, 594, 638, 678 };
static const uint16_t REV_AP_LEN[4] = { 278, 220, 290, 232 };
#define REV_TOTAL (558u + 594u + 638u + 678u + 278u + 220u + 290u + 232u)
static float rev_line[REV_TOTAL];
static struct { uint16_t pos[8]; float damp_state[REV_COMBS]; float last_l, last_r, half; uint8_t odd; } rev;
static int rev_level;                           /* 0 off .. 7 (100 %), the firmware's REVERB */
static int rev_hall;                            /* REVERB SIZE: 0 ROOM, 1 HALL */

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

static void reverb(int n)
{
    if (!rev_level) {
        return;
    }
    float feedback = rev_hall ? 0.93f : 0.84f, damp = rev_hall ? 0.25f : 0.4f;
    float wet = (float)rev_level * (1.0f / 7.0f) * 0.9f;
    for (int i = 0; i < n; i++) {
        float in = (out_l[i] + out_r[i]) * 0.5f;
        if (!rev.odd) {
            rev.half = in;
            rev.odd = 1;
            out_l[i] += rev.last_l * wet;
            out_r[i] += rev.last_r * wet;
            continue;
        }
        rev.odd = 0;
        float x = (rev.half + in) * 0.5f * 0.06f, sum = 0.0f;
        uint32_t base = 0;
        for (uint32_t c = 0; c < REV_COMBS; c++) {
            uint32_t at = base + rev.pos[c];
            float y = rev_line[at];
            rev.damp_state[c] = y * (1.0f - damp) + rev.damp_state[c] * damp;
            rev_line[at] = clampf(x + rev.damp_state[c] * feedback, -1.99f, 1.99f);
            sum += y;
            rev.pos[c] = (uint16_t)(rev.pos[c] + 1u >= REV_COMB_LEN[c] ? 0u : rev.pos[c] + 1u);
            base += REV_COMB_LEN[c];
        }
        float side[2] = { sum, sum };
        for (uint32_t a = 0; a < 4u; a++) {
            uint32_t at = base + rev.pos[REV_COMBS + a];
            float b = rev_line[at], v = side[a >> 1];
            side[a >> 1] = b - v;
            rev_line[at] = clampf(v + b * 0.5f, -1.99f, 1.99f);
            rev.pos[REV_COMBS + a] = (uint16_t)(rev.pos[REV_COMBS + a] + 1u >= REV_AP_LEN[a] ? 0u : rev.pos[REV_COMBS + a] + 1u);
            base += REV_AP_LEN[a];
        }
        rev.last_l = side[0];
        rev.last_r = side[1];
        out_l[i] += rev.last_l * wet;
        out_r[i] += rev.last_r * wet;
    }
}

/* ---- the page's calls */
static float sr = 48000.0f;
__attribute__((export_name("ova_rev_get"))) int ova_rev_get(void) { return rev_level; }
__attribute__((export_name("ova_init"))) void ova_init(float sample_rate)
{
    sr = sample_rate;
    uint32_t len = (uint32_t)(FM1_DELAY_S * sr);
    ols_synth_init(&syn, sr, delay_ram, len < sizeof delay_ram / 2 ? len : sizeof delay_ram / 2);
    engine_drum_init(&dr);
    ols_synth_load_preset(&syn, VA_PRESET_INIT);
    for (int i = 0; i < VA_P_COUNT; i++) init_p[i] = ols_synth_get_param(&syn, (uint16_t)i);
}

/* a factory sound (0..191 synth, 192.. drum kits) or a candidate (300..) */
__attribute__((export_name("ova_load"))) void ova_load(int sound)
{
    drum = sound >= 192 && sound < 300;
    if (drum) {
        engine_drum_init(&dr);
        engine_drum_load_kit(&dr, (dr_kit_t)(sound - 192));
        return;
    }
    ols_synth_all_notes_off(&syn);
    if (sound >= 300) {
        ols_synth_load_preset(&syn, VA_PRESET_INIT);
        if (sound == 300) aqua2(); else if (sound == 301) acid(); else aqua1();
        return;
    }
    ols_synth_load_preset(&syn, (va_preset_t)sound);
}

/* ---- every parameter of the sound loaded (the VA's or the drum kit's), as the SOUND EDIT page shows them */
__attribute__((export_name("ova_is_drum"))) int ova_is_drum(void) { return drum; }
__attribute__((export_name("ova_pcount"))) int ova_pcount(void) { return drum ? DR_P_COUNT : VA_P_COUNT; }
__attribute__((export_name("ova_pname"))) const char *ova_pname(int id) { return drum ? DR_PARAM_NAMES[id] : VA_PARAM_NAMES[id]; }
__attribute__((export_name("ova_pget"))) float ova_pget(int id)
{
    return drum ? engine_drum_get_param(&dr, (uint16_t)id) : ols_synth_get_param(&syn, (uint16_t)id);
}
__attribute__((export_name("ova_pset"))) void ova_pset(int id, float v)
{
    if (drum) engine_drum_set_param(&dr, (uint16_t)id, v);
    else ols_synth_set_param(&syn, (uint16_t)id, v);
}
/* INIT's value of a VA parameter (a sound is written as its changes over INIT) */
__attribute__((export_name("ova_init_value"))) float ova_init_value(int id) { return init_p[id]; }

#include "core/dsp/osc.h"
#include "core/dsp/svf.h"
#include "core/dsp/lfo.h"
#include "core/dsp/chorus.h"
static const char *const WAVE_NAMES[] = { "SAW", "SQUARE", "TRI" };
static const char *const FILTER_NAMES[] = { "LP", "BP", "HP", "NOTCH" };
static const char *const LFO_NAMES[] = { "SINE", "TRI", "SQUARE", "S&H" };
static const char *const CHORUS_NAMES[] = { "OFF", "I", "II", "I+II" };
static const char *const MONO_NAMES[] = { "POLY", "MONO" };
/* the named choices of a VA parameter (app/src/sound_edit.c va_choices); 0: a continuous one, 49: semitones */
static int choices(int id, const char *const **names)
{
    *names = 0;
    if (drum) return 0;
    switch (id) {
    case VA_P_OSC1_WAVE: case VA_P_OSC2_WAVE: *names = WAVE_NAMES; return OSC_WAVE_COUNT;
    case VA_P_FILTER_MODE: *names = FILTER_NAMES; return SVF_MODE_COUNT;
    case VA_P_LFO1_WAVE: case VA_P_LFO2_WAVE: *names = LFO_NAMES; return LFO_WAVE_COUNT;
    case VA_P_CHORUS_MODE: *names = CHORUS_NAMES; return CHORUS_MODE_COUNT;
    case VA_P_MONO: *names = MONO_NAMES; return 2;
    case VA_P_OSC2_COARSE: return 49;
    case VA_P_LFO1_SYNC: case VA_P_LFO2_SYNC: *names = VA_LFO_SYNC_NAMES; return VA_LFO_SYNCS;
    case VA_P_LFO1_TRIG: case VA_P_LFO2_TRIG: *names = VA_LFO_TRIG_NAMES; return VA_TRIG_COUNT;
    case VA_P_DRIVE_MODE: *names = VA_DRIVE_MODE_NAMES; return VA_DRIVE_MODES;
    case VA_P_MOD1_SRC: case VA_P_MOD2_SRC: case VA_P_MOD3_SRC: case VA_P_MOD4_SRC: *names = VA_MOD_SRC_NAMES; return VA_SRC_COUNT;
    case VA_P_MOD1_DST: case VA_P_MOD2_DST: case VA_P_MOD3_DST: case VA_P_MOD4_DST: *names = VA_MOD_DST_NAMES; return VA_DST_COUNT;
    default: return 0;
    }
}
__attribute__((export_name("ova_choices"))) int ova_choices(int id) { const char *const *n; return choices(id, &n); }
__attribute__((export_name("ova_choice"))) const char *ova_choice(int id, int i)
{
    const char *const *n;
    int c = choices(id, &n);
    return n && i >= 0 && i < c ? n[i] : "";
}

__attribute__((export_name("ova_reverb"))) void ova_reverb(int level, int hall) { rev_level = level; rev_hall = hall; }
__attribute__((export_name("ova_note"))) void ova_note(int note, int vel)
{
    if (drum) {
        if (vel) engine_drum_note_on(&dr, (uint8_t)note, (uint8_t)vel);
    } else if (vel) {
        ols_synth_note_on(&syn, (uint8_t)note, (uint8_t)vel);
    } else {
        ols_synth_note_off(&syn, (uint8_t)note);
    }
}
__attribute__((export_name("ova_panic"))) void ova_panic(void)
{
    ols_synth_all_notes_off(&syn);
    engine_drum_all_notes_off(&dr);
}
__attribute__((export_name("ova_left"))) float *ova_left(void) { return out_l; }
__attribute__((export_name("ova_right"))) float *ova_right(void) { return out_r; }
__attribute__((export_name("ova_render"))) void ova_render(int n)
{
    if (n > MAXN) n = MAXN;
    if (drum) engine_drum_render(&dr, out_l, out_r, n);
    else ols_synth_render_f32(&syn, out_l, out_r, n);
    reverb(n);
}

/* a sound's name, as the keyboard shows it */
__attribute__((export_name("ova_name"))) const char *ova_name(int sound)
{
    if (sound >= 0 && sound < VA_PRESET_COUNT) return VA_PRESET_NAMES[sound];
    if (sound >= 192 && sound < 192 + DR_KIT_COUNT) return DR_KIT_NAMES[sound - 192];
    return "";
}
__attribute__((export_name("ova_count"))) int ova_count(void) { return VA_PRESET_COUNT; }
