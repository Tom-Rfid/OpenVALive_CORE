/* OpenVALive - the measures behind the level classes (the Python scripts of tools/levels read them).
 *
 * Every synth sound (and every drum kit with `kits`) is played in a few fixed scenes, rendered offline through the
 * engine itself, and measured. One line per sound, tab-separated, a header first. The Python scripts decide what to
 * do with the numbers (which class, which target): this program only measures, always the same way.
 *
 * The ear's weighting: K (ITU-R BS.1770: a high shelf +4 dB at 1.7 kHz and a high-pass at 38 Hz), on the mono mix.
 * Levels in dB of full scale (a sine at full scale: -3 dB).
 *
 * Synth sounds, the columns:
 *   phrase      the original method (tools/level_sounds.c): C3 G3 C4 G4, velocity 100, 1 s each; 100 ms windows;
 *               each note by its loudest window; the four notes averaged in power
 *   peak        the highest sample of that phrase (L or R), dB
 *   plain       the phrase method without the K weighting (the low end counted in full: the bass class)
 *   hold        C3 then C4 held 4 s each: the median of the 400 ms windows from 1.5 s to 4 s (the level once the
 *               attack is over, what a pad or a drone sits at), the two notes averaged in power
 *   chord       A3 C4 E4 held together 4 s, the median of the 400 ms windows from 1.5 s to 4 s (a pad is played in
 *               chords: its voices add up, more or less with its low end and its chorus)
 *   short       the phrase in 25 ms windows: each note by its loudest (a click is not drowned in 100 ms)
 *   dur_ms      how long a note sounds: the time its 5 ms envelope stays within 20 dB of its top (C4 held 4 s)
 *   attack_ms   how long it takes to come within 3 dB of its top (C4 held)
 *   low         the energy under 90 Hz (the sub octave of the phrase's C3: a sub oscillator, a boom) against the
 *               whole, dB (0: all of it is low; -20: little)
 *   speaker     the phrase method after a 130 Hz high-pass (the FM-1's speaker, app_audio.c)
 *   gesture     C4 held 4 s: the mean power of the 100 ms windows within 20 dB of the loudest (a texture as a whole)
 *   vel60       the phrase at velocity 60 (how it plays softly)
 *   vel127      the phrase at velocity 127
 *   c2 / c6     one note, C2 and C6, its loudest 100 ms window (how the level follows the keyboard)
 *
 * Drum kits (`measure kits`): a bar played 4 times at 120 BPM (kick on the beats, snare on 2 and 4, closed hats on
 * the eighths, the open hat on the last off-beat); columns: pattern (the mean power of the 100 ms windows within 20 dB
 * of the loudest), peak, and each instrument alone, by its loudest 25 ms window: kick, snare, hat.
 *
 *   cc -std=c99 -O2 -o build/levels_measure tools/levels/measure.c core/api/ols_synth.c <the core sources> -lm
 *   build/levels_measure          (the synth sounds)
 *   build/levels_measure kits     (the drum kits) */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../core/api/ols_synth.h"
#include "../../core/engines/drum/engine_drum.h"

#define SR 44100.0f
#define MAX_S (9 * 44100)                       /* the longest scene: 9 s (the drum pattern) */

static int16_t delay_ram[48000];
static ols_synth_t synth;
static engine_drum_t drum;
static float mono[MAX_S];                       /* the scene, mono */
static float kbuf[MAX_S];                       /* the same, K-weighted (or high-passed then K-weighted) */
static float peak_abs;                          /* the highest sample, L or R */

typedef struct { float b0, b1, b2, a1, a2, x1, x2, y1, y2; } biquad_t;

static float bq(biquad_t *f, float x)
{
    float y = f->b0 * x + f->b1 * f->x1 + f->b2 * f->x2 - f->a1 * f->y1 - f->a2 * f->y2;
    f->x2 = f->x1; f->x1 = x; f->y2 = f->y1; f->y1 = y;
    return y;
}

/* RBJ cookbook filters */
static biquad_t high_shelf(double hz, double gain_db)
{
    double A = pow(10.0, gain_db / 40.0), w = 2.0 * M_PI * hz / SR, c = cos(w), sn = sin(w), al = sn / 2.0 * sqrt(2.0);
    double a0 = (A + 1) - (A - 1) * c + 2 * sqrt(A) * al;
    return (biquad_t){ (float)(A * ((A + 1) + (A - 1) * c + 2 * sqrt(A) * al) / a0),
                       (float)(-2 * A * ((A - 1) + (A + 1) * c) / a0),
                       (float)(A * ((A + 1) + (A - 1) * c - 2 * sqrt(A) * al) / a0),
                       (float)(2 * ((A - 1) - (A + 1) * c) / a0),
                       (float)(((A + 1) - (A - 1) * c - 2 * sqrt(A) * al) / a0), 0, 0, 0, 0 };
}

