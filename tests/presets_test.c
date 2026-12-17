/* Test: every synth sound plays a held note (C3 and C5, 2 s, then 2 s released): no NaN, it sounds (peak > -40 dB),
 * it does not blow up (peak < 4), and it ends quiet. Prints one line per failing sound, then a summary.
 *   presets_test */
#include <stdio.h>
#include <math.h>
#include "../core/api/ols_synth.h"

static int16_t delay_ram[48000];
static ols_synth_t s;

/* One second of a held C3 with this drive and mode (from 0.1 s): its peak, and a checksum of the samples. */
static float drive_run(int preset, float drive, float mode, double *sum)
{
    static float l[256], r[256];
    float peak = 0.0f;
    *sum = 0.0;
    ols_synth_init(&s, 44100.0f, delay_ram, 48000);
    ols_synth_load_preset(&s, (va_preset_t)preset);
    ols_synth_set_param(&s, VA_P_DRIVE, drive);
    ols_synth_set_param(&s, VA_P_DRIVE_MODE, mode);
    ols_synth_note_on(&s, 48, 110);
    for (int done = 0; done < 44100; done += 256) {
        ols_synth_render_f32(&s, l, r, 256);
        for (int i = 0; i < 256 && done >= 4096; i++) {      /* after the first notes of the glides */
            float a = fabsf(l[i]);
            peak = (a > peak || !(a == a)) ? a : peak;
            *sum += (double)l[i] * (double)(i + 1);
        }
    }
    return peak;
}

/* MOVE: each type, at full MIX on a held PAD at 120 BPM: no NaN, in range, it still sounds; TREMOLO and GATE move the
 * level (the quietest and loudest 10 ms blocks of a second differ by 6 dB and more) */
static int move_test(void)
{
    static float l[441], r[441];
    int bad = 0;
    for (int type = 0; type < VA_MOVES; type++) {
        static engine_va_t e;
        engine_va_init(&e, delay_ram, 48000);
        engine_va_load_preset(&e, VA_PRESET_PAD);
        engine_va_set_param(&e, VA_P_MOVE_TYPE, ((float)type + 0.5f) / (float)VA_MOVES);
        engine_va_set_param(&e, VA_P_MOVE_RATE, (2.0f + 0.5f) / (float)VA_MOVE_RATES);   /* 1/8 */
        engine_va_set_param(&e, VA_P_MOVE_DEPTH, 1.0f);
        engine_va_set_param(&e, VA_P_MOVE_MIX, 1.0f);
        ENGINE_VA_API.note_on(&e, 60, 110);
        float lo = 1e9f, hi = 0.0f, peak = 0.0f;
        int nan = 0;
        for (int b = 0; b < 200; b++) {                  /* 2 s in 10 ms blocks, the clock running */
            engine_va_clock(&e, 120.0f, (float)b * 0.02f);
            ENGINE_VA_API.render(&e, l, r, 441);
            float sq = 0.0f;
            for (int i = 0; i < 441; i++) {
                float a = fabsf(l[i]);
                nan |= !(a == a) || a > 1e9f;
                peak = a > peak ? a : peak;
                sq += l[i] * l[i];
            }
            if (b >= 100) {
                lo = sq < lo ? sq : lo;
                hi = sq > hi ? sq : hi;
            }
        }
        int moves = type > VA_MOVE_GATE || hi > lo * 4.0f;
        if (nan || peak < 0.01f || peak > 4.0f || !moves) {
            printf("MOVE %s: peak %.3f, quietest / loudest %.4f / %.4f%s\n", VA_MOVE_NAMES[type], (double)peak,
                   (double)lo, (double)hi, nan ? " NaN" : "");
            bad++;
        }
    }
    return bad;
}

/* DELAY SYNC: the DELAY TIME knob picks a note length at the tempo (1/8 at 120 BPM = 0.25 s), follows the tempo, a
 * length the buffer cannot hold falls back to the longest that fits; off: the free time again */
static int delay_sync_test(void)
{
    static engine_va_t e;
    int bad = 0;
    engine_va_init(&e, delay_ram, 48000);
    engine_va_delay_sync = 1;
    engine_va_set_param(&e, VA_P_DELAY_TIME, 5.5f / (float)VA_DELAY_SYNCS);   /* "1/8" */
    engine_va_clock(&e, 120.0f, 0.0f);
    bad += fabsf(e.delay.time_target - 0.25f * 44100.0f) > 2.0f;
    engine_va_clock(&e, 100.0f, 0.0f);
    bad += fabsf(e.delay.time_target - 0.3f * 44100.0f) > 2.0f;
    engine_va_set_param(&e, VA_P_DELAY_TIME, 1.0f);                         /* "1/2" = 1.2 s: too long, 1/4D = 0.9 */
    bad += fabsf(e.delay.time_target - 0.9f * 44100.0f) > 2.0f;
    engine_va_delay_sync = 0;
    engine_va_clock(&e, 100.0f, 0.0f);
    bad += e.delay_bpm != 0.0f;
    if (bad) {
        printf("delay sync: %.0f samples (bpm %.1f)\n", (double)e.delay.time_target, (double)e.delay_bpm);
    }
    return bad;
}

