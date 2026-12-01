/* OpenVALive - a listening file: chosen sounds played one after the other in a short phrase fitting each (a bass
 * line, chords, an arpeggio), each followed by a reference already tuned by ear playing the same phrase (BASS after
 * a line, PAD after chords, PLUCK after an arpeggio), so a level can be judged by ear. Drum kits: a 2-bar pattern,
 * then the 808 kit.
 *
 *   build/levels_demo out.wav SOUND [SOUND ...]        (names as on the screen: "PWM PAD", "DRUMS 606"...)
 *   build/levels_demo out.wav new                      (the sounds added on dev-sons)
 *   build/levels_demo out.wav new noref                (without the reference after each)
 *
 * 44.1 kHz, 16-bit stereo; the engines as on the keyboard (no master limiter, no track gain). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../core/api/ols_synth.h"
#include "../../core/engines/bank.h"

#define SR 44100
#define MAX_SAMPLES (SR * 600)

static int16_t delay_ram[48000];
static ols_synth_t synth;
static engine_drum_t drum;
static int16_t *out;
static long pos;

typedef struct { float at, len; uint8_t note, vel; } ev_t;

/* the phrase a sound gets, by its family's character, and the reference that follows it */
static int phrase_for(const char *name, ev_t *e, int *ref)
{
    int n = 0;
    *ref = VA_PRESET_PLUCK;
    if (strstr(name, "BASS") || strstr(name, "MONO") || strstr(name, "ACID")) {        /* a line in eighths */
        *ref = VA_PRESET_BASS;
        static const uint8_t line[16] = { 36, 36, 48, 36, 39, 36, 43, 36, 36, 36, 48, 46, 39, 36, 41, 43 };
        for (int i = 0; i < 16; i++) e[n++] = (ev_t){ i * 0.25f, 0.2f, line[i], (uint8_t)(i % 4 == 0 ? 120 : 90) };
    } else if (strstr(name, "PAD") || strstr(name, "DUNGEON") || strstr(name, "BRASS") || strstr(name, "BREATH")) {
        *ref = VA_PRESET_PAD;
        static const uint8_t ch[2][3] = { { 57, 60, 64 }, { 53, 57, 60 } };              /* Am, F: 2 s each */
        for (int c = 0; c < 2; c++)
            for (int k = 0; k < 3; k++) e[n++] = (ev_t){ c * 2.0f, 1.9f, ch[c][k], 100 };
    } else {                                                                           /* an arpeggio in eighths */
        static const uint8_t arp[8] = { 60, 64, 67, 72, 67, 64, 69, 76 };
        for (int i = 0; i < 16; i++) e[n++] = (ev_t){ i * 0.25f, 0.2f, arp[i % 8], 100 };
    }
    return n;
}

static void put(float l, float r)
{
    if (pos >= MAX_SAMPLES) return;
    out[2 * pos] = (int16_t)(fmaxf(-1.0f, fminf(1.0f, l)) * 32767.0f);
    out[2 * pos + 1] = (int16_t)(fmaxf(-1.0f, fminf(1.0f, r)) * 32767.0f);
    pos++;
}

static void play_synth_sound(int preset, const ev_t *e, int n, float seconds)
{
    float l[64], r[64];
    ols_synth_init(&synth, (float)SR, delay_ram, 48000);
    ols_synth_load_preset(&synth, (va_preset_t)preset);
    for (long s = 0; s < (long)(seconds * SR); s += 64) {
        for (int i = 0; i < n; i++) {
            long on = (long)(e[i].at * SR), off = (long)((e[i].at + e[i].len) * SR);
            if (on >= s && on < s + 64) ols_synth_note_on(&synth, e[i].note, e[i].vel);
            if (off >= s && off < s + 64) ols_synth_note_off(&synth, e[i].note);
        }
        ols_synth_render_f32(&synth, l, r, 64);
        for (int i = 0; i < 64; i++) put(l[i], r[i]);
    }
}

static void play_kit(int kit)
{
    float l[64], r[64];
    engine_drum_init(&drum);
    engine_drum_load_kit(&drum, (dr_kit_t)kit);
    for (long s = 0; s < (long)(4.5f * SR); s += 64) {
        for (int i = 0; i < 16; i++) {
            long t = (long)(i * 0.25f * SR);
            if (t >= s && t < s + 64) {
                if (i % 2 == 0) engine_drum_note_on(&drum, 36, 110);
                if (i % 8 == 4) engine_drum_note_on(&drum, 38, 100);
                engine_drum_note_on(&drum, (uint8_t)(i % 4 == 3 ? 46 : 42), 85);
            }
        }
        ENGINE_DRUM_API.render(&drum, l, r, 64);
        for (int i = 0; i < 64; i++) put(l[i], r[i]);
    }
}

static void silence(float seconds)
{
    for (long s = 0; s < (long)(seconds * SR); s++) put(0.0f, 0.0f);
}

static void le32(FILE *f, uint32_t v) { fputc(v & 255, f); fputc(v >> 8 & 255, f); fputc(v >> 16 & 255, f); fputc(v >> 24, f); }
static void le16(FILE *f, uint32_t v) { fputc(v & 255, f); fputc(v >> 8 & 255, f); }

static void write_wav(const char *path)
{
    FILE *f = fopen(path, "wb");
    uint32_t bytes = (uint32_t)pos * 4u;
    fwrite("RIFF", 1, 4, f); le32(f, 36 + bytes); fwrite("WAVEfmt ", 1, 8, f);
    le32(f, 16); le16(f, 1); le16(f, 2); le32(f, SR); le32(f, SR * 4); le16(f, 4); le16(f, 16);
    fwrite("data", 1, 4, f); le32(f, bytes);
    fwrite(out, 4, (size_t)pos, f);
    fclose(f);
}

static void one(int sound, int ref)
{
    ev_t e[64];
    const char *name = ols_sound_name(sound);
    fprintf(stderr, "%6.1f s  %s\n", (double)pos / SR, name);
    if (ols_sound_kind(sound) == OLS_KIND_DRUM) {
        play_kit(sound - OLS_SOUND_FIRST_DRUM);
        if (ref) { silence(0.3f); play_kit(DR_KIT_808); }
    } else {
        int against;
        int n = phrase_for(name, e, &against);
        play_synth_sound(sound, e, n, 5.0f);
        if (ref) { silence(0.3f); play_synth_sound(against, e, n, 5.0f); }
    }
    silence(0.8f);
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: levels_demo out.wav new|SOUND... [noref]\n");
        return 1;
    }
    out = malloc((size_t)MAX_SAMPLES * 4);
    int ref = strcmp(argv[argc - 1], "noref") != 0;
    for (int a = 2; a < argc; a++) {
        if (strcmp(argv[a], "new") == 0) {
            for (int s = VA_PRESET_PWM_PAD; s < VA_PRESET_COUNT; s++) one(s, ref);
            one(OLS_SOUND_FIRST_DRUM + DR_KIT_606, ref);
            one(OLS_SOUND_FIRST_DRUM + DR_KIT_PSY, ref);
            continue;
        }
        for (int s = 0; s < OLS_SOUND_COUNT; s++)
            if (strcmp(ols_sound_name(s), argv[a]) == 0) one(s, ref);
    }
    write_wav(argv[1]);
    fprintf(stderr, "%s: %.1f s\n", argv[1], (double)pos / SR);
    return 0;
}
