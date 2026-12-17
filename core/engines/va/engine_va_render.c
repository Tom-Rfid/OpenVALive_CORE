/*
 * OpenVALive - VA engine: audio rendering.
 *
 * Two rates:
 *   - control rate (once every DSP_BLOCK samples): LFOs, glide, pitch,
 *     cutoff and filter coefficients (the only place tan() is used);
 *   - audio rate (every sample): oscillators, filter, envelopes, effects.
 */
#include "engine_va_internal.h"

/* Mixer headroom: two full-scale oscillators should not hit the filter at 2.0 */
#define MIX_SCALE   0.5f
/* Sum of voices before the effects */
#define VOICE_SCALE 0.8f

/* One small step of every smoothed value towards its target (control rate).
 * A one-pole glide of ~5 ms: fast enough to feel immediate, slow enough
 * that a jump in cutoff, level or drive never clicks. */
static void glide(float *value, float target, float k)
{
    *value += k * (target - *value);
}

void va_smooth_step(engine_va_t *e)
{
    va_smoothed_t *s = &e->s;
    const va_derived_t *d = &e->d;
    const float k = e->smooth_coef;

    glide(&s->cutoff_note, d->cutoff_note, k);
    glide(&s->reso, d->reso, k);
    glide(&s->fenv_amount, d->fenv_amount, k);
    glide(&s->gain_osc1, d->gain_osc1, k);
    glide(&s->gain_osc2, d->gain_osc2, k);
    glide(&s->gain_sub, d->gain_sub, k);
    glide(&s->gain_noise, d->gain_noise, k);
    glide(&s->volume, d->volume, k);
    glide(&s->delay_mix, d->delay_mix, k);
    glide(&s->chorus_mix, d->chorus_mix, k);
    glide(&s->phaser_mix, d->phaser_mix, k);
    glide(&s->pressure, d->pressure, k);
    glide(&s->pw, d->pw, k);

    if (s->drive_gain != d->drive_gain || s->drive_comp_mode != d->drive_mode) {
        glide(&s->drive_gain, d->drive_gain, k);
        s->drive_comp = va_drive_comp(d->drive_mode, s->drive_gain);
        s->drive_comp_mode = d->drive_mode;
    }
    e->chorus.mix = s->chorus_mix;
}

/* The same as voice_control below, with the modulation matrix's slots added (engine_va_mod.c). Kept apart so
 * a sound without modulation runs exactly the code it always ran. */
static void voice_control_modulated(engine_va_t *e, va_voice_t *v, float lfo1, float lfo2)
{
    const va_derived_t *d = &e->d;
    const va_smoothed_t *s = &e->s;
    float m[VA_DST_COUNT];
    va_mod_voice(e, v, m);

    float pitch = v->note_cur + e->bend + lfo1 * (d->lfo1_to_pitch + 0.4f * s->pressure) + 24.0f * m[VA_DST_PITCH];
    osc_set_freq(&v->osc1, dsp_mtof(pitch));
    osc_set_freq(&v->osc2, dsp_mtof(pitch + d->osc2_offset + 24.0f * m[VA_DST_OSC2]));
    osc_set_freq(&v->sub, dsp_mtof(pitch - 12.0f));

    float pw = dsp_clampf(s->pw + lfo1 * d->lfo1_to_pw + 0.45f * m[VA_DST_PW], 0.05f, 0.95f);
    v->osc1.pw = pw;
    v->osc2.pw = pw;

    float cutoff = s->cutoff_note
                 + d->keytrack * (v->note_cur - 60.0f)
                 + (s->fenv_amount + 48.0f * m[VA_DST_FENV]) * v->fenv.y
                 + lfo2 * d->lfo2_to_cutoff
                 + 24.0f * s->pressure
                 + d->vel_filter * v->accent
                 + 60.0f * m[VA_DST_CUTOFF];
    cutoff = dsp_clampf(cutoff, 0.0f, 140.0f);
    svf_set(&v->svf, dsp_mtof(cutoff), dsp_clampf(s->reso + m[VA_DST_RESO], 0.0f, 1.0f));

    /* LEVEL: x0 .. x2, ramped over the period (no zipper on a fast tremolo) */
    float gain = dsp_clampf(1.0f + m[VA_DST_LEVEL], 0.0f, 2.0f);
    v->gain_step = (gain - v->gain_cur) * (1.0f / (float)DSP_BLOCK);
    /* MIX: towards osc 1 (-) or osc 2 (+) */
    float mix = dsp_clampf(m[VA_DST_MIX], -1.0f, 1.0f);
    v->mix1 = mix > 0.0f ? 1.0f - mix : 1.0f;
    v->mix2 = mix < 0.0f ? 1.0f + mix : 1.0f;
}