static biquad_t pass(double hz, int high)
{
    double w = 2.0 * M_PI * hz / SR, c = cos(w), al = sin(w) / (2.0 * 0.7071), a0 = 1 + al;
    double b0 = high ? (1 + c) / 2 : (1 - c) / 2, b1 = high ? -(1 + c) : 1 - c;
    return (biquad_t){ (float)(b0 / a0), (float)(b1 / a0), (float)(b0 / a0), (float)(-2 * c / a0),
                       (float)((1 - al) / a0), 0, 0, 0, 0 };
}

/* mono -> kbuf: optionally a high-pass first (hz > 0), then the K weighting */
static void weigh(int n, double highpass_hz)
{
    biquad_t shelf = high_shelf(1681.0, 4.0), hp = pass(38.0, 1), pre = pass(highpass_hz > 0 ? highpass_hz : 20.0, 1);
    for (int i = 0; i < n; i++) {
        float x = highpass_hz > 0 ? bq(&pre, mono[i]) : mono[i];
        kbuf[i] = bq(&hp, bq(&shelf, x));
    }
}

static double db_pow(double p) { return p > 1e-20 ? 10.0 * log10(p) : -200.0; }

/* the power of kbuf over [from, from + len) */
static double win_pow(int from, int len, int n)
{
    double e = 0.0;
    int k = 0;
    for (int i = from; i < from + len && i < n; i++, k++) {
        e += (double)kbuf[i] * kbuf[i];
    }
    return k ? e / k : 0.0;
}

/* ------------------------------------------------------------ playing a scene */

typedef struct { float at, off; uint8_t note, vel; } hit_t;

/* renders the hits into `mono` (n samples): the synth sound already loaded */
static void play_synth(const hit_t *hits, int count, int n)
{
    static float l[64], r[64];
    peak_abs = 0.0f;
    for (int pos = 0; pos < n; pos += 64) {
        for (int h = 0; h < count; h++) {
            int on = (int)(hits[h].at * SR), off = (int)(hits[h].off * SR);
            if (on >= pos && on < pos + 64) ols_synth_note_on(&synth, hits[h].note, hits[h].vel);
            if (off >= pos && off < pos + 64) ols_synth_note_off(&synth, hits[h].note);
        }
        ols_synth_render_f32(&synth, l, r, 64);
        for (int i = 0; i < 64 && pos + i < n; i++) {
            mono[pos + i] = 0.5f * (l[i] + r[i]);
            float a = fabsf(l[i]) > fabsf(r[i]) ? fabsf(l[i]) : fabsf(r[i]);
            peak_abs = a > peak_abs ? a : peak_abs;
        }
    }
}

static void fresh(int preset)
{
    ols_synth_init(&synth, SR, delay_ram, 48000);
    ols_synth_load_preset(&synth, (va_preset_t)preset);
}

/* the original method: each note by its loudest window of `win` samples, the notes averaged in power */
static double per_note_loudest(const hit_t *hits, int count, int n, int win)
{
    double pw = 0.0;
    for (int h = 0; h < count; h++) {
        int from = (int)(hits[h].at * SR), to = h + 1 < count ? (int)(hits[h + 1].at * SR) : n;
        double top = 0.0;
        for (int w = from; w + win <= to; w += win / 2) {
            double p = win_pow(w, win, n);
            top = p > top ? p : top;
        }
        pw += top / count;
    }
    return db_pow(pw);
}

static int cmp_d(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return x < y ? -1 : x > y;
}

/* the mean power of the 100 ms windows within 20 dB of the loudest one (a gate, as loudness meters do) */
static double gated_mean(int from, int n)
{
    const int win = 4410;
    double p[128], top = 0.0, sum = 0.0;
    int k = 0, used = 0;
    for (int w = from; w + win <= n && k < 128; w += win) {
        p[k] = win_pow(w, win, n);
        top = p[k] > top ? p[k] : top;
        k++;
    }
    for (int i = 0; i < k; i++) {
        if (p[i] > top * 0.01) {
            sum += p[i];
            used++;
        }
    }
    return db_pow(used ? sum / used : 0.0);
}