/* The DIST modes: with Drive at 0 they change nothing (old sounds identical); with Drive up, HARD and FOLD differ
 * from TUBE, and every one stays in range. */
static int drive_modes_test(void)
{
    double tube0, hard0, fold0, tube, hard, fold;
    int bad = 0;
    const int init = VA_PRESET_INIT;           /* no drive of its own */
    drive_run(init, 0.0f, 0.0f, &tube0);
    drive_run(init, 0.0f, 0.5f, &hard0);
    drive_run(init, 0.0f, 1.0f, &fold0);
    float pt = drive_run(0, 0.8f, 0.0f, &tube);
    float ph = drive_run(0, 0.8f, 0.5f, &hard);
    float pf = drive_run(0, 0.8f, 1.0f, &fold);
    if (tube0 != hard0 || tube0 != fold0) {
        printf("drive modes: Drive 0 is not the same in every mode\n");
        bad++;
    }
    if (tube == hard || tube == fold || hard == fold) {
        printf("drive modes: HARD / FOLD sound like TUBE\n");
        bad++;
    }
    if (!(pt > 0.01f && pt < 4.0f && ph > 0.01f && ph < 4.0f && pf > 0.01f && pf < 4.0f)) {
        printf("drive modes: peaks %.3f %.3f %.3f\n", pt, ph, pf);
        bad++;
    }
    return bad;
}

/* The one-shot sounds (no sustain: drums, animals, toys...) last when tapped: a 100 ms press of C4 still sounds 150 ms
 * after it began (the envelope times run 1 ms .. 8 s, exponentially: a decay of 0.3 is only 15 ms, a click) */
static int one_shots_test(void)
{
    static float l[48], r[48];
    const float sr = 48000.0f;
    int bad = 0, n = 0;
    for (int p = 0; p < VA_PRESET_COUNT; p++) {
        ols_synth_init(&s, sr, delay_ram, 48000);
        ols_synth_load_preset(&s, (va_preset_t)p);
        if (ols_synth_get_param(&s, VA_P_A_SUSTAIN) > 0.01f || ols_synth_get_param(&s, VA_P_A_ATTACK) > 0.3f
            || ols_synth_get_param(&s, VA_P_MONO) >= 0.5f)
            continue;                           /* (a mono line, ROLLING BASS: tight on purpose) */
        n++;
        ols_synth_note_on(&s, 60, 100);
        int last = 0;
        for (int done = 0; done < (int)(sr * 0.5f); done += 48) {
            if (done == (int)(sr * 0.1f))
                ols_synth_note_off(&s, 60);
            ols_synth_render_f32(&s, l, r, 48);
            for (int i = 0; i < 48; i++)
                last = fabsf(l[i]) > 0.01f ? done + i : last;
        }
        if (last < (int)(sr * 0.15f)) {
            printf("%s: a one-shot over after %d ms\n", VA_PRESET_NAMES[p], (int)(last * 1000.0f / sr));
            bad++;
        }
    }
    printf("one-shot sounds: %d, each lasts when tapped\n", n);
    return bad;
}

int main(void)
{
    static float l[256], r[256];
    const float sr = 44100.0f;
    int bad = 0;
    for (int p = 0; p < VA_PRESET_COUNT; p++) {
        float peak = 0.0f, tail = 0.0f;
        int nan = 0;
        ols_synth_init(&s, sr, delay_ram, 48000);
        ols_synth_load_preset(&s, (va_preset_t)p);
        ols_synth_note_on(&s, 48, 110);
        ols_synth_note_on(&s, 72, 110);
        for (int done = 0; done < (int)(sr * 8.0f); done += 256) {
            if (done >= (int)(sr * 2.0f) && done < (int)(sr * 2.0f) + 256) {
                ols_synth_note_off(&s, 48);
                ols_synth_note_off(&s, 72);
            }
            ols_synth_render_f32(&s, l, r, 256);
            for (int i = 0; i < 256; i++) {
                float a = fabsf(l[i]) > fabsf(r[i]) ? fabsf(l[i]) : fabsf(r[i]);
                nan |= !(a == a) || a > 1e9f;
                peak = a > peak ? a : peak;
                if (done >= (int)(sr * 7.5f)) {
                    tail = a > tail ? a : tail;
                }
            }
        }
        if (nan || peak < 0.01f || peak > 4.0f || tail > 0.05f) {
            printf("%s: peak %.3f tail %.3f%s\n", VA_PRESET_NAMES[p], peak, tail, nan ? " NaN" : "");
            bad++;
        }
    }
    bad += drive_modes_test();
    bad += delay_sync_test();
    bad += one_shots_test();
    bad += move_test();
    printf("sounds: %d synth sounds play and end, DIST TUBE / HARD / FOLD, DELAY SYNC, MOVE, %d failed\n", VA_PRESET_COUNT, bad);
    return bad != 0;
}