/* Control-rate update of one voice: pitch, pulse width, filter. */
static void voice_control(engine_va_t *e, va_voice_t *v, float lfo1, float lfo2)
{
    const va_derived_t *d = &e->d;
    const va_smoothed_t *s = &e->s;

    /* glide */
    v->note_cur += d->glide_coef * (v->note_target - v->note_cur);

    if (d->mod_voice || e->motion_voice) {
        voice_control_modulated(e, v, lfo1, lfo2);
        return;
    }

    /* pitch: note + bend + vibrato */
    float pitch = v->note_cur + e->bend + lfo1 * (d->lfo1_to_pitch + 0.4f * s->pressure);
    osc_set_freq(&v->osc1, dsp_mtof(pitch));
    osc_set_freq(&v->osc2, dsp_mtof(pitch + d->osc2_offset));
    osc_set_freq(&v->sub, dsp_mtof(pitch - 12.0f));

    /* pulse width, modulated by LFO1 */
    float pw = dsp_clampf(s->pw + lfo1 * d->lfo1_to_pw, 0.05f, 0.95f);
    v->osc1.pw = pw;
    v->osc2.pw = pw;

    /* cutoff, in semitones: base + key tracking + envelope + LFO2 */
    float cutoff = s->cutoff_note
                 + d->keytrack * (v->note_cur - 60.0f)
                 + s->fenv_amount * v->fenv.y
                 + lfo2 * d->lfo2_to_cutoff
                 + 24.0f * s->pressure
                 + d->vel_filter * v->accent;
    cutoff = dsp_clampf(cutoff, 0.0f, 140.0f);
    svf_set(&v->svf, dsp_mtof(cutoff), s->reso);

    /* no LEVEL / MIX modulation: back to the mixer's gains (a ramp, if a slot was just switched off) */
    v->gain_step = (1.0f - v->gain_cur) * (1.0f / (float)DSP_BLOCK);
    v->mix1 = 1.0f;
    v->mix2 = 1.0f;
}

/* ------------------------------------------------------------ drive (DIST page)
 *
 *   TUBE  tanh: soft, rounded (the drive every sound had before the modes)
 *   HARD  a hard clip at +-1: square, buzzing, aggressive
 *   FOLD  a triangle wavefolder: what goes past +-1 folds back, so the tone gets brighter and moves with Drive
 *
 * The fold uses a third of the drive gain (1..6 instead of 1..16): beyond a few folds it only adds aliasing. */
static float fold_gain(float gain)
{
    return 1.0f + (gain - 1.0f) * (1.0f / 3.0f);
}

/* x folded into -1..1: a triangle wave of x, period 4, equal to x for |x| <= 1 */
static float fold(float x)
{
    float t = x * 0.25f + 0.25f;
    int whole = (int)t;
    if (t < (float)whole) {
        whole--;                    /* (int) rounds towards zero: this makes it a floor */
    }
    float frac = t - (float)whole;
    return 1.0f - 4.0f * dsp_fabsf(frac - 0.5f);
}

static float drive_shape(int mode, float x)
{
    switch (mode) {
    case VA_DRIVE_HARD: return dsp_clampf(x, -1.0f, 1.0f);
    case VA_DRIVE_FOLD: return fold(x);
    default:            return dsp_tanh(x);
    }
}