/* a 5 ms envelope of kbuf from `from`: how long within 20 dB of its top, and when it first came within 3 dB */
static void envelope_times(int from, int n, double *dur_ms, double *attack_ms)
{
    const int win = 220;
    double env[1200], top = 0.0;
    int k = 0;
    for (int w = from; w + win <= n && k < 1200; w += win) {
        env[k] = win_pow(w, win, n);
        top = env[k] > top ? env[k] : top;
        k++;
    }
    int first = -1, last = -1, att = -1;
    for (int i = 0; i < k; i++) {
        if (env[i] > top * 0.01) {
            first = first < 0 ? i : first;
            last = i;
        }
        if (att < 0 && env[i] > top * 0.5) {
            att = i;
        }
    }
    *dur_ms = first < 0 ? 0.0 : (last - first + 1) * 5.0;
    *attack_ms = att < 0 ? 0.0 : att * 5.0;
}

/* ------------------------------------------------------------ the synth sounds */

static const hit_t PHRASE[4] = { { 0.0f, 1.0f, 48, 100 }, { 1.1f, 2.1f, 55, 100 }, { 2.2f, 3.2f, 60, 100 },
                                 { 3.3f, 4.3f, 67, 100 } };
#define PHRASE_N ((int)(5.2f * SR))

static double phrase_at(int preset, uint8_t vel, double highpass, double *peak_db)
{
    hit_t h[4];
    memcpy(h, PHRASE, sizeof h);
    for (int i = 0; i < 4; i++) h[i].vel = vel;
    fresh(preset);
    play_synth(h, 4, PHRASE_N);
    if (peak_db) *peak_db = 20.0 * log10(peak_abs > 1e-9f ? peak_abs : 1e-9f);
    weigh(PHRASE_N, highpass);
    return per_note_loudest(h, 4, PHRASE_N, 4410);
}

static void synth_sounds(void)
{
    printf("index\tname\tphrase\tpeak\tplain\thold\tchord\tshort\tdur_ms\tattack_ms\tlow\tspeaker\tgesture\tvel60\tvel127\tc2\tc6\n");
    for (int p = 0; p < VA_PRESET_COUNT; p++) {
        double peak, phrase = phrase_at(p, 100, 0.0, &peak);

        double short_l;                                            /* the same phrase, 25 ms windows */
        fresh(p);
        play_synth(PHRASE, 4, PHRASE_N);
        weigh(PHRASE_N, 0.0);
        short_l = per_note_loudest(PHRASE, 4, PHRASE_N, 1102);

        for (int i = 0; i < PHRASE_N; i++) kbuf[i] = mono[i];       /* unweighted */
        double plain = per_note_loudest(PHRASE, 4, PHRASE_N, 4410);
        weigh(PHRASE_N, 0.0);
        double low_e = 0.0, all_e = 0.0;                           /* the low end, on the plain mix */
        {
            biquad_t lp1 = pass(90.0, 0), lp2 = pass(90.0, 0);
            for (int i = 0; i < PHRASE_N; i++) {
                float lo = bq(&lp2, bq(&lp1, mono[i]));
                low_e += (double)lo * lo;
                all_e += (double)mono[i] * mono[i];
            }
        }
        double low = all_e > 0 ? 10.0 * log10((low_e + 1e-20) / all_e) : -200.0;

        double speaker = phrase_at(p, 100, 130.0, 0);
        double vel60 = phrase_at(p, 60, 0.0, 0);
        double vel127 = phrase_at(p, 127, 0.0, 0);

        double hold_pw = 0.0, dur = 0.0, att = 0.0, gesture = 0.0;  /* C3 then C4 held 4 s */
        const uint8_t held[2] = { 48, 60 };
        for (int k = 0; k < 2; k++) {
            hit_t h = { 0.0f, 4.0f, held[k], 100 };
            fresh(p);
            play_synth(&h, 1, (int)(4.5f * SR));
            weigh((int)(4.5f * SR), 0.0);
            double w[16];
            int c = 0;
            for (int s = (int)(1.5f * SR); s + 17640 <= (int)(4.0f * SR) && c < 16; s += 8820) {
                w[c++] = win_pow(s, 17640, (int)(4.5f * SR));
            }
            qsort(w, (size_t)c, sizeof w[0], cmp_d);
            hold_pw += (c ? w[c / 2] : 0.0) / 2.0;
            if (k == 1) {
                envelope_times(0, (int)(4.5f * SR), &dur, &att);
                gesture = gated_mean(0, (int)(4.0f * SR));
            }
        }

        double chord;                                               /* A3 C4 E4 held together */
        {
            hit_t h[3] = { { 0.0f, 4.0f, 57, 100 }, { 0.0f, 4.0f, 60, 100 }, { 0.0f, 4.0f, 64, 100 } };
            fresh(p);
            play_synth(h, 3, (int)(4.5f * SR));
            weigh((int)(4.5f * SR), 0.0);
            double w[16];
            int c = 0;
            for (int s = (int)(1.5f * SR); s + 17640 <= (int)(4.0f * SR) && c < 16; s += 8820) {
                w[c++] = win_pow(s, 17640, (int)(4.5f * SR));
            }
            qsort(w, (size_t)c, sizeof w[0], cmp_d);
            chord = db_pow(c ? w[c / 2] : 0.0);
        }

        double oct[2];                                              /* C2 and C6 alone */
        const uint8_t ends[2] = { 36, 84 };
        for (int k = 0; k < 2; k++) {
            hit_t h = { 0.0f, 1.0f, ends[k], 100 };
            fresh(p);
            play_synth(&h, 1, (int)(1.5f * SR));
            weigh((int)(1.5f * SR), 0.0);
            oct[k] = per_note_loudest(&h, 1, (int)(1.5f * SR), 4410);
        }

        printf("%d\t%s\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.0f\t%.0f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\n", p,
               VA_PRESET_NAMES[p], phrase, peak, plain, db_pow(hold_pw), chord, short_l, dur, att, low, speaker, gesture, vel60,
               vel127, oct[0], oct[1]);
    }
}

