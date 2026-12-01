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
    printf("sounds: %d synth sounds play and end, DIST TUBE / HARD / FOLD, %d failed\n", VA_PRESET_COUNT, bad);
    return bad != 0;
}