/* Keep a typical 0.6 level unchanged whatever the drive amount. */
float va_drive_comp(int mode, float gain)
{
    if (mode == VA_DRIVE_TUBE) {
        return 0.6f / dsp_tanh(0.6f * gain);
    }
    float g = mode == VA_DRIVE_FOLD ? fold_gain(gain) : gain;
    float peak = 0.6f * g;
    return peak < 1.0f ? 0.6f / peak : 0.6f;     /* both stay within +-1 once they bite */
}

/* Adds n samples of one voice into mix[] (its control values are already set). */
void va_render_voice(engine_va_t *e, va_voice_t *v, float *mix, int n)
{
    /* copy what the loop needs into locals: the compiler keeps them in registers */
    const va_derived_t *d = &e->d;
    const va_smoothed_t *s = &e->s;
    const float g1 = s->gain_osc1 * MIX_SCALE * v->mix1;
    const float g2 = s->gain_osc2 * MIX_SCALE * v->mix2;
    const float g_sub = s->gain_sub * MIX_SCALE;
    const float g_noise = s->gain_noise * MIX_SCALE;
    const osc_wave_t w1 = d->wave1;
    const osc_wave_t w2 = d->wave2;
    const svf_mode_t mode = d->filter_mode;
    const int drive_on = s->drive_gain > 1.001f;
    const int drive_mode = d->drive_mode;
    const float drive_gain = drive_mode == VA_DRIVE_FOLD ? fold_gain(s->drive_gain) : s->drive_gain;
    const float drive_comp = s->drive_comp;
    const float velocity = v->velocity;
    const float gain_step = v->gain_step;
    float gain = v->gain_cur;

    for (int i = 0; i < n; i++) {
        /* oscillators */
        osc_advance(&v->osc1);
        osc_advance(&v->osc2);
        osc_advance(&v->sub);

        float s = g1 * osc_value(&v->osc1, w1)
                + g2 * osc_value(&v->osc2, w2);
        if (g_sub > 0.0f) {
            s += g_sub * osc_value(&v->sub, OSC_SQUARE);
        }
        if (g_noise > 0.0f) {
            s += g_noise * dsp_noise(&e->rng);
        }

        /* filter (its envelope runs every sample, used at control rate) */
        adsr_tick(&v->fenv);
        float y = svf_process(&v->svf, s, mode);

        /* drive */
        if (drive_on) {
            y = drive_shape(drive_mode, y * drive_gain) * drive_comp;
        }

        /* amplifier (gain: the LEVEL modulation, exactly 1 without it) */
        mix[i] += y * adsr_tick(&v->amp) * velocity * gain;
        gain += gain_step;
    }
    v->gain_cur = gain;
}

#define SILENCE 1e-5f            /* -100 dBFS: below a 16-bit step */

static float peak_of(float peak, float x)
{
    float a = dsp_fabsf(x);
    return a > peak ? a : peak;
}

/* A smooth wave 0..1 from a phase 0..1 (a raised sine, by a parabola: no libm at audio or control rate) */
static float move_wave(float ph)
{
    float x = ph < 0.5f ? ph * 4.0f - 1.0f : 3.0f - ph * 4.0f;      /* triangle -1..1 */
    float s = x * (2.0f - dsp_fabsf(x));                            /* bent towards a sine */
    return 0.5f + 0.5f * s;
}

/* MOVE, once per control period: where the movement is on the tempo, turned into this period's gain (TREMOLO,
 * GATE), cutoff (PSY SWEEP), phaser corner (PHASER) or delay (FLANGER). MIX 0: nothing (and no CPU). */