/* ------------------------------------------------------------ the drum kits */

static void play_drum(const hit_t *hits, int count, int n)
{
    static float l[64], r[64];
    peak_abs = 0.0f;
    for (int pos = 0; pos < n; pos += 64) {
        for (int h = 0; h < count; h++) {
            int on = (int)(hits[h].at * SR);
            if (on >= pos && on < pos + 64) engine_drum_note_on(&drum, hits[h].note, hits[h].vel);
        }
        ENGINE_DRUM_API.render(&drum, l, r, 64);
        for (int i = 0; i < 64 && pos + i < n; i++) {
            mono[pos + i] = 0.5f * (l[i] + r[i]);
            float a = fabsf(l[i]) > fabsf(r[i]) ? fabsf(l[i]) : fabsf(r[i]);
            peak_abs = a > peak_abs ? a : peak_abs;
        }
    }
}

static double one_hit(int kit, uint8_t note)
{
    hit_t h = { 0.0f, 0.0f, note, 100 };
    engine_drum_init(&drum);
    engine_drum_load_kit(&drum, (dr_kit_t)kit);
    play_drum(&h, 1, (int)(0.8f * SR));
    weigh((int)(0.8f * SR), 0.0);
    return per_note_loudest(&h, 1, (int)(0.8f * SR), 1102);
}

static void drum_kits(void)
{
    printf("index\tname\tpattern\tpeak\tkick\tsnare\that\n");
    for (int k = 0; k < DR_KIT_COUNT; k++) {
        static hit_t h[96];
        int c = 0;
        for (int bar = 0; bar < 4; bar++) {
            for (int e8 = 0; e8 < 8; e8++) {
                float t = (float)(bar * 8 + e8) * 0.25f;             /* an eighth at 120 BPM: 0.25 s */
                if (e8 % 2 == 0) h[c++] = (hit_t){ t, 0, 36, 100 };
                if (e8 == 2 || e8 == 6) h[c++] = (hit_t){ t, 0, 38, 100 };
                h[c++] = (hit_t){ t, 0, (uint8_t)(e8 == 7 ? 46 : 42), 90 };
            }
        }
        engine_drum_init(&drum);
        engine_drum_load_kit(&drum, (dr_kit_t)k);
        int n = (int)(8.5f * SR);
        play_drum(h, c, n);
        weigh(n, 0.0);
        double pattern = gated_mean(0, n);
        double peak = 20.0 * log10(peak_abs > 1e-9f ? peak_abs : 1e-9f);
        printf("%d\t%s\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\n", k, DR_KIT_NAMES[k], pattern, peak, one_hit(k, 36),
               one_hit(k, 38), one_hit(k, 42));
    }
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "kits") == 0) {
        drum_kits();
    } else {
        synth_sounds();
    }
    return 0;
}