static void move_tick(engine_va_t *e)
{
    const va_derived_t *d = &e->d;
    e->move_mix_now += (d->move_mix - e->move_mix_now) * e->smooth_coef;
    if (e->move_mix_now < 0.001f && d->move_mix == 0.0f) {
        e->move_mix_now = 0.0f;
        e->move_gain = 1.0f;
        e->move_gain_to = 1.0f;
        return;
    }
    float ph = va_move_phase(e);
    float m = e->move_mix_now;
    switch (d->move_type) {
    case VA_MOVE_TREMOLO:                       /* the level rises and falls with the wave */
        e->move_gain_to = 1.0f - m * d->move_depth * (1.0f - move_wave(ph));
        break;
    case VA_MOVE_GATE: {                        /* open for DEPTH of the cycle (10..90 %), shut the rest */
        float open = 0.1f + 0.8f * d->move_depth;
        e->move_gain_to = ph < open ? 1.0f : 1.0f - m;
        break;
    }
    case VA_MOVE_SWEEP:                         /* a resonant low-pass opened and shut on the tempo: the psy wah */
        svf_set(&e->move_svf, 180.0f * dsp_exp2((1.0f + 5.0f * d->move_depth) * move_wave(ph)), 0.75f);
        e->move_gain_to = 1.0f;
        break;
    case VA_MOVE_PHASER:                        /* the phaser's notches swept on the tempo (DEPTH: 1..6 octaves) */
        phaser_set_corner(&e->phaser, 150.0f * dsp_exp2(move_wave(ph) * (1.0f + 5.0f * d->move_depth)));
        e->move_gain_to = 1.0f;
        break;
    default:                                    /* FLANGER: 0.2 .. 2.8 ms, DEPTH how far it sweeps */
        e->move_delay = 9.0f + d->move_depth * 110.0f * move_wave(ph);
        e->move_gain_to = 1.0f;
        break;
    }
}

/* MOVE on one sample (before the delay): the filters and the flanger; the gain is applied after the chorus */
static float move_sample(engine_va_t *e, float x)
{
    float m = e->move_mix_now;
    switch (e->d.move_type) {
    case VA_MOVE_SWEEP:
        return x + m * (svf_process(&e->move_svf, x, SVF_LP) - x);
    case VA_MOVE_PHASER: {
        float wet = phaser_process(&e->phaser, x);
        return x + m * 0.5f * (wet - x);
    }
    case VA_MOVE_FLANGER: {
        float pos = (float)e->flange_at - e->move_delay;
        while (pos < 0.0f) {
            pos += (float)VA_FLANGE_LEN;
        }
        uint32_t i0 = (uint32_t)pos;
        float fr = pos - (float)i0;
        float a = (float)e->flange[i0 % VA_FLANGE_LEN], b = (float)e->flange[(i0 + 1u) % VA_FLANGE_LEN];
        float wet = (a + (b - a) * fr) * (1.0f / 16384.0f);
        float in = dsp_clampf(x + wet * 0.6f, -1.9f, 1.9f);         /* feedback: the jet */
        e->flange[e->flange_at] = (int16_t)(in * 16384.0f);
        e->flange_at = (e->flange_at + 1u) % VA_FLANGE_LEN;
        return x + m * wet;
    }
    default:
        return x;
    }
}

/* Effects on the summed voices, then soft clip. Returns the loudest value
 * seen anywhere in the chain (input, delay line, outputs): the sleep test. */
static float render_effects(engine_va_t *e, const float *mix, float *out_l, float *out_r, int n)
{
    const int has_delay = e->delay.buf != 0;
    const float phaser_mix = e->s.phaser_mix;
    const int has_phaser = phaser_mix > 0.001f && !(e->move_mix_now > 0.0f && e->d.move_type == VA_MOVE_PHASER);
    const float crush_levels = e->d.crush_levels;
    const float delay_mix = (e->d.mod_engine || e->motion_engine)
        ? dsp_clampf(e->s.delay_mix + e->mod_engine_now[VA_DST_DELAY], 0.0f, 1.0f) : e->s.delay_mix;
    const int crush_on = crush_levels > 0.0f;
    const int move_on = e->move_mix_now > 0.0f;
    const int move_filters = move_on && e->d.move_type >= VA_MOVE_SWEEP;
    const float gain_step = (e->move_gain_to - e->move_gain) / (float)(n > 0 ? n : 1);
    float peak = 0.0f;

    for (int i = 0; i < n; i++) {
        float x = mix[i] * VOICE_SCALE;
        peak = peak_of(peak, x);

        if (crush_on) {
            /* hold one sample for `hold` samples, on a coarse grid: the sound of cheap samplers */
            if (--e->crush_count <= 0) {
                e->crush_count = e->d.crush_hold;
                e->crush_value = dsp_floorf(x * crush_levels + 0.5f) / crush_levels;
            }
            x = e->crush_value;
        }

        if (has_phaser) {
            /* dry + wet in equal parts digs the deepest notches */
            float wet = phaser_process(&e->phaser, x);
            x += phaser_mix * 0.5f * (wet - x);
        }

        if (move_filters) {
            x = move_sample(e, x);
        }

        if (has_delay) {
            float wet = delay_process(&e->delay, x);
            peak = peak_of(peak, wet);
            x += wet * delay_mix;
        }

        float l, r;
        chorus_process(&e->chorus, x, &l, &r);

        float vol = e->s.volume;
        if (move_on) {
            e->move_gain += gain_step;              /* TREMOLO / GATE, ramped over the period (no click) */
            vol *= e->move_gain;
        }
        out_l[i] = dsp_tanh(l * vol);
        out_r[i] = dsp_tanh(r * vol);
        peak = peak_of(peak, out_l[i]);
        peak = peak_of(peak, out_r[i]);
    }
    return peak;
}

/* Once per control period (DSP_BLOCK samples): smoothing, LFOs, and the
 * pitch/filter of every voice that sounds. Decides which voices render
 * during the period. */
static void control_tick(engine_va_t *e)
{
    va_smooth_step(e);
    va_mod_engine_tick(e);                  /* the LFOs (free, tempo-locked, triggered) and engine-wide modulation */
    move_tick(e);
    if ((e->s.phaser_mix > 0.001f || e->d.phaser_mix > 0.001f)
        && !(e->move_mix_now > 0.0f && e->d.move_type == VA_MOVE_PHASER)) {
        /* triangle 0..1 -> 150 Hz .. 150 Hz x 2^span */
        float sweep = 0.5f + 0.5f * lfo_tick(&e->lfo_phaser);
        phaser_set_corner(&e->phaser, 150.0f * dsp_exp2(sweep * e->d.phaser_span));
    }

    for (int v = 0; v < VA_VOICES; v++) {
        va_voice_t *voice = &e->voice[v];
        voice->in_period = (uint8_t)adsr_active(&voice->amp);
        voice->needs_control = 0;
        if (voice->in_period) {
            voice_control(e, voice, e->lfo1_now, e->lfo2_now);
        }
    }
    e->ctrl_left = DSP_BLOCK;
}

/* Renders n samples. n may be anything: the host can split a block at the
 * exact sample of an event (sequencer, MIDI) and the sound stays the same
 * as one call, because the control period carries over between calls. */
void engine_va_render(void *ctx, float *out_l, float *out_r, int n)
{
    engine_va_t *e = (engine_va_t *)ctx;
    int offset = 0;

    while (offset < n) {
        if (e->ctrl_left <= 0) {
            control_tick(e);
        }
        int count = n - offset;
        if (count > e->ctrl_left) {
            count = e->ctrl_left;
        }

        /* voices */
        float *mix = e->mixbuf;
        int voices = 0;
        for (int i = 0; i < count; i++) {
            mix[i] = 0.0f;
        }
        for (int v = 0; v < VA_VOICES; v++) {
            va_voice_t *voice = &e->voice[v];
            if (!voice->in_period) {
                continue;
            }
            if (voice->needs_control) {
                voice->needs_control = 0;
                voice_control(e, voice, e->lfo1_now, e->lfo2_now);
            }
            va_render_voice(e, voice, mix, count);
            voices++;
        }

        if (voices == 0 && e->quiet >= e->sleep_after) {
            /* asleep: nothing to hear, nothing left in the delay line */
            for (int i = 0; i < count; i++) {
                out_l[offset + i] = 0.0f;
                out_r[offset + i] = 0.0f;
            }
        } else {
            float peak = render_effects(e, mix, out_l + offset, out_r + offset, count);
            if (voices == 0 && peak < SILENCE) {
                e->quiet += (uint32_t)count;
            } else {
                e->quiet = 0;
            }
        }

        e->ctrl_left -= count;
        e->since_clock += (uint32_t)count;
        offset += count;
    }
}
