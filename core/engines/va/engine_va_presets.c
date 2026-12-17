/*
 * OpenVALive - VA engine: factory presets.
 *
 * Every preset starts from INIT and changes a few parameters, so it is easy
 * to read what makes each sound.
 */
#include "engine_va_internal.h"

static const float PRESET_INIT[VA_P_COUNT] = {
    [VA_P_OSC1_WAVE] = 0.0f,   [VA_P_OSC2_WAVE] = 0.0f,
    [VA_P_OSC2_COARSE] = 0.5f, [VA_P_OSC2_FINE] = 0.56f,  [VA_P_PW] = 0.5f,
    [VA_P_MIX_OSC1] = 0.8f,    [VA_P_MIX_OSC2] = 0.6f,    [VA_P_MIX_SUB] = 0.0f,   [VA_P_MIX_NOISE] = 0.0f,
    [VA_P_CUTOFF] = 0.65f,     [VA_P_RESO] = 0.2f,        [VA_P_FILTER_MODE] = 0.0f,
    [VA_P_FENV_AMT] = 0.65f,   [VA_P_KEYTRACK] = 0.5f,    [VA_P_DRIVE] = 0.0f,
    [VA_P_F_ATTACK] = 0.0f,    [VA_P_F_DECAY] = 0.55f,    [VA_P_F_SUSTAIN] = 0.3f, [VA_P_F_RELEASE] = 0.5f,
    [VA_P_A_ATTACK] = 0.05f,   [VA_P_A_DECAY] = 0.5f,     [VA_P_A_SUSTAIN] = 0.8f, [VA_P_A_RELEASE] = 0.45f,
    [VA_P_LFO1_RATE] = 0.55f,  [VA_P_LFO1_WAVE] = 0.0f,   [VA_P_LFO1_PITCH] = 0.0f, [VA_P_LFO1_PW] = 0.0f,
    [VA_P_LFO2_RATE] = 0.35f,  [VA_P_LFO2_WAVE] = 0.0f,   [VA_P_LFO2_CUTOFF] = 0.0f,
    [VA_P_GLIDE] = 0.0f,       [VA_P_MONO] = 0.0f,        [VA_P_VEL_SENS] = 0.5f,
    [VA_P_DELAY_TIME] = 0.6f,  [VA_P_DELAY_FB] = 0.35f,   [VA_P_DELAY_TONE] = 0.4f, [VA_P_DELAY_MIX] = 0.0f,
    [VA_P_CHORUS_MODE] = 0.0f, [VA_P_CHORUS_MIX] = 0.5f,  [VA_P_VOLUME] = 0.7f,
    [VA_P_PHASER_RATE] = 0.35f, [VA_P_PHASER_DEPTH] = 0.6f, [VA_P_PHASER_MIX] = 0.0f,
    [VA_P_CRUSH] = 0.0f,       [VA_P_VEL_FILTER] = 0.0f,
    [VA_P_MOD1_AMT] = 0.5f,    [VA_P_MOD2_AMT] = 0.5f,    [VA_P_MOD3_AMT] = 0.5f,  [VA_P_MOD4_AMT] = 0.5f,
    [VA_P_MOVE_RATE] = (4.0f + 0.5f) / (float)VA_MOVE_RATES,   /* 1/16 (MIX 0: MOVE off) */
    [VA_P_MOVE_DEPTH] = 0.6f,
};

/* INIT's value of a parameter (a saved sound from before a parameter existed takes it) */
float engine_va_init_value(uint16_t id)
{
    return id < VA_P_COUNT ? PRESET_INIT[id] : 0.0f;
}

const char *const VA_PRESET_NAMES[VA_PRESET_COUNT] = {
    [VA_PRESET_ACID] = "ACID 303", [VA_PRESET_BASS] = "BASS", [VA_PRESET_SUB] = "SUB", [VA_PRESET_LEAD] = "LEAD",
    [VA_PRESET_PLUCK] = "PLUCK", [VA_PRESET_BRASS] = "BRASS", [VA_PRESET_ORGAN] = "ORGAN", [VA_PRESET_PAD] = "PAD",
    [VA_PRESET_STRINGS] = "STRINGS", [VA_PRESET_SWEEP] = "SWEEP", [VA_PRESET_GRUNGE] = "GRUNGE",
    [VA_PRESET_SCREECH] = "SCREECH", [VA_PRESET_DRONE] = "DRONE", [VA_PRESET_WIND] = "WIND", [VA_PRESET_HOLD] = "HOLD",
    [VA_PRESET_WHALE] = "WHALE", [VA_PRESET_INIT] = "INIT", [VA_PRESET_ACID_SQUARE] = "ACID SQUARE",
    [VA_PRESET_ACID_SCREAM] = "ACID SCREAM", [VA_PRESET_ACID_DEEP] = "ACID DEEP", [VA_PRESET_REESE] = "REESE",
    [VA_PRESET_WOBBLE] = "WOBBLE", [VA_PRESET_DEEP_SUB] = "DEEP SUB", [VA_PRESET_DUB_SIREN] = "DUB SIREN",
    [VA_PRESET_STAB] = "STAB", [VA_PRESET_POLY] = "POLY", [VA_PRESET_THUNDER] = "THUNDER", [VA_PRESET_RAIN] = "RAIN",
    [VA_PRESET_CREAK] = "CREAK", [VA_PRESET_STRINGS70] = "STRINGS 70", [VA_PRESET_VKEYS] = "VINTAGE KEYS",
    [VA_PRESET_TALK] = "TALK", [VA_PRESET_PSY_BASS] = "PSY BASS", [VA_PRESET_ZAP] = "ZAP", [VA_PRESET_LASER] = "LASER",
    [VA_PRESET_BLIP] = "BLIP", [VA_PRESET_METAL] = "METAL", [VA_PRESET_ARP] = "ARP", [VA_PRESET_CHOIR] = "CHOIR",
    [VA_PRESET_NOISE] = "NOISE", [VA_PRESET_RISER] = "RISER", [VA_PRESET_DOWNLIFTER] = "DOWNLIFTER",
    [VA_PRESET_SHAKER] = "SHAKER", [VA_PRESET_PLATE] = "PLATE", [VA_PRESET_DUB_CHORD] = "DUB CHORD",
    [VA_PRESET_DEEP_PAD] = "DEEP PAD", [VA_PRESET_DEEP_STAB] = "DEEP STAB", [VA_PRESET_BOOM] = "BOOM",
    [VA_PRESET_RUMBLE] = "RUMBLE", [VA_PRESET_HOOVER] = "HOOVER", [VA_PRESET_GOA_LEAD] = "GOA LEAD",
    [VA_PRESET_SQUELCH] = "SQUELCH", [VA_PRESET_RUBBER] = "RUBBER", [VA_PRESET_BLEEP] = "BLEEP",
    [VA_PRESET_CLICK] = "CLICK", [VA_PRESET_SAX] = "RAVE SAX", [VA_PRESET_LUTE] = "LUTE", [VA_PRESET_FLUTE] = "FLUTE",
    [VA_PRESET_BAGPIPE] = "BAGPIPE", [VA_PRESET_DROPS] = "DROPS", [VA_PRESET_TRIBAL] = "TRIBAL",
    [VA_PRESET_PWM_PAD] = "PWM PAD", [VA_PRESET_SYNTH_BASS] = "SYNTH BASS", [VA_PRESET_FAT_MONO] = "FAT MONO",
    [VA_PRESET_FOREST_BASS] = "FOREST BASS", [VA_PRESET_AIRPORT_PAD] = "AIRPORT PAD", [VA_PRESET_BREATH] = "BREATH",
    [VA_PRESET_OB_BRASS] = "OB BRASS", [VA_PRESET_HARP] = "HARP", [VA_PRESET_GLASS] = "GLASS",
    [VA_PRESET_DUNGEON] = "DUNGEON", [VA_PRESET_MUSIC_BOX] = "MUSIC BOX", [VA_PRESET_ACID_FOLD] = "ACID FOLD",
    [VA_PRESET_LIVING_PAD] = "LIVING PAD",
    [VA_PRESET_SPARKLE] = "SPARKLE", [VA_PRESET_WAND] = "WAND", [VA_PRESET_BUBBLES] = "BUBBLES",
    [VA_PRESET_RAINBOW] = "RAINBOW", [VA_PRESET_MEOW] = "MEOW", [VA_PRESET_BIRD] = "BIRD", [VA_PRESET_FROG] = "FROG",
    [VA_PRESET_BEE] = "BEE", [VA_PRESET_DUCK] = "DUCK", [VA_PRESET_TOY_PIANO] = "TOY PIANO", [VA_PRESET_XYLO] = "XYLO",
    [VA_PRESET_BOING] = "BOING", [VA_PRESET_ACCORDION] = "ACCORDION", [VA_PRESET_TUBA] = "TUBA",
    [VA_PRESET_BOUNCE_BASS] = "BOUNCE BASS", [VA_PRESET_FALL] = "FALL", [VA_PRESET_SLIDE] = "SLIDE",
    [VA_PRESET_HONK] = "HONK", [VA_PRESET_ZIP] = "ZIP", [VA_PRESET_SPLASH] = "SPLASH",
    [VA_PRESET_JINGLE] = "JINGLE", [VA_PRESET_XMAS_BELLS] = "XMAS BELLS", [VA_PRESET_ELF] = "ELF",
    [VA_PRESET_CRYSTAL] = "CRYSTAL", [VA_PRESET_HANDCLAP] = "HANDCLAP", [VA_PRESET_OINK] = "OINK",
    [VA_PRESET_PSY_PLUCK] = "PSY PLUCK", [VA_PRESET_SUPERSAW] = "SUPERSAW", [VA_PRESET_ACID_303_DIST] = "ACID 303 DIST",
    [VA_PRESET_PSY_FX] = "PSY FX", [VA_PRESET_ROLLING_BASS] = "ROLLING BASS", [VA_PRESET_TALKING_DRUM] = "TALKING DRUM",
    [VA_PRESET_SHIMMER_PAD] = "SHIMMER PAD", [VA_PRESET_TAPE_PAD] = "TAPE PAD", [VA_PRESET_AAH_PAD] = "AAH PAD", [VA_PRESET_SPACE_DRONE] = "SPACE DRONE",
    [VA_PRESET_PIANO] = "PIANO", [VA_PRESET_FM_PIANO] = "FM PIANO",
    [VA_PRESET_BOING_DRUM] = "BOING DRUM", [VA_PRESET_TAIKO] = "TAIKO", [VA_PRESET_POP_DRUM] = "POP DRUM",
};

/* Choices are spread over 0..1: these values land in the middle of each one. */
#define WAVE_SAW 0.0f
#define WAVE_SQUARE 0.5f
#define WAVE_TRIANGLE 0.85f
#define FILTER_BP 0.3f
#define FILTER_HP 0.55f
#define LFO_TRIANGLE 0.3f
#define LFO_SH 0.85f
#define CHORUS_I 0.3f
#define CHORUS_II 0.55f
#define CHORUS_BOTH 0.85f
#define SEMITONES(n) (0.5f + (float)(n) / 48.0f)   /* OSC2_COARSE: -24 .. +24 */

/* A preset is INIT and then the changes in its table, applied in order (data, not code: the tables take a
 * quarter of the flash the same changes took as calls). Each value is kept on 16 bits, Q(v), as live sets keep the
 * parameters: 4 bytes a change instead of 8 (5 KB less flash, the SMK-37's limit), within 1/65535 of the value written. */
typedef struct {
    uint8_t id;
    uint16_t value;             /* Q(v): v * 65535 */
} va_change_t;
#define Q(v) ((uint16_t)((v) * 65535.0f + 0.5f))

/* Mono saw + sub, snappy resonant filter, drive, glide. */
static const va_change_t BASS[] = {
    {VA_P_MONO, Q(1.0f)},
    {VA_P_MIX_OSC2, Q(0.0f)},
    {VA_P_MIX_SUB, Q(0.75f)},
    {VA_P_CUTOFF, Q(0.35f)},
    {VA_P_RESO, Q(0.55f)},
    {VA_P_FENV_AMT, Q(0.78f)},
    {VA_P_F_DECAY, Q(0.42f)},
    {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_RELEASE, Q(0.3f)},
    {VA_P_DRIVE, Q(0.45f)},
    {VA_P_GLIDE, Q(0.35f)},
    {VA_P_VEL_SENS, Q(0.8f)},
    {VA_P_VOLUME, Q(0.545f)},
};

/* Two detuned saws, slow attacks, moving filter, chorus I and delay. */
static const va_change_t PAD[] = {
    {VA_P_OSC2_FINE, Q(0.62f)},
    {VA_P_MIX_OSC2, Q(0.8f)},
    {VA_P_CUTOFF, Q(0.55f)},
    {VA_P_FENV_AMT, Q(0.58f)},
    {VA_P_F_ATTACK, Q(0.6f)},
    {VA_P_A_ATTACK, Q(0.6f)},
    {VA_P_A_RELEASE, Q(0.7f)},
    {VA_P_LFO2_CUTOFF, Q(0.3f)},
    {VA_P_CHORUS_MODE, Q(0.3f)}, /* chorus I */
    {VA_P_CHORUS_MIX, Q(0.7f)},
    {VA_P_DELAY_MIX, Q(0.25f)},
    {VA_P_VOLUME, Q(0.662f)},
};

/* Mono legato: PWM square + saw one octave up, vibrato, delay. */
static const va_change_t LEAD[] = {
    {VA_P_MONO, Q(1.0f)},
    {VA_P_OSC1_WAVE, Q(0.5f)}, /* square */
    {VA_P_OSC2_WAVE, Q(0.0f)}, /* saw */
    {VA_P_OSC2_COARSE, Q(0.75f)}, /* +12 semitones */
    {VA_P_LFO1_PITCH, Q(0.12f)},
    {VA_P_LFO1_PW, Q(0.6f)},
    {VA_P_CUTOFF, Q(0.7f)},
    {VA_P_GLIDE, Q(0.25f)},
    {VA_P_DELAY_MIX, Q(0.3f)},
    {VA_P_VOLUME, Q(0.55f)},
};

/* TB-303-style: one saw, high resonance, a short envelope, accent from velocity. */
static const va_change_t ACID[] = {
    {VA_P_MONO, Q(1.0f)},
    {VA_P_MIX_OSC2, Q(0.0f)},
    {VA_P_CUTOFF, Q(0.3f)},
    {VA_P_RESO, Q(0.85f)},
    {VA_P_FENV_AMT, Q(0.82f)},
    {VA_P_F_DECAY, Q(0.32f)},
    {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_DECAY, Q(0.4f)},
    {VA_P_A_SUSTAIN, Q(0.6f)},
    {VA_P_A_RELEASE, Q(0.2f)},
    {VA_P_DRIVE, Q(0.5f)},
    {VA_P_GLIDE, Q(0.2f)},
    {VA_P_VEL_SENS, Q(0.9f)},
    {VA_P_VEL_FILTER, Q(0.6f)}, /* accents: hard notes squelch */
    {VA_P_CUTOFF, Q(0.24f)},
    {VA_P_DELAY_MIX, Q(0.15f)},
    {VA_P_VOLUME, Q(0.587f)},
};

/* The 303's other wave: a square, hollower, the same squelch. */
static const va_change_t ACID_SQUARE[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_CUTOFF, Q(0.26f)},
    {VA_P_RESO, Q(0.82f)}, {VA_P_FENV_AMT, Q(0.8f)}, {VA_P_F_DECAY, Q(0.3f)}, {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_DECAY, Q(0.4f)}, {VA_P_A_SUSTAIN, Q(0.6f)}, {VA_P_A_RELEASE, Q(0.2f)}, {VA_P_DRIVE, Q(0.45f)}, {VA_P_GLIDE, Q(0.2f)},
    {VA_P_VEL_SENS, Q(0.9f)}, {VA_P_VEL_FILTER, Q(0.6f)}, {VA_P_DELAY_MIX, Q(0.15f)}, {VA_P_VOLUME, Q(0.559f)},
};

/* Acid that screams: resonance at the edge, a short hard envelope, pushed drive (for the build-ups). */
static const va_change_t ACID_SCREAM[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_CUTOFF, Q(0.2f)}, {VA_P_RESO, Q(0.95f)}, {VA_P_FENV_AMT, Q(0.95f)},
    {VA_P_F_DECAY, Q(0.22f)}, {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.35f)},
    {VA_P_A_SUSTAIN, Q(0.55f)}, {VA_P_A_RELEASE, Q(0.15f)}, {VA_P_DRIVE, Q(0.85f)}, {VA_P_GLIDE, Q(0.15f)}, {VA_P_VEL_SENS, Q(0.9f)},
    {VA_P_VEL_FILTER, Q(0.8f)}, {VA_P_DELAY_MIX, Q(0.1f)}, {VA_P_VOLUME, Q(0.563f)},
};

/* Round, hypnotic acid: the filter low, a long decay, a longer glide (minimal, dub techno). */
static const va_change_t ACID_DEEP[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_SUB, Q(0.3f)}, {VA_P_CUTOFF, Q(0.18f)}, {VA_P_RESO, Q(0.72f)},
    {VA_P_FENV_AMT, Q(0.68f)}, {VA_P_F_DECAY, Q(0.55f)}, {VA_P_F_SUSTAIN, Q(0.1f)}, {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_DECAY, Q(0.55f)}, {VA_P_A_SUSTAIN, Q(0.7f)}, {VA_P_A_RELEASE, Q(0.3f)}, {VA_P_DRIVE, Q(0.3f)}, {VA_P_GLIDE, Q(0.35f)},
    {VA_P_VEL_SENS, Q(0.7f)}, {VA_P_VEL_FILTER, Q(0.4f)}, {VA_P_DELAY_MIX, Q(0.25f)}, {VA_P_DELAY_FB, Q(0.5f)},
    {VA_P_VOLUME, Q(0.648f)},
};

/* Drum & bass Reese: two saws detuned against each other, low-passed, mono. */
static const va_change_t REESE[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC2_FINE, Q(0.68f)}, {VA_P_MIX_OSC1, Q(0.8f)}, {VA_P_MIX_OSC2, Q(0.8f)}, {VA_P_MIX_SUB, Q(0.35f)},
    {VA_P_CUTOFF, Q(0.38f)}, {VA_P_RESO, Q(0.25f)}, {VA_P_FENV_AMT, Q(0.55f)}, {VA_P_F_DECAY, Q(0.6f)}, {VA_P_F_SUSTAIN, Q(0.6f)},
    {VA_P_A_ATTACK, Q(0.02f)}, {VA_P_A_SUSTAIN, Q(0.9f)}, {VA_P_A_RELEASE, Q(0.3f)}, {VA_P_DRIVE, Q(0.45f)},
    {VA_P_GLIDE, Q(0.12f)}, {VA_P_VOLUME, Q(0.498f)},
};

/* Wobble: an LFO on the tempo (1/8, from each note) opens and shuts the filter. */
static const va_change_t WOBBLE[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC2_FINE, Q(0.6f)}, {VA_P_MIX_OSC2, Q(0.7f)}, {VA_P_MIX_SUB, Q(0.5f)}, {VA_P_CUTOFF, Q(0.2f)},
    {VA_P_RESO, Q(0.55f)}, {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_LFO2_CUTOFF, Q(0.75f)}, {VA_P_LFO2_WAVE, Q(LFO_TRIANGLE)},
    {VA_P_LFO2_SYNC, Q((9.0f + 0.5f) / (float)VA_LFO_SYNCS)}, {VA_P_LFO2_TRIG, Q((1.0f + 0.5f) / (float)VA_TRIG_COUNT)},
    {VA_P_A_ATTACK, Q(0.01f)}, {VA_P_A_SUSTAIN, Q(0.9f)}, {VA_P_A_RELEASE, Q(0.25f)}, {VA_P_DRIVE, Q(0.6f)},
    {VA_P_VOLUME, Q(0.491f)},
};

/* Dub's deep sub: a sine-like triangle, round, the sub under it, little filter movement. */
static const va_change_t DEEP_SUB[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_SUB, Q(1.0f)},
    {VA_P_CUTOFF, Q(0.2f)}, {VA_P_RESO, Q(0.05f)}, {VA_P_FENV_AMT, Q(0.52f)}, {VA_P_A_ATTACK, Q(0.02f)}, {VA_P_A_DECAY, Q(0.6f)},
    {VA_P_A_SUSTAIN, Q(0.85f)}, {VA_P_A_RELEASE, Q(0.35f)}, {VA_P_GLIDE, Q(0.1f)}, {VA_P_DRIVE, Q(0.15f)}, {VA_P_VOLUME, Q(0.705f)},
};

/* Dub siren: a square swept up and down by a slow LFO on the pitch, into a long delay. */
static const va_change_t DUB_SIREN[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_CUTOFF, Q(0.7f)},
    {VA_P_RESO, Q(0.3f)}, {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_LFO1_WAVE, Q(LFO_TRIANGLE)}, {VA_P_LFO1_RATE, Q(0.42f)},
    {VA_P_LFO1_PITCH, Q(0.6f)}, {VA_P_A_ATTACK, Q(0.02f)}, {VA_P_A_SUSTAIN, Q(0.9f)}, {VA_P_A_RELEASE, Q(0.5f)},
    {VA_P_DELAY_MIX, Q(0.45f)}, {VA_P_DELAY_FB, Q(0.65f)}, {VA_P_DELAY_TIME, Q(0.75f)}, {VA_P_VOLUME, Q(0.517f)},
};

/* House / techno chord stab: two saws and a little sub, a snappy filter envelope on the attack, then a body that
 * holds while the keys are (sustain), chorus, an echo. */
static const va_change_t STAB[] = {
    {VA_P_OSC2_FINE, Q(0.6f)}, {VA_P_MIX_OSC2, Q(0.75f)}, {VA_P_MIX_SUB, Q(0.2f)}, {VA_P_CUTOFF, Q(0.4f)}, {VA_P_RESO, Q(0.35f)},
    {VA_P_FENV_AMT, Q(0.8f)}, {VA_P_F_DECAY, Q(0.32f)}, {VA_P_F_SUSTAIN, Q(0.2f)}, {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_DECAY, Q(0.45f)}, {VA_P_A_SUSTAIN, Q(0.4f)}, {VA_P_A_RELEASE, Q(0.35f)}, {VA_P_VEL_FILTER, Q(0.5f)},
    {VA_P_CHORUS_MODE, Q((1.0f + 0.5f) / 4.0f)}, {VA_P_CHORUS_MIX, Q(0.5f)}, {VA_P_DELAY_MIX, Q(0.3f)},
    {VA_P_DELAY_FB, Q(0.4f)}, {VA_P_VOLUME, Q(0.944f)},
};

/* Warm poly chords, Juno style: two saws gently detuned, the filter half open, a soft attack, both choruses. */
static const va_change_t POLY[] = {
    {VA_P_OSC2_FINE, Q(0.58f)}, {VA_P_MIX_OSC2, Q(0.7f)}, {VA_P_MIX_SUB, Q(0.15f)}, {VA_P_CUTOFF, Q(0.5f)},
    {VA_P_RESO, Q(0.2f)}, {VA_P_FENV_AMT, Q(0.6f)}, {VA_P_F_DECAY, Q(0.55f)}, {VA_P_F_SUSTAIN, Q(0.45f)},
    {VA_P_A_ATTACK, Q(0.12f)}, {VA_P_A_DECAY, Q(0.6f)}, {VA_P_A_SUSTAIN, Q(0.8f)}, {VA_P_A_RELEASE, Q(0.5f)},
    {VA_P_CHORUS_MODE, Q((3.0f + 0.5f) / 4.0f)}, {VA_P_CHORUS_MIX, Q(0.6f)}, {VA_P_VOLUME, Q(0.717f)},
};

/* String ensemble: detuned saws, slow attack, both choruses. */
static const va_change_t STRINGS[] = {
    {VA_P_OSC2_FINE, Q(0.64f)},
    {VA_P_MIX_OSC2, Q(0.8f)},
    {VA_P_CUTOFF, Q(0.6f)},
    {VA_P_FENV_AMT, Q(0.55f)},
    {VA_P_A_ATTACK, Q(0.55f)},
    {VA_P_A_RELEASE, Q(0.65f)},
    {VA_P_LFO1_RATE, Q(0.5f)},
    {VA_P_LFO1_PITCH, Q(0.05f)},
    {VA_P_CHORUS_MODE, Q(CHORUS_BOTH)},
    {VA_P_CHORUS_MIX, Q(0.8f)},
    {VA_P_VOLUME, Q(0.636f)},
};

/* Brass: the filter opens slowly after the attack, like a breath. */
static const va_change_t BRASS[] = {
    {VA_P_OSC2_FINE, Q(0.58f)},
    {VA_P_MIX_OSC2, Q(0.8f)},
    {VA_P_CUTOFF, Q(0.4f)},
    {VA_P_RESO, Q(0.15f)},
    {VA_P_FENV_AMT, Q(0.75f)},
    {VA_P_F_ATTACK, Q(0.35f)},
    {VA_P_F_SUSTAIN, Q(0.5f)},
    {VA_P_A_ATTACK, Q(0.25f)},
    {VA_P_A_RELEASE, Q(0.4f)},
    {VA_P_DRIVE, Q(0.2f)},
    {VA_P_LFO1_PITCH, Q(0.04f)},
    {VA_P_VOLUME, Q(0.575f)},
};

/* Pluck: a bright attack that dies down to a soft tone held with the key, a ringing release, chorus and echoes
 * behind it. */
static const va_change_t PLUCK[] = {
    {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)},
    {VA_P_OSC2_COARSE, Q(SEMITONES(12))},
    {VA_P_MIX_OSC2, Q(0.35f)},
    {VA_P_CUTOFF, Q(0.4f)},
    {VA_P_RESO, Q(0.3f)},
    {VA_P_FENV_AMT, Q(0.8f)},
    {VA_P_F_DECAY, Q(0.45f)},
    {VA_P_F_SUSTAIN, Q(0.15f)},
    {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_DECAY, Q(0.6f)},
    {VA_P_A_SUSTAIN, Q(0.25f)},
    {VA_P_A_RELEASE, Q(0.5f)},
    {VA_P_CHORUS_MIX, Q(0.35f)},
    {VA_P_DELAY_MIX, Q(0.35f)},
    {VA_P_DELAY_FB, Q(0.5f)},
    {VA_P_VOLUME, Q(0.946f)},
};

/* Organ: triangle + square an octave up + sub, no envelope, chorus II as a rotary. */
static const va_change_t ORGAN[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)},
    {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)},
    {VA_P_OSC2_COARSE, Q(SEMITONES(12))},
    {VA_P_OSC2_FINE, Q(0.5f)},
    {VA_P_MIX_OSC2, Q(0.45f)},
    {VA_P_MIX_SUB, Q(0.4f)},
    {VA_P_CUTOFF, Q(0.75f)},
    {VA_P_FENV_AMT, Q(0.5f)},
    {VA_P_A_ATTACK, Q(0.02f)},
    {VA_P_A_SUSTAIN, Q(1.0f)},
    {VA_P_A_RELEASE, Q(0.15f)},
    {VA_P_CHORUS_MODE, Q(CHORUS_II)},
    {VA_P_CHORUS_MIX, Q(0.6f)},
    {VA_P_VOLUME, Q(0.682f)},
};

/* Sub bass: a round triangle and its sub-octave, a touch of drive. */
static const va_change_t SUB[] = {
    {VA_P_MONO, Q(1.0f)},
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)},
    {VA_P_MIX_OSC2, Q(0.0f)},
    {VA_P_MIX_SUB, Q(0.8f)},
    {VA_P_CUTOFF, Q(0.25f)},
    {VA_P_FENV_AMT, Q(0.55f)},
    {VA_P_A_ATTACK, Q(0.01f)},
    {VA_P_A_RELEASE, Q(0.25f)},
    {VA_P_GLIDE, Q(0.15f)},
    {VA_P_DRIVE, Q(0.25f)},
    {VA_P_VOLUME, Q(0.651f)},
};

/* Sweep: a slow pad through the phaser. */
static const va_change_t SWEEP[] = {
    /* PAD first */
    {VA_P_OSC2_FINE, Q(0.62f)},
    {VA_P_MIX_OSC2, Q(0.8f)},
    {VA_P_CUTOFF, Q(0.55f)},
    {VA_P_FENV_AMT, Q(0.58f)},
    {VA_P_F_ATTACK, Q(0.6f)},
    {VA_P_A_ATTACK, Q(0.6f)},
    {VA_P_A_RELEASE, Q(0.7f)},
    {VA_P_LFO2_CUTOFF, Q(0.3f)},
    {VA_P_CHORUS_MODE, Q(0.3f)}, /* chorus I */
    {VA_P_CHORUS_MIX, Q(0.7f)},
    {VA_P_DELAY_MIX, Q(0.25f)},
    {VA_P_VOLUME, Q(0.71f)},
    {VA_P_CHORUS_MODE, Q(0.0f)},
    {VA_P_PHASER_RATE, Q(0.25f)},
    {VA_P_PHASER_DEPTH, Q(0.75f)},
    {VA_P_PHASER_MIX, Q(0.9f)},
};

/* Wind: filtered noise; the keys move the band, a slow LFO breathes. */
static const va_change_t WIND[] = {
    {VA_P_MIX_OSC1, Q(0.0f)},
    {VA_P_MIX_OSC2, Q(0.0f)},
    {VA_P_MIX_NOISE, Q(0.9f)},
    {VA_P_FILTER_MODE, Q(FILTER_BP)},
    {VA_P_CUTOFF, Q(0.45f)},
    {VA_P_RESO, Q(0.7f)},
    {VA_P_KEYTRACK, Q(1.0f)},
    {VA_P_FENV_AMT, Q(0.5f)},
    {VA_P_LFO2_RATE, Q(0.15f)},
    {VA_P_LFO2_CUTOFF, Q(0.45f)},
    {VA_P_A_ATTACK, Q(0.7f)},
    {VA_P_A_RELEASE, Q(0.8f)},
    {VA_P_DELAY_MIX, Q(0.3f)},
    {VA_P_CHORUS_MODE, Q(CHORUS_BOTH)},
    {VA_P_VOLUME, Q(1.0f)},
};


static const va_change_t HOLD[] = {
    {VA_P_MIX_OSC1, Q(0.35f)},
    {VA_P_MIX_OSC2, Q(0.0f)},
    {VA_P_MIX_SUB, Q(0.4f)},
    {VA_P_MIX_NOISE, Q(0.7f)},
    {VA_P_FILTER_MODE, Q(FILTER_BP)},
    {VA_P_CUTOFF, Q(0.3f)},
    {VA_P_RESO, Q(0.88f)},
    {VA_P_KEYTRACK, Q(0.6f)},
    {VA_P_FENV_AMT, Q(0.5f)},
    {VA_P_LFO2_RATE, Q(0.3f)},
    {VA_P_LFO2_WAVE, Q(LFO_SH)},
    {VA_P_LFO2_CUTOFF, Q(0.35f)},
    {VA_P_LFO1_RATE, Q(0.2f)},
    {VA_P_LFO1_PITCH, Q(0.25f)},
    {VA_P_DRIVE, Q(0.45f)},
    {VA_P_A_ATTACK, Q(0.6f)},
    {VA_P_A_RELEASE, Q(0.75f)},
    {VA_P_DELAY_TIME, Q(0.85f)},
    {VA_P_DELAY_FB, Q(0.6f)},
    {VA_P_DELAY_TONE, Q(0.2f)},
    {VA_P_DELAY_MIX, Q(0.35f)},
    {VA_P_VOLUME, Q(0.656f)},
};


static const va_change_t WHALE[] = {
    {VA_P_MONO, Q(1.0f)},
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)},
    {VA_P_MIX_OSC2, Q(0.0f)},
    {VA_P_MIX_SUB, Q(0.2f)},
    {VA_P_CUTOFF, Q(0.42f)},
    {VA_P_RESO, Q(0.35f)},
    {VA_P_FENV_AMT, Q(0.56f)},
    {VA_P_F_ATTACK, Q(0.65f)},
    {VA_P_GLIDE, Q(0.85f)},
    {VA_P_LFO1_RATE, Q(0.25f)},
    {VA_P_LFO1_PITCH, Q(0.18f)},
    {VA_P_A_ATTACK, Q(0.6f)},
    {VA_P_A_RELEASE, Q(0.8f)},
    {VA_P_DELAY_TIME, Q(0.9f)},
    {VA_P_DELAY_FB, Q(0.55f)},
    {VA_P_DELAY_TONE, Q(0.15f)},
    {VA_P_DELAY_MIX, Q(0.4f)},
    {VA_P_CHORUS_MODE, Q(CHORUS_BOTH)},
    {VA_P_VOLUME, Q(0.849f)},
};


static const va_change_t SCREECH[] = {
    {VA_P_MIX_OSC2, Q(0.0f)},
    {VA_P_MIX_NOISE, Q(0.5f)},
    {VA_P_FILTER_MODE, Q(FILTER_HP)},
    {VA_P_CUTOFF, Q(0.6f)},
    {VA_P_RESO, Q(0.95f)},
    {VA_P_FENV_AMT, Q(0.8f)},
    {VA_P_F_DECAY, Q(0.6f)},
    {VA_P_LFO2_RATE, Q(0.75f)},
    {VA_P_LFO2_WAVE, Q(0.6f)}, /* square */
    {VA_P_LFO2_CUTOFF, Q(0.3f)},
    {VA_P_DRIVE, Q(0.7f)},
    {VA_P_CRUSH, Q(0.35f)},
    {VA_P_VOLUME, Q(0.41f)},                       /* (20 % lower than 0.5: volume is 2 v^2) */
};

/* Grunge: two detuned saws and the sub, driven hard, through the phaser and the crusher. */
static const va_change_t GRUNGE[] = {
    {VA_P_OSC2_FINE, Q(0.6f)},
    {VA_P_MIX_OSC2, Q(0.9f)},
    {VA_P_MIX_SUB, Q(0.6f)},
    {VA_P_CUTOFF, Q(0.5f)},
    {VA_P_RESO, Q(0.4f)},
    {VA_P_FENV_AMT, Q(0.62f)},
    {VA_P_DRIVE, Q(1.0f)},
    {VA_P_CRUSH, Q(0.5f)},
    {VA_P_PHASER_RATE, Q(0.4f)},
    {VA_P_PHASER_MIX, Q(0.6f)},
    {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_VOLUME, Q(0.475f)},
};


static const va_change_t DRONE[] = {
    {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)},
    {VA_P_OSC2_COARSE, Q(SEMITONES(-12))},
    {VA_P_MIX_OSC2, Q(0.7f)},
    {VA_P_CUTOFF, Q(0.35f)},
    {VA_P_RESO, Q(0.5f)},
    {VA_P_LFO2_RATE, Q(0.05f)},
    {VA_P_LFO2_WAVE, Q(LFO_TRIANGLE)},
    {VA_P_LFO2_CUTOFF, Q(0.55f)},
    {VA_P_A_ATTACK, Q(0.75f)},
    {VA_P_A_RELEASE, Q(0.85f)},
    {VA_P_PHASER_RATE, Q(0.1f)},
    {VA_P_PHASER_MIX, Q(0.7f)},
    {VA_P_DELAY_MIX, Q(0.3f)},
    {VA_P_DELAY_FB, Q(0.6f)},
    {VA_P_VOLUME, Q(0.798f)},
};

/* the modulation matrix's choices, in the middle of their range */
#define MOD_SRC(s) (((float)(s) + 0.5f) / (float)VA_SRC_COUNT)
#define MOD_DST(d) (((float)(d) + 0.5f) / (float)VA_DST_COUNT)

/* Thunder: noise through a closed low-pass that swells in, rumbles (slow random cutoff) and dies away; low notes
 * add the boom of the sub, a hard hit cracks (velocity opens the filter). Hold it for a long roll. */
static const va_change_t THUNDER[] = {
    {VA_P_MIX_OSC1, Q(0.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_SUB, Q(0.35f)}, {VA_P_MIX_NOISE, Q(1.0f)},
    {VA_P_CUTOFF, Q(0.16f)}, {VA_P_RESO, Q(0.25f)}, {VA_P_KEYTRACK, Q(0.3f)}, {VA_P_FENV_AMT, Q(0.75f)},
    {VA_P_F_ATTACK, Q(0.05f)}, {VA_P_F_DECAY, Q(0.6f)}, {VA_P_F_SUSTAIN, Q(0.25f)}, {VA_P_F_RELEASE, Q(0.75f)},
    {VA_P_A_ATTACK, Q(0.25f)}, {VA_P_A_DECAY, Q(0.75f)}, {VA_P_A_SUSTAIN, Q(0.6f)}, {VA_P_A_RELEASE, Q(0.85f)},
    {VA_P_LFO2_RATE, Q(0.4f)}, {VA_P_LFO2_WAVE, Q(LFO_SH)}, {VA_P_LFO2_CUTOFF, Q(0.3f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_LFO2))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_LEVEL))}, {VA_P_MOD1_AMT, Q(0.68f)},
    {VA_P_DRIVE, Q(0.5f)}, {VA_P_VEL_FILTER, Q(0.5f)}, {VA_P_DELAY_TIME, Q(0.8f)}, {VA_P_DELAY_FB, Q(0.45f)},
    {VA_P_DELAY_TONE, Q(0.15f)}, {VA_P_DELAY_MIX, Q(0.2f)}, {VA_P_VOLUME, Q(0.702f)},
};

/* Rain: bright noise in a band-pass, drops from a fast random level and cutoff; the note sets the drops' pitch,
 * the higher the lighter. Chorus spreads it wide. */
static const va_change_t RAIN[] = {
    {VA_P_MIX_OSC1, Q(0.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(0.9f)}, {VA_P_FILTER_MODE, Q(FILTER_BP)},
    {VA_P_CUTOFF, Q(0.62f)}, {VA_P_RESO, Q(0.45f)}, {VA_P_KEYTRACK, Q(0.8f)}, {VA_P_FENV_AMT, Q(0.5f)},
    {VA_P_A_ATTACK, Q(0.2f)}, {VA_P_A_SUSTAIN, Q(1.0f)}, {VA_P_A_RELEASE, Q(0.6f)},
    {VA_P_LFO2_RATE, Q(0.88f)}, {VA_P_LFO2_WAVE, Q(LFO_SH)}, {VA_P_LFO2_CUTOFF, Q(0.35f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_LFO2))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_LEVEL))}, {VA_P_MOD1_AMT, Q(0.8f)},
    {VA_P_MOD2_SRC, Q(MOD_SRC(VA_SRC_LFO2))}, {VA_P_MOD2_DST, Q(MOD_DST(VA_DST_RESO))}, {VA_P_MOD2_AMT, Q(0.7f)},
    {VA_P_CHORUS_MODE, Q(CHORUS_BOTH)}, {VA_P_CHORUS_MIX, Q(0.7f)}, {VA_P_VOLUME, Q(0.698f)},
};

/* Creak: a door or a hull, a low saw through a sharp band-pass, its level cut into grains by a fast random
 * (the "crrrk"), the pitch slowly bending; slow notes groan, hard ones crack. */
static const va_change_t CREAK[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_SAW)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(0.25f)},
    {VA_P_FILTER_MODE, Q(FILTER_BP)}, {VA_P_CUTOFF, Q(0.5f)}, {VA_P_RESO, Q(0.88f)}, {VA_P_KEYTRACK, Q(0.7f)},
    {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_A_ATTACK, Q(0.15f)}, {VA_P_A_SUSTAIN, Q(0.9f)}, {VA_P_A_RELEASE, Q(0.35f)},
    {VA_P_LFO1_RATE, Q(0.25f)}, {VA_P_LFO1_WAVE, Q(LFO_TRIANGLE)}, {VA_P_LFO1_PITCH, Q(0.3f)},
    {VA_P_LFO2_RATE, Q(0.78f)}, {VA_P_LFO2_WAVE, Q(LFO_SH)}, {VA_P_LFO2_CUTOFF, Q(0.2f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_LFO2))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_LEVEL))}, {VA_P_MOD1_AMT, Q(0.92f)},
    {VA_P_MOD2_SRC, Q(MOD_SRC(VA_SRC_VELOCITY))}, {VA_P_MOD2_DST, Q(MOD_DST(VA_DST_LFO2_RATE))}, {VA_P_MOD2_AMT, Q(0.7f)},
    {VA_P_DRIVE, Q(0.35f)}, {VA_P_GLIDE, Q(0.5f)}, {VA_P_DELAY_MIX, Q(0.15f)}, {VA_P_VOLUME, Q(0.505f)},
};

/* A 70s string machine: two saws close together, no resonance, a gentle attack and both choruses deep (the
 * ensemble), a slow phaser over it. */
static const va_change_t STRINGS70[] = {
    {VA_P_OSC2_FINE, Q(0.56f)}, {VA_P_MIX_OSC2, Q(0.75f)}, {VA_P_CUTOFF, Q(0.6f)}, {VA_P_RESO, Q(0.0f)}, {VA_P_FENV_AMT, Q(0.5f)},
    {VA_P_A_ATTACK, Q(0.45f)}, {VA_P_A_SUSTAIN, Q(1.0f)}, {VA_P_A_RELEASE, Q(0.6f)},
    {VA_P_CHORUS_MODE, Q(CHORUS_BOTH)}, {VA_P_CHORUS_MIX, Q(0.9f)},
    {VA_P_PHASER_RATE, Q(0.12f)}, {VA_P_PHASER_DEPTH, Q(0.5f)}, {VA_P_PHASER_MIX, Q(0.45f)}, {VA_P_VOLUME, Q(0.611f)},
};

/* An electric piano of the 70s: triangle and a quiet one an octave up, a bell-like start that fades, the softer
 * the darker, a slow tremolo and chorus I. */
static const va_change_t VKEYS[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(12))},
    {VA_P_MIX_OSC2, Q(0.3f)}, {VA_P_CUTOFF, Q(0.5f)}, {VA_P_FENV_AMT, Q(0.68f)}, {VA_P_F_DECAY, Q(0.45f)},
    {VA_P_F_SUSTAIN, Q(0.2f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.65f)}, {VA_P_A_SUSTAIN, Q(0.35f)},
    {VA_P_A_RELEASE, Q(0.45f)}, {VA_P_VEL_SENS, Q(0.85f)}, {VA_P_VEL_FILTER, Q(0.4f)},
    {VA_P_LFO1_RATE, Q(0.45f)}, {VA_P_LFO1_WAVE, Q(LFO_TRIANGLE)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_LFO1))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_LEVEL))}, {VA_P_MOD1_AMT, Q(0.58f)},
    {VA_P_CHORUS_MODE, Q(CHORUS_I)}, {VA_P_CHORUS_MIX, Q(0.5f)}, {VA_P_VOLUME, Q(1.0f)},
};

/* LFO timing choices: a tempo length (VA_LFO_SYNC_NAMES: 9 = 1/8, 11 = 1/16), restarted by each first key */
#define LFO_SYNC(i) (((float)(i) + 0.5f) / (float)VA_LFO_SYNCS)
#define LFO_RETRIG ((1.0f + 0.5f) / (float)VA_TRIG_COUNT)

/* Talk: a saw through a narrow band-pass that sways on the tempo (1/8), a vowel-like "yoi"; acid's glide and drive. */
static const va_change_t TALK[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_FILTER_MODE, Q(FILTER_BP)}, {VA_P_CUTOFF, Q(0.42f)}, {VA_P_RESO, Q(0.78f)},
    {VA_P_KEYTRACK, Q(0.5f)}, {VA_P_FENV_AMT, Q(0.62f)}, {VA_P_F_DECAY, Q(0.5f)}, {VA_P_F_SUSTAIN, Q(0.3f)},
    {VA_P_LFO2_WAVE, Q(LFO_TRIANGLE)}, {VA_P_LFO2_SYNC, Q(LFO_SYNC(9))}, {VA_P_LFO2_TRIG, Q(LFO_RETRIG)}, {VA_P_LFO2_CUTOFF, Q(0.45f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_SUSTAIN, Q(0.8f)}, {VA_P_A_RELEASE, Q(0.25f)}, {VA_P_DRIVE, Q(0.45f)}, {VA_P_GLIDE, Q(0.25f)},
    {VA_P_VEL_FILTER, Q(0.5f)}, {VA_P_DELAY_MIX, Q(0.15f)}, {VA_P_VOLUME, Q(0.7f)},
};

/* The psytrance bass: two saws a hair apart and a strong sub, a clicky filter snap, driven; it holds as long as the
 * key (short notes give the rolling K-B-B-B lines). */
static const va_change_t PSY_BASS[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC2_FINE, Q(0.53f)}, {VA_P_MIX_OSC2, Q(0.45f)}, {VA_P_MIX_SUB, Q(0.75f)}, {VA_P_CUTOFF, Q(0.36f)},
    {VA_P_RESO, Q(0.45f)}, {VA_P_FENV_AMT, Q(0.85f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.32f)}, {VA_P_F_SUSTAIN, Q(0.15f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.4f)}, {VA_P_A_SUSTAIN, Q(0.85f)}, {VA_P_A_RELEASE, Q(0.22f)},
    {VA_P_DRIVE, Q(0.6f)}, {VA_P_GLIDE, Q(0.0f)}, {VA_P_VEL_SENS, Q(0.3f)}, {VA_P_VOLUME, Q(0.474f)},
};

/* Zap: the pitch dives two octaves in a blink (the filter envelope on the pitch), a little echo. */
static const va_change_t ZAP[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_CUTOFF, Q(0.6f)}, {VA_P_RESO, Q(0.5f)},
    {VA_P_FENV_AMT, Q(0.7f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.45f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.95f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.5f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.35f)},
    {VA_P_DELAY_MIX, Q(0.25f)}, {VA_P_VOLUME, Q(0.938f)},
};

/* Laser: a longer dive, the filter singing on the way down, echoes that keep it flying. */
static const va_change_t LASER[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_FINE, Q(0.56f)}, {VA_P_MIX_OSC2, Q(0.5f)},
    {VA_P_CUTOFF, Q(0.55f)}, {VA_P_RESO, Q(0.72f)}, {VA_P_FENV_AMT, Q(0.8f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.6f)},
    {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))},
    {VA_P_MOD1_AMT, Q(1.0f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.62f)}, {VA_P_A_SUSTAIN, Q(0.0f)},
    {VA_P_A_RELEASE, Q(0.45f)}, {VA_P_DELAY_TIME, Q(0.55f)}, {VA_P_DELAY_FB, Q(0.55f)}, {VA_P_DELAY_MIX, Q(0.4f)},
    {VA_P_VOLUME, Q(0.672f)},
};

/* Blip: a tiny square, each note at a random pitch and brightness, for glitchy fast patterns behind the mix. */
static const va_change_t BLIP[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_CUTOFF, Q(0.68f)}, {VA_P_RESO, Q(0.3f)},
    {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.58f)}, {VA_P_A_SUSTAIN, Q(0.0f)},
    {VA_P_A_RELEASE, Q(0.4f)}, {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_RANDOM))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))},
    {VA_P_MOD1_AMT, Q(0.75f)}, {VA_P_MOD2_SRC, Q(MOD_SRC(VA_SRC_RANDOM))}, {VA_P_MOD2_DST, Q(MOD_DST(VA_DST_CUTOFF))},
    {VA_P_MOD2_AMT, Q(0.7f)}, {VA_P_DELAY_MIX, Q(0.25f)}, {VA_P_VOLUME, Q(0.827f)},
};

/* Metal: a square and a saw a ninth apart and slightly off, through a ringing band-pass: a struck metal or wood
 * (close to an FM percussion, without FM). Low notes are wood, high ones metal. It rings on while the key is held
 * and after, a little chorus and echo around it. */
static const va_change_t METAL[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_COARSE, Q(SEMITONES(14))},
    {VA_P_OSC2_FINE, Q(0.68f)}, {VA_P_MIX_OSC2, Q(0.7f)}, {VA_P_FILTER_MODE, Q(FILTER_BP)}, {VA_P_CUTOFF, Q(0.62f)},
    {VA_P_RESO, Q(0.82f)}, {VA_P_KEYTRACK, Q(0.8f)}, {VA_P_FENV_AMT, Q(0.6f)}, {VA_P_F_DECAY, Q(0.6f)}, {VA_P_F_SUSTAIN, Q(0.1f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.7f)}, {VA_P_A_SUSTAIN, Q(0.2f)}, {VA_P_A_RELEASE, Q(0.65f)},
    {VA_P_DRIVE, Q(0.3f)}, {VA_P_CHORUS_MIX, Q(0.3f)}, {VA_P_DELAY_MIX, Q(0.2f)}, {VA_P_DELAY_FB, Q(0.4f)}, {VA_P_VOLUME, Q(0.629f)},   /* -10 % (2 v^2) */
};

/* Arp: cut for fast hypnotic arpeggios, a saw and a square, a snappy filter, a short body and an echo. */
static const va_change_t ARP[] = {
    {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_FINE, Q(0.53f)}, {VA_P_MIX_OSC2, Q(0.55f)}, {VA_P_CUTOFF, Q(0.45f)},
    {VA_P_RESO, Q(0.45f)}, {VA_P_FENV_AMT, Q(0.72f)}, {VA_P_F_DECAY, Q(0.42f)}, {VA_P_F_SUSTAIN, Q(0.1f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.5f)}, {VA_P_A_SUSTAIN, Q(0.15f)}, {VA_P_A_RELEASE, Q(0.3f)},
    {VA_P_VEL_FILTER, Q(0.35f)}, {VA_P_DELAY_TIME, Q(0.5f)}, {VA_P_DELAY_FB, Q(0.4f)}, {VA_P_DELAY_MIX, Q(0.3f)},
    {VA_P_VOLUME, Q(0.992f)},
};

/* Choir: detuned saws through a band-pass around the voice, a slow breath in, vibrato and both choruses: the
 * synth choirs of the breaks. */
static const va_change_t CHOIR[] = {
    {VA_P_OSC2_FINE, Q(0.6f)}, {VA_P_MIX_OSC2, Q(0.8f)}, {VA_P_FILTER_MODE, Q(FILTER_BP)}, {VA_P_CUTOFF, Q(0.5f)},
    {VA_P_RESO, Q(0.42f)}, {VA_P_KEYTRACK, Q(0.6f)}, {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_A_ATTACK, Q(0.55f)}, {VA_P_A_SUSTAIN, Q(1.0f)},
    {VA_P_A_RELEASE, Q(0.65f)}, {VA_P_LFO1_RATE, Q(0.45f)}, {VA_P_LFO1_PITCH, Q(0.05f)}, {VA_P_CHORUS_MODE, Q(CHORUS_BOTH)},
    {VA_P_CHORUS_MIX, Q(0.85f)}, {VA_P_DELAY_MIX, Q(0.2f)}, {VA_P_VOLUME, Q(0.76f)},
};

/* Noise: white noise in a low-pass, held: K1 (cutoff) opens it for a build-up of your own. */
static const va_change_t NOISE[] = {
    {VA_P_MIX_OSC1, Q(0.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(1.0f)}, {VA_P_CUTOFF, Q(0.5f)}, {VA_P_RESO, Q(0.3f)},
    {VA_P_KEYTRACK, Q(0.0f)}, {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_A_ATTACK, Q(0.2f)}, {VA_P_A_SUSTAIN, Q(1.0f)}, {VA_P_A_RELEASE, Q(0.5f)},
    {VA_P_VOLUME, Q(1.0f)},
};

/* Riser: noise and a saw, heard at once, the filter and the pitch (an octave) rising for about 8 s (4 bars at 120
 * BPM) while the note is held, then staying up. */
static const va_change_t RISER[] = {
    {VA_P_MIX_OSC1, Q(0.4f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(0.75f)}, {VA_P_CUTOFF, Q(0.25f)}, {VA_P_RESO, Q(0.45f)},
    {VA_P_FENV_AMT, Q(0.95f)}, {VA_P_F_ATTACK, Q(1.0f)}, {VA_P_F_SUSTAIN, Q(1.0f)}, {VA_P_F_RELEASE, Q(0.6f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.75f)},
    {VA_P_A_ATTACK, Q(0.3f)}, {VA_P_A_SUSTAIN, Q(1.0f)}, {VA_P_A_RELEASE, Q(0.6f)}, {VA_P_PHASER_MIX, Q(0.3f)},
    {VA_P_DELAY_FB, Q(0.5f)}, {VA_P_DELAY_MIX, Q(0.25f)}, {VA_P_VOLUME, Q(1.0f)},
};

/* Downlifter: the other way: it starts open and an octave up, then falls and fades for about 8 s (held). */
static const va_change_t DOWNLIFTER[] = {
    {VA_P_MIX_OSC1, Q(0.3f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(0.75f)}, {VA_P_CUTOFF, Q(0.25f)}, {VA_P_RESO, Q(0.4f)},
    {VA_P_FENV_AMT, Q(0.95f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(1.0f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.75f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(1.0f)}, {VA_P_A_SUSTAIN, Q(0.45f)}, {VA_P_A_RELEASE, Q(0.8f)},
    {VA_P_DELAY_FB, Q(0.55f)}, {VA_P_DELAY_MIX, Q(0.3f)}, {VA_P_VOLUME, Q(0.868f)},
};

/* Shaker: high-passed noise pulsing on the 1/16 (an LFO on the level, on the tempo): a hat loop to hold. */
static const va_change_t SHAKER[] = {
    {VA_P_MIX_OSC1, Q(0.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(1.0f)}, {VA_P_FILTER_MODE, Q(FILTER_HP)},
    {VA_P_CUTOFF, Q(0.75f)}, {VA_P_RESO, Q(0.2f)}, {VA_P_KEYTRACK, Q(0.3f)}, {VA_P_FENV_AMT, Q(0.5f)},
    {VA_P_LFO2_WAVE, Q(LFO_TRIANGLE)}, {VA_P_LFO2_SYNC, Q(LFO_SYNC(11))}, {VA_P_LFO2_TRIG, Q(LFO_RETRIG)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_LFO2))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_LEVEL))}, {VA_P_MOD1_AMT, Q(1.0f)},
    {VA_P_A_ATTACK, Q(0.1f)}, {VA_P_A_SUSTAIN, Q(1.0f)}, {VA_P_A_RELEASE, Q(0.3f)}, {VA_P_VOLUME, Q(0.423f)},
};

/* Plate: a struck metal sheet that rings: two squares an odd interval apart (a minor tenth and a bit), through a
 * singing band-pass, a long decay that holds while the key does and rings on after, chorus and a dark echo. */
static const va_change_t PLATE[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(15))},
    {VA_P_OSC2_FINE, Q(0.73f)}, {VA_P_MIX_OSC2, Q(0.8f)}, {VA_P_PW, Q(0.3f)}, {VA_P_FILTER_MODE, Q(FILTER_BP)},
    {VA_P_CUTOFF, Q(0.58f)}, {VA_P_RESO, Q(0.88f)}, {VA_P_KEYTRACK, Q(0.7f)}, {VA_P_FENV_AMT, Q(0.62f)}, {VA_P_F_DECAY, Q(0.75f)},
    {VA_P_F_SUSTAIN, Q(0.2f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.85f)}, {VA_P_A_SUSTAIN, Q(0.35f)},
    {VA_P_A_RELEASE, Q(0.8f)}, {VA_P_CHORUS_MODE, Q((3.0f + 0.5f) / 4.0f)}, {VA_P_CHORUS_MIX, Q(0.45f)},
    {VA_P_DELAY_TIME, Q(0.7f)}, {VA_P_DELAY_FB, Q(0.5f)}, {VA_P_DELAY_TONE, Q(0.25f)}, {VA_P_DELAY_MIX, Q(0.3f)},
    {VA_P_VOLUME, Q(0.561f)},
};

/* Dub chord: the dub techno chord: two saws, a dark, muted filter, a short body, thrown into a long dark echo that
 * keeps turning (play chords, short). */
static const va_change_t DUB_CHORD[] = {
    {VA_P_OSC2_FINE, Q(0.58f)}, {VA_P_MIX_OSC2, Q(0.75f)}, {VA_P_CUTOFF, Q(0.32f)}, {VA_P_RESO, Q(0.3f)}, {VA_P_FENV_AMT, Q(0.62f)},
    {VA_P_F_DECAY, Q(0.35f)}, {VA_P_F_SUSTAIN, Q(0.1f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.42f)},
    {VA_P_A_SUSTAIN, Q(0.2f)}, {VA_P_A_RELEASE, Q(0.4f)}, {VA_P_CHORUS_MODE, Q((1.0f + 0.5f) / 4.0f)}, {VA_P_CHORUS_MIX, Q(0.4f)},
    {VA_P_DELAY_TIME, Q(0.8f)}, {VA_P_DELAY_FB, Q(0.75f)}, {VA_P_DELAY_TONE, Q(0.2f)}, {VA_P_DELAY_MIX, Q(0.5f)},
    {VA_P_VOLUME, Q(1.0f)},
};

/* Deep pad: dark and slow: two saws and the sub, a low filter breathing on a slow LFO, a long attack and release,
 * both choruses. */
static const va_change_t DEEP_PAD[] = {
    {VA_P_OSC2_FINE, Q(0.6f)}, {VA_P_MIX_OSC2, Q(0.8f)}, {VA_P_MIX_SUB, Q(0.35f)}, {VA_P_CUTOFF, Q(0.27f)}, {VA_P_RESO, Q(0.25f)},
    {VA_P_FENV_AMT, Q(0.55f)}, {VA_P_F_ATTACK, Q(0.6f)}, {VA_P_F_SUSTAIN, Q(0.5f)}, {VA_P_LFO2_RATE, Q(0.12f)},
    {VA_P_LFO2_WAVE, Q(LFO_TRIANGLE)}, {VA_P_LFO2_CUTOFF, Q(0.6f)}, {VA_P_A_ATTACK, Q(0.55f)}, {VA_P_A_DECAY, Q(0.6f)},
    {VA_P_A_SUSTAIN, Q(0.9f)}, {VA_P_A_RELEASE, Q(0.75f)}, {VA_P_CHORUS_MODE, Q((3.0f + 0.5f) / 4.0f)},
    {VA_P_CHORUS_MIX, Q(0.6f)}, {VA_P_DELAY_MIX, Q(0.15f)}, {VA_P_DELAY_TONE, Q(0.25f)}, {VA_P_VOLUME, Q(0.906f)},
};

/* Deep stab: the deep house stab, rounder and warmer than STAB: a square and a saw, a soft filter snap, a body
 * that holds with the keys, chorus, an echo. */
static const va_change_t DEEP_STAB[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_FINE, Q(0.57f)}, {VA_P_MIX_OSC2, Q(0.65f)}, {VA_P_MIX_SUB, Q(0.25f)},
    {VA_P_CUTOFF, Q(0.32f)}, {VA_P_RESO, Q(0.2f)}, {VA_P_FENV_AMT, Q(0.68f)}, {VA_P_F_DECAY, Q(0.4f)}, {VA_P_F_SUSTAIN, Q(0.2f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.5f)}, {VA_P_A_SUSTAIN, Q(0.4f)}, {VA_P_A_RELEASE, Q(0.4f)},
    {VA_P_CHORUS_MODE, Q((2.0f + 0.5f) / 4.0f)}, {VA_P_CHORUS_MIX, Q(0.5f)}, {VA_P_DELAY_MIX, Q(0.25f)},
    {VA_P_DELAY_FB, Q(0.45f)}, {VA_P_DELAY_TONE, Q(0.3f)}, {VA_P_VOLUME, Q(0.986f)},
};

/* Boom: a big 808-style bass: a round triangle and its sub, the pitch falling on the attack (120 ms: the "dooown",
 * 15 ms before, unheard: the same as DEEP SUB), a long hold, drive. */
static const va_change_t BOOM[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_SUB, Q(0.9f)},
    {VA_P_CUTOFF, Q(0.3f)}, {VA_P_RESO, Q(0.05f)}, {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.53f)},
    {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))},
    {VA_P_MOD1_AMT, Q(0.68f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.85f)}, {VA_P_A_SUSTAIN, Q(0.6f)},
    {VA_P_A_RELEASE, Q(0.45f)}, {VA_P_GLIDE, Q(0.25f)}, {VA_P_DRIVE, Q(0.5f)}, {VA_P_VOLUME, Q(0.486f)},
};

/* Rumble: the techno rumble under the kick: a dark sub and a little noise, the filter low, a dark echo feeding back
 * on the off-beats. */
static const va_change_t RUMBLE[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_SUB, Q(0.8f)},
    {VA_P_MIX_NOISE, Q(0.15f)}, {VA_P_CUTOFF, Q(0.18f)}, {VA_P_RESO, Q(0.3f)}, {VA_P_FENV_AMT, Q(0.6f)}, {VA_P_F_DECAY, Q(0.35f)},
    {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.55f)}, {VA_P_A_SUSTAIN, Q(0.3f)},
    {VA_P_A_RELEASE, Q(0.35f)}, {VA_P_DRIVE, Q(0.55f)}, {VA_P_DELAY_TIME, Q(0.45f)}, {VA_P_DELAY_FB, Q(0.65f)},
    {VA_P_DELAY_TONE, Q(0.1f)}, {VA_P_DELAY_MIX, Q(0.45f)}, {VA_P_VOLUME, Q(0.725f)},
};

/* Hoover: the rave / hard techno hoover: two saws pulled far apart, both choruses, a slow glide, driven. */
static const va_change_t HOOVER[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC2_COARSE, Q(SEMITONES(-12))}, {VA_P_OSC2_FINE, Q(0.72f)}, {VA_P_MIX_OSC2, Q(0.85f)},
    {VA_P_MIX_SUB, Q(0.3f)}, {VA_P_CUTOFF, Q(0.55f)}, {VA_P_RESO, Q(0.25f)}, {VA_P_FENV_AMT, Q(0.6f)}, {VA_P_F_ATTACK, Q(0.2f)},
    {VA_P_F_DECAY, Q(0.5f)}, {VA_P_F_SUSTAIN, Q(0.5f)}, {VA_P_A_ATTACK, Q(0.02f)}, {VA_P_A_SUSTAIN, Q(0.9f)},
    {VA_P_A_RELEASE, Q(0.35f)}, {VA_P_GLIDE, Q(0.4f)}, {VA_P_CHORUS_MODE, Q((3.0f + 0.5f) / 4.0f)}, {VA_P_CHORUS_MIX, Q(0.75f)},
    {VA_P_DRIVE, Q(0.45f)}, {VA_P_VOLUME, Q(0.528f)},
};

/* Goa lead: the psytrance / goa lead: a saw and a square an octave up, a resonant filter, vibrato after the attack,
 * a glide, a long echo. */
static const va_change_t GOA_LEAD[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(12))}, {VA_P_MIX_OSC2, Q(0.5f)},
    {VA_P_CUTOFF, Q(0.5f)}, {VA_P_RESO, Q(0.6f)}, {VA_P_FENV_AMT, Q(0.7f)}, {VA_P_F_DECAY, Q(0.45f)}, {VA_P_F_SUSTAIN, Q(0.35f)},
    {VA_P_LFO1_RATE, Q(0.6f)}, {VA_P_LFO1_PITCH, Q(0.1f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_SUSTAIN, Q(0.85f)},
    {VA_P_A_RELEASE, Q(0.35f)}, {VA_P_GLIDE, Q(0.2f)}, {VA_P_DELAY_TIME, Q(0.65f)}, {VA_P_DELAY_FB, Q(0.5f)},
    {VA_P_DELAY_MIX, Q(0.3f)}, {VA_P_DRIVE, Q(0.25f)}, {VA_P_VOLUME, Q(0.565f)},
};

/* Squelch: between acid and techno: a square, the filter very resonant and snapped shut on each note, the accent
 * on velocity, driven, glide on the legato notes. */
static const va_change_t SQUELCH[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_SUB, Q(0.3f)},
    {VA_P_CUTOFF, Q(0.22f)}, {VA_P_RESO, Q(0.9f)}, {VA_P_FENV_AMT, Q(0.9f)}, {VA_P_F_DECAY, Q(0.24f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.45f)}, {VA_P_A_SUSTAIN, Q(0.6f)}, {VA_P_A_RELEASE, Q(0.2f)},
    {VA_P_VEL_FILTER, Q(0.7f)}, {VA_P_GLIDE, Q(0.25f)}, {VA_P_DRIVE, Q(0.65f)}, {VA_P_VOLUME, Q(0.506f)},
};

/* Rubber: the minimal bass: a triangle and a square, a low resonant filter bumped open on each note, short, bouncy,
 * a little glide. */
static const va_change_t RUBBER[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_MIX_OSC2, Q(0.35f)},
    {VA_P_MIX_SUB, Q(0.5f)}, {VA_P_CUTOFF, Q(0.22f)}, {VA_P_RESO, Q(0.55f)}, {VA_P_FENV_AMT, Q(0.72f)}, {VA_P_F_DECAY, Q(0.22f)},
    {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.4f)}, {VA_P_A_SUSTAIN, Q(0.3f)},
    {VA_P_A_RELEASE, Q(0.15f)}, {VA_P_GLIDE, Q(0.12f)}, {VA_P_DRIVE, Q(0.3f)}, {VA_P_VOLUME, Q(1.0f)},
};

/* Bleep: the minimal bleep: a round tone, short, high, into a ping-pong of echoes. */
static const va_change_t BLEEP[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_OSC1, Q(0.876f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_CUTOFF, Q(0.6f)},   /* +20 %: its volume
    * is at the top already, so its oscillator (v^2: 0.8 -> 0.876) */ {VA_P_RESO, Q(0.2f)},
    {VA_P_FENV_AMT, Q(0.6f)}, {VA_P_F_DECAY, Q(0.25f)}, {VA_P_F_SUSTAIN, Q(0.2f)}, {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_DECAY, Q(0.35f)}, {VA_P_A_SUSTAIN, Q(0.2f)}, {VA_P_A_RELEASE, Q(0.3f)}, {VA_P_DELAY_TIME, Q(0.5f)},
    {VA_P_DELAY_FB, Q(0.55f)}, {VA_P_DELAY_MIX, Q(0.4f)}, {VA_P_VOLUME, Q(1.0f)},
};

/* Click: minimal's tiny pitched percussion: a square and a breath of noise through a narrow band-pass that follows
 * the key, very short, a short echo. */
static const va_change_t CLICK[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(0.2f)}, {VA_P_FILTER_MODE, Q(FILTER_BP)},
    {VA_P_CUTOFF, Q(0.58f)}, {VA_P_RESO, Q(0.6f)}, {VA_P_KEYTRACK, Q(1.0f)}, {VA_P_FENV_AMT, Q(0.7f)}, {VA_P_F_DECAY, Q(0.28f)},
    {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.42f)}, {VA_P_A_SUSTAIN, Q(0.0f)},
    {VA_P_A_RELEASE, Q(0.35f)}, {VA_P_DELAY_TIME, Q(0.35f)}, {VA_P_DELAY_FB, Q(0.35f)}, {VA_P_DELAY_MIX, Q(0.25f)},
    {VA_P_VOLUME, Q(1.0f)},
};

/* Rave sax: the 90s rave / house sax, brassy: two saws close together, the filter blown open on the attack then
 * settling (the "blat" of a horn), the pitch scooping up into the note, a breath, drive, vibrato, an echo. */
static const va_change_t SAX[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_FINE, Q(0.54f)},
    {VA_P_MIX_OSC2, Q(0.7f)}, {VA_P_MIX_NOISE, Q(0.06f)}, {VA_P_CUTOFF, Q(0.33f)}, {VA_P_RESO, Q(0.2f)}, {VA_P_FENV_AMT, Q(0.85f)},
    {VA_P_F_ATTACK, Q(0.07f)}, {VA_P_F_DECAY, Q(0.45f)}, {VA_P_F_SUSTAIN, Q(0.55f)}, {VA_P_KEYTRACK, Q(0.6f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.47f)},
    {VA_P_LFO1_RATE, Q(0.55f)}, {VA_P_LFO1_PITCH, Q(0.06f)}, {VA_P_A_ATTACK, Q(0.04f)}, {VA_P_A_SUSTAIN, Q(0.85f)},
    {VA_P_A_RELEASE, Q(0.3f)}, {VA_P_GLIDE, Q(0.12f)}, {VA_P_DRIVE, Q(0.5f)}, {VA_P_CHORUS_MIX, Q(0.3f)}, {VA_P_DELAY_MIX, Q(0.2f)},
    {VA_P_VOLUME, Q(0.496f)},
};

/* Lute: a dark electro lute: a pluck and its fifth (the old modes), a resonant snap, a slow phaser, a dark echo. */
static const va_change_t LUTE[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(7))}, {VA_P_MIX_OSC2, Q(0.45f)}, {VA_P_CUTOFF, Q(0.38f)},
    {VA_P_RESO, Q(0.4f)}, {VA_P_FENV_AMT, Q(0.8f)}, {VA_P_F_DECAY, Q(0.35f)}, {VA_P_F_SUSTAIN, Q(0.05f)}, {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_DECAY, Q(0.5f)}, {VA_P_A_SUSTAIN, Q(0.1f)}, {VA_P_A_RELEASE, Q(0.45f)}, {VA_P_PHASER_MIX, Q(0.2f)},
    {VA_P_DELAY_TIME, Q(0.55f)}, {VA_P_DELAY_FB, Q(0.45f)}, {VA_P_DELAY_TONE, Q(0.3f)}, {VA_P_DELAY_MIX, Q(0.3f)},
    {VA_P_VOLUME, Q(1.0f)},
};

/* Flute: a breathy recorder from a cave: a round triangle, breath noise, a soft attack, vibrato, a long dark echo. */
static const va_change_t FLUTE[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(0.15f)}, {VA_P_CUTOFF, Q(0.5f)},
    {VA_P_RESO, Q(0.15f)}, {VA_P_FENV_AMT, Q(0.55f)}, {VA_P_LFO1_RATE, Q(0.5f)}, {VA_P_LFO1_PITCH, Q(0.06f)},
    {VA_P_A_ATTACK, Q(0.12f)}, {VA_P_A_SUSTAIN, Q(0.9f)}, {VA_P_A_RELEASE, Q(0.35f)}, {VA_P_CHORUS_MIX, Q(0.35f)},
    {VA_P_DELAY_TIME, Q(0.7f)}, {VA_P_DELAY_FB, Q(0.5f)}, {VA_P_DELAY_TONE, Q(0.25f)}, {VA_P_DELAY_MIX, Q(0.35f)},
    {VA_P_VOLUME, Q(0.684f)},
};

/* Bagpipe: an electro bagpipe: two saws a fourth apart (the drone under the chanter), a nasal resonant filter,
 * driven, held, a slow phaser. */
static const va_change_t BAGPIPE[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC2_COARSE, Q(SEMITONES(-5))}, {VA_P_OSC2_FINE, Q(0.52f)}, {VA_P_MIX_OSC2, Q(0.6f)},
    {VA_P_CUTOFF, Q(0.55f)}, {VA_P_RESO, Q(0.55f)}, {VA_P_FENV_AMT, Q(0.55f)}, {VA_P_A_ATTACK, Q(0.03f)}, {VA_P_A_SUSTAIN, Q(1.0f)},
    {VA_P_A_RELEASE, Q(0.25f)}, {VA_P_GLIDE, Q(0.05f)}, {VA_P_DRIVE, Q(0.4f)}, {VA_P_PHASER_MIX, Q(0.25f)}, {VA_P_VOLUME, Q(0.559f)},
};

/* Drops: water drops: a round tone whose pitch springs up as it dies (the plop), each a little apart, an echo; played
 * fast or arpeggiated: a trickle. */
static const va_change_t DROPS[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_CUTOFF, Q(0.7f)}, {VA_P_RESO, Q(0.3f)},
    {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.25f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.38f)},
    {VA_P_MOD2_SRC, Q(MOD_SRC(VA_SRC_RANDOM))}, {VA_P_MOD2_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD2_AMT, Q(0.56f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.5f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.4f)},
    {VA_P_DELAY_TIME, Q(0.45f)}, {VA_P_DELAY_FB, Q(0.45f)}, {VA_P_DELAY_MIX, Q(0.35f)}, {VA_P_VOLUME, Q(1.0f)},
};
static const va_change_t TRIBAL[] = {        /* a hand drum, round and fat: a triangle and some sub, a quick pitch drop
                                                 * (the filter envelope, 60 ms: the attack), warm tube drive, a slap of
                                                 * noise, a full skin; each hit a little apart */
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_SUB, Q(0.35f)}, {VA_P_MIX_NOISE, Q(0.22f)},
    {VA_P_CUTOFF, Q(0.5f)}, {VA_P_RESO, Q(0.15f)}, {VA_P_KEYTRACK, Q(0.5f)}, {VA_P_FENV_AMT, Q(0.7f)},
    {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.456f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.62f)},
    {VA_P_MOD2_SRC, Q(MOD_SRC(VA_SRC_RANDOM))}, {VA_P_MOD2_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD2_AMT, Q(0.51f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.642f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.642f)},
    {VA_P_VEL_SENS, Q(0.8f)}, {VA_P_DRIVE, Q(0.68f)}, {VA_P_DRIVE_MODE, Q(0.167f)}, {VA_P_DELAY_TIME, Q(0.35f)},
    {VA_P_DELAY_FB, Q(0.2f)}, {VA_P_DELAY_MIX, Q(0.08f)}, {VA_P_VOLUME, Q(0.608f)},
};

/* ---------------------------------------------------------------- added 1 Dec 2026 (dev-sons)
 * Colours the other FM-1 firmwares are liked for (FM-106, OberVave, FMini-1, MYCELIUM, AMB-1, FoMni, GHOULBOX,
 * Rainbow Mode, X0X), made with this engine, not copied. Their VOLUME comes from tools/levels (the level classes). */
#define LFO_SYNC(i) (((float)(i) + 0.5f) / (float)VA_LFO_SYNCS)   /* 1 = 4 BARS, 2 = 2 BARS, 3 = 1 BAR ... */
#define DRIVE_FOLD ((2.0f + 0.5f) / (float)VA_DRIVE_MODES)

/* PWM pad: a square whose width LFO1 sweeps slowly around 50 % (the Juno's PWM) and a saw slightly apart, a soft
 * attack, both choruses wide: warm and moving, no filter sweep (one square only: a pulse off 50 % carries a slow DC
 * swing, two would double it and only eat headroom) */
static const va_change_t PWM_PAD[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_FINE, Q(0.58f)}, {VA_P_MIX_OSC2, Q(0.6f)},
    {VA_P_LFO1_RATE, Q(0.3f)}, {VA_P_LFO1_WAVE, Q(LFO_TRIANGLE)}, {VA_P_LFO1_PW, Q(0.4f)},
    {VA_P_CUTOFF, Q(0.55f)}, {VA_P_RESO, Q(0.1f)}, {VA_P_FENV_AMT, Q(0.55f)}, {VA_P_A_ATTACK, Q(0.5f)}, {VA_P_A_SUSTAIN, Q(0.95f)},
    {VA_P_A_RELEASE, Q(0.68f)}, {VA_P_CHORUS_MODE, Q(CHORUS_BOTH)}, {VA_P_CHORUS_MIX, Q(0.8f)}, {VA_P_DELAY_MIX, Q(0.15f)},
    {VA_P_DELAY_TONE, Q(0.3f)}, {VA_P_VOLUME, Q(0.506f)},
};
/* Synth bass: the synthwave bass: a saw and a square an octave down, a sub, a filter that snaps shut, a short body
 * (octaves in eighths stay clear), chorus I for the 80s shine */
static const va_change_t SYNTH_BASS[] = {
    {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(-12))}, {VA_P_MIX_OSC2, Q(0.45f)}, {VA_P_MIX_SUB, Q(0.45f)},
    {VA_P_CUTOFF, Q(0.32f)}, {VA_P_RESO, Q(0.3f)}, {VA_P_FENV_AMT, Q(0.76f)}, {VA_P_F_DECAY, Q(0.3f)}, {VA_P_F_SUSTAIN, Q(0.1f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.42f)}, {VA_P_A_SUSTAIN, Q(0.5f)}, {VA_P_A_RELEASE, Q(0.15f)},
    {VA_P_VEL_FILTER, Q(0.3f)}, {VA_P_DRIVE, Q(0.2f)}, {VA_P_CHORUS_MODE, Q(CHORUS_I)}, {VA_P_CHORUS_MIX, Q(0.3f)},
    {VA_P_VOLUME, Q(0.968f)},
};
/* Fat mono: the vintage mono: two saws wide apart, a sub, a low filter with a slow bloom, the tube drive, glide
 * (the 24 dB ladder will make it rounder when the engine has it) */
static const va_change_t FAT_MONO[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC2_FINE, Q(0.63f)}, {VA_P_MIX_OSC2, Q(0.85f)}, {VA_P_MIX_SUB, Q(0.6f)}, {VA_P_CUTOFF, Q(0.3f)},
    {VA_P_RESO, Q(0.35f)}, {VA_P_FENV_AMT, Q(0.7f)}, {VA_P_F_DECAY, Q(0.48f)}, {VA_P_F_SUSTAIN, Q(0.35f)}, {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_SUSTAIN, Q(0.9f)}, {VA_P_A_RELEASE, Q(0.25f)}, {VA_P_GLIDE, Q(0.25f)}, {VA_P_DRIVE, Q(0.45f)}, {VA_P_VOLUME, Q(0.499f)},
};
/* Forest bass: psytrance "forest": higher and shorter than PSY BASS (for the rolling 1/16 lines above 145 BPM), a
 * resonant snap, a little FOLD so each note bites */
static const va_change_t FOREST_BASS[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_SUB, Q(0.5f)}, {VA_P_CUTOFF, Q(0.4f)}, {VA_P_RESO, Q(0.62f)},
    {VA_P_KEYTRACK, Q(0.7f)}, {VA_P_FENV_AMT, Q(0.84f)}, {VA_P_F_DECAY, Q(0.25f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.5f)}, {VA_P_A_SUSTAIN, Q(0.25f)}, {VA_P_A_RELEASE, Q(0.15f)},
    {VA_P_DRIVE, Q(0.4f)}, {VA_P_DRIVE_MODE, Q(DRIVE_FOLD)}, {VA_P_VEL_SENS, Q(0.4f)}, {VA_P_VOLUME, Q(0.975f)},
};
/* Airport pad: the ambient pad that floats (after Eno): a triangle and a soft saw, a very slow attack and release,
 * the filter breathing in about 10 s, both choruses, a long dark echo (a reverb will make it bigger later) */
static const va_change_t AIRPORT_PAD[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_FINE, Q(0.58f)}, {VA_P_MIX_OSC2, Q(0.4f)}, {VA_P_CUTOFF, Q(0.42f)},
    {VA_P_RESO, Q(0.15f)}, {VA_P_FENV_AMT, Q(0.55f)}, {VA_P_F_ATTACK, Q(0.7f)}, {VA_P_F_SUSTAIN, Q(0.6f)},
    {VA_P_LFO2_RATE, Q(0.08f)}, {VA_P_LFO2_WAVE, Q(LFO_TRIANGLE)}, {VA_P_LFO2_CUTOFF, Q(0.3f)}, {VA_P_A_ATTACK, Q(0.75f)},
    {VA_P_A_SUSTAIN, Q(1.0f)}, {VA_P_A_RELEASE, Q(0.85f)}, {VA_P_CHORUS_MODE, Q(CHORUS_BOTH)}, {VA_P_CHORUS_MIX, Q(0.7f)},
    {VA_P_DELAY_TIME, Q(0.85f)}, {VA_P_DELAY_FB, Q(0.65f)}, {VA_P_DELAY_TONE, Q(0.2f)}, {VA_P_DELAY_MIX, Q(0.45f)},
    {VA_P_VOLUME, Q(0.636f)},
};
/* Breath: a breath played in notes: noise and a little saw in a band-pass that follows the key and wanders (a slow
 * random LFO, and each note a little apart), a soft attack: alive, between WIND and a voice */
static const va_change_t BREATH[] = {
    {VA_P_MIX_OSC1, Q(0.5f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(1.0f)}, {VA_P_FILTER_MODE, Q(FILTER_BP)},
    {VA_P_CUTOFF, Q(0.5f)}, {VA_P_RESO, Q(0.45f)}, {VA_P_KEYTRACK, Q(0.8f)}, {VA_P_FENV_AMT, Q(0.55f)},
    {VA_P_LFO2_RATE, Q(0.12f)}, {VA_P_LFO2_WAVE, Q(LFO_SH)}, {VA_P_LFO2_CUTOFF, Q(0.35f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_RANDOM))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_CUTOFF))}, {VA_P_MOD1_AMT, Q(0.58f)},
    {VA_P_A_ATTACK, Q(0.45f)}, {VA_P_A_SUSTAIN, Q(0.9f)}, {VA_P_A_RELEASE, Q(0.6f)}, {VA_P_CHORUS_MODE, Q(CHORUS_BOTH)},
    {VA_P_CHORUS_MIX, Q(0.6f)}, {VA_P_DELAY_MIX, Q(0.25f)}, {VA_P_DELAY_TONE, Q(0.3f)}, {VA_P_VOLUME, Q(0.918f)},
};
/* OB brass: the American brass stab of the 80s ("Jump"): wide saws, the filter opening fast then settling, played
 * as chords, brighter the harder, chorus II */
static const va_change_t OB_BRASS[] = {
    {VA_P_OSC2_FINE, Q(0.6f)}, {VA_P_MIX_OSC2, Q(0.85f)}, {VA_P_MIX_SUB, Q(0.15f)}, {VA_P_CUTOFF, Q(0.38f)}, {VA_P_RESO, Q(0.15f)},
    {VA_P_FENV_AMT, Q(0.82f)}, {VA_P_F_ATTACK, Q(0.12f)}, {VA_P_F_DECAY, Q(0.5f)}, {VA_P_F_SUSTAIN, Q(0.45f)},
    {VA_P_A_ATTACK, Q(0.05f)}, {VA_P_A_SUSTAIN, Q(0.85f)}, {VA_P_A_RELEASE, Q(0.35f)}, {VA_P_VEL_FILTER, Q(0.4f)},
    {VA_P_DRIVE, Q(0.15f)}, {VA_P_CHORUS_MODE, Q(CHORUS_II)}, {VA_P_CHORUS_MIX, Q(0.5f)}, {VA_P_VOLUME, Q(0.657f)},
};
/* Harp: for arpeggios (ARP on A): a triangle and a quiet saw an octave up, a clean strike, a long ring that fades
 * whatever the key does, brighter the harder, chorus I and a little echo */
static const va_change_t HARP[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(12))}, {VA_P_MIX_OSC2, Q(0.2f)}, {VA_P_CUTOFF, Q(0.5f)},
    {VA_P_RESO, Q(0.1f)}, {VA_P_FENV_AMT, Q(0.7f)}, {VA_P_F_DECAY, Q(0.4f)}, {VA_P_F_SUSTAIN, Q(0.1f)}, {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_DECAY, Q(0.78f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.72f)}, {VA_P_VEL_FILTER, Q(0.3f)},
    {VA_P_CHORUS_MIX, Q(0.3f)}, {VA_P_DELAY_MIX, Q(0.2f)}, {VA_P_DELAY_TONE, Q(0.35f)}, {VA_P_VOLUME, Q(0.793f)},
};
/* Glass: a bell, approached without FM: a triangle and another a tenth and an octave up (+19 semitones, slightly
 * off), the filter open, a fast fade and a long tail, chorus and an echo */
static const va_change_t GLASS[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(19))},
    {VA_P_OSC2_FINE, Q(0.53f)}, {VA_P_MIX_OSC2, Q(0.55f)}, {VA_P_CUTOFF, Q(0.8f)}, {VA_P_RESO, Q(0.1f)}, {VA_P_FENV_AMT, Q(0.5f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.72f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.68f)},
    {VA_P_VEL_SENS, Q(0.7f)}, {VA_P_CHORUS_MIX, Q(0.4f)}, {VA_P_DELAY_FB, Q(0.4f)}, {VA_P_DELAY_MIX, Q(0.3f)},
    {VA_P_VOLUME, Q(0.817f)},
};
/* Dungeon: dungeon synth: a dark organ (a saw and a square an octave down, a sub), a low filter, a slow swell, a slow
 * phaser and a long dark echo, a breath of vibrato: the cellar of a castle (CATHEDRAL when there is a reverb) */
static const va_change_t DUNGEON[] = {
    {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(-12))}, {VA_P_MIX_OSC2, Q(0.6f)}, {VA_P_MIX_SUB, Q(0.4f)},
    {VA_P_CUTOFF, Q(0.3f)}, {VA_P_RESO, Q(0.3f)}, {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_LFO1_RATE, Q(0.35f)}, {VA_P_LFO1_PITCH, Q(0.03f)},
    {VA_P_A_ATTACK, Q(0.5f)}, {VA_P_A_SUSTAIN, Q(1.0f)}, {VA_P_A_RELEASE, Q(0.8f)}, {VA_P_CHORUS_MODE, Q(CHORUS_BOTH)},
    {VA_P_CHORUS_MIX, Q(0.8f)}, {VA_P_PHASER_RATE, Q(0.08f)}, {VA_P_PHASER_MIX, Q(0.3f)}, {VA_P_DELAY_TIME, Q(0.8f)},
    {VA_P_DELAY_FB, Q(0.6f)}, {VA_P_DELAY_TONE, Q(0.2f)}, {VA_P_DELAY_MIX, Q(0.4f)}, {VA_P_VOLUME, Q(0.873f)},
};
/* Music box: the toy, but musical: a triangle and a soft one two octaves up, the filter open, a short tine that
 * fades, a small echo */
static const va_change_t MUSIC_BOX[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(24))},
    {VA_P_OSC2_FINE, Q(0.5f)}, {VA_P_MIX_OSC2, Q(0.25f)}, {VA_P_CUTOFF, Q(0.75f)}, {VA_P_RESO, Q(0.0f)}, {VA_P_KEYTRACK, Q(1.0f)},
    {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.62f)}, {VA_P_A_SUSTAIN, Q(0.0f)},
    {VA_P_A_RELEASE, Q(0.55f)}, {VA_P_VEL_SENS, Q(0.6f)}, {VA_P_DELAY_TIME, Q(0.35f)}, {VA_P_DELAY_FB, Q(0.3f)},
    {VA_P_DELAY_MIX, Q(0.25f)}, {VA_P_VOLUME, Q(0.989f)},
};
/* Acid fold: a new acid, not a 303 copy: ACID 303's line into the FOLD distortion; the accent (velocity) opens the
 * filter, which pushes it into more folds: played hard it turns metallic */
static const va_change_t ACID_FOLD[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_CUTOFF, Q(0.3f)}, {VA_P_RESO, Q(0.8f)}, {VA_P_FENV_AMT, Q(0.82f)},
    {VA_P_F_DECAY, Q(0.32f)}, {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.4f)},
    {VA_P_A_SUSTAIN, Q(0.6f)}, {VA_P_A_RELEASE, Q(0.2f)}, {VA_P_DRIVE, Q(0.55f)}, {VA_P_DRIVE_MODE, Q(DRIVE_FOLD)},
    {VA_P_GLIDE, Q(0.2f)}, {VA_P_VEL_SENS, Q(0.9f)}, {VA_P_VEL_FILTER, Q(0.6f)}, {VA_P_VOLUME, Q(0.725f)},
};
/* Living pad: a pad that moves by itself: LFO1 locked to 2 bars sweeps the cutoff, each note a little apart
 * (RANDOM on osc 2), the pulse width breathing; MOD 3 is MOTION -> CUTOFF, ready for a motion lane (ARP + K2) */
static const va_change_t LIVING_PAD[] = {
    {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_FINE, Q(0.6f)}, {VA_P_MIX_OSC2, Q(0.75f)}, {VA_P_CUTOFF, Q(0.42f)}, {VA_P_RESO, Q(0.3f)}, {VA_P_FENV_AMT, Q(0.55f)}, {VA_P_LFO1_WAVE, Q(LFO_TRIANGLE)},
    {VA_P_LFO1_SYNC, Q(LFO_SYNC(2))}, {VA_P_LFO2_RATE, Q(0.2f)}, {VA_P_LFO2_WAVE, Q(LFO_TRIANGLE)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_LFO1))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_CUTOFF))}, {VA_P_MOD1_AMT, Q(0.62f)},
    {VA_P_MOD2_SRC, Q(MOD_SRC(VA_SRC_RANDOM))}, {VA_P_MOD2_DST, Q(MOD_DST(VA_DST_OSC2))}, {VA_P_MOD2_AMT, Q(0.505f)},
    {VA_P_MOD3_SRC, Q(MOD_SRC(VA_SRC_MOTION))}, {VA_P_MOD3_DST, Q(MOD_DST(VA_DST_CUTOFF))}, {VA_P_MOD3_AMT, Q(0.75f)},
    {VA_P_MOD4_SRC, Q(MOD_SRC(VA_SRC_LFO2))}, {VA_P_MOD4_DST, Q(MOD_DST(VA_DST_PW))}, {VA_P_MOD4_AMT, Q(0.65f)},
    {VA_P_A_ATTACK, Q(0.5f)}, {VA_P_A_SUSTAIN, Q(0.95f)}, {VA_P_A_RELEASE, Q(0.7f)}, {VA_P_CHORUS_MODE, Q(CHORUS_BOTH)},
    {VA_P_CHORUS_MIX, Q(0.6f)}, {VA_P_DELAY_MIX, Q(0.2f)}, {VA_P_DELAY_TONE, Q(0.3f)}, {VA_P_VOLUME, Q(0.53f)},
};

/* ---- the kids theme's sounds (profiles/kids/sounds.conf builds them; electro leaves them out) ----
 * Made with this engine only, no samples. The matrix's FENV -> PITCH bends a note: above 0.5 it starts high and
 * falls, below it starts low and rises; RANDOM sets each note a little apart. */

/* Sparkle: magic glitter: two triangles two octaves apart, each note a hair off (random pitch), a short shine, a long
 * echo that keeps it twinkling */
static const va_change_t SPARKLE[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(24))},
    {VA_P_OSC2_FINE, Q(0.53f)}, {VA_P_MIX_OSC2, Q(0.5f)}, {VA_P_CUTOFF, Q(0.85f)}, {VA_P_RESO, Q(0.05f)}, {VA_P_KEYTRACK, Q(1.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_RANDOM))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.52f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.744f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.744f)},
    {VA_P_CHORUS_MODE, Q(CHORUS_I)}, {VA_P_CHORUS_MIX, Q(0.4f)}, {VA_P_DELAY_TIME, Q(0.35f)}, {VA_P_DELAY_FB, Q(0.55f)},
    {VA_P_DELAY_MIX, Q(0.4f)}, {VA_P_MIX_OSC1, Q(1.0f)}, {VA_P_VOLUME, Q(1.0f)},
};
/* Wand: a magic wand: the note starts low and rises (FENV -> PITCH below 0.5) while the filter opens, a saw an
 * octave up for the shine, chorus and echo */
static const va_change_t WAND[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(12))}, {VA_P_MIX_OSC2, Q(0.3f)}, {VA_P_CUTOFF, Q(0.35f)},
    {VA_P_RESO, Q(0.45f)}, {VA_P_FENV_AMT, Q(0.85f)}, {VA_P_F_ATTACK, Q(0.45f)}, {VA_P_F_DECAY, Q(0.6f)}, {VA_P_F_SUSTAIN, Q(0.6f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.62f)},
    {VA_P_A_ATTACK, Q(0.1f)}, {VA_P_A_SUSTAIN, Q(0.7f)}, {VA_P_A_RELEASE, Q(0.6f)}, {VA_P_CHORUS_MODE, Q(CHORUS_II)},
    {VA_P_CHORUS_MIX, Q(0.5f)}, {VA_P_DELAY_TIME, Q(0.45f)}, {VA_P_DELAY_FB, Q(0.5f)}, {VA_P_DELAY_MIX, Q(0.35f)},
    {VA_P_VOLUME, Q(0.774f)},
};
/* Bubbles: a round blip that pops upward (starts low, rises fast), a resonant low-pass, each bubble its own size */
static const va_change_t BUBBLES[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_CUTOFF, Q(0.45f)}, {VA_P_RESO, Q(0.55f)},
    {VA_P_FENV_AMT, Q(0.7f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.512f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.3f)},
    {VA_P_MOD2_SRC, Q(MOD_SRC(VA_SRC_RANDOM))}, {VA_P_MOD2_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD2_AMT, Q(0.6f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.578f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.578f)},
    {VA_P_DELAY_TIME, Q(0.3f)}, {VA_P_DELAY_FB, Q(0.3f)}, {VA_P_DELAY_MIX, Q(0.25f)}, {VA_P_MIX_OSC1, Q(1.0f)}, {VA_P_VOLUME, Q(0.846f)},
};
/* Rainbow: a pad that opens slowly (the filter envelope's slow attack), a square a fifth up inside, chorus I+II, an
 * echo: a colour that fills the room */
static const va_change_t RAINBOW[] = {
    {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(7))}, {VA_P_OSC2_FINE, Q(0.54f)}, {VA_P_MIX_OSC2, Q(0.5f)},
    {VA_P_CUTOFF, Q(0.3f)}, {VA_P_RESO, Q(0.2f)}, {VA_P_FENV_AMT, Q(0.75f)}, {VA_P_F_ATTACK, Q(0.65f)}, {VA_P_F_SUSTAIN, Q(0.7f)},
    {VA_P_F_RELEASE, Q(0.7f)}, {VA_P_A_ATTACK, Q(0.45f)}, {VA_P_A_SUSTAIN, Q(0.9f)}, {VA_P_A_RELEASE, Q(0.7f)},
    {VA_P_CHORUS_MODE, Q(CHORUS_BOTH)}, {VA_P_CHORUS_MIX, Q(0.7f)}, {VA_P_DELAY_MIX, Q(0.25f)}, {VA_P_DELAY_TONE, Q(0.3f)},
    {VA_P_VOLUME, Q(0.695f)},
};
/* Meow: a cat: a saw through a resonant band-pass (a vowel) that opens and closes ("mee-ow"), the pitch a little up
 * then down, a short glide between notes */
static const va_change_t MEOW[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_FILTER_MODE, Q(FILTER_BP)}, {VA_P_CUTOFF, Q(0.4f)}, {VA_P_RESO, Q(0.8f)},
    {VA_P_FENV_AMT, Q(0.75f)}, {VA_P_F_ATTACK, Q(0.558f)}, {VA_P_F_DECAY, Q(0.652f)}, {VA_P_F_SUSTAIN, Q(0.1f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.56f)},
    {VA_P_A_ATTACK, Q(0.333f)}, {VA_P_A_DECAY, Q(0.712f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.712f)},
    {VA_P_GLIDE, Q(0.2f)}, {VA_P_DRIVE, Q(0.2f)}, {VA_P_MIX_OSC1, Q(1.0f)}, {VA_P_VOLUME, Q(0.977f)},
};
/* Bird: a high triangle chirp that falls fast, a quick trill (LFO1 on the pitch), an echo of the forest */
static const va_change_t BIRD[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_CUTOFF, Q(0.9f)}, {VA_P_RESO, Q(0.0f)},
    {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.533f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.75f)},
    {VA_P_LFO1_RATE, Q(0.9f)}, {VA_P_LFO1_PITCH, Q(0.07f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.614f)},
    {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.614f)}, {VA_P_DELAY_TIME, Q(0.4f)}, {VA_P_DELAY_FB, Q(0.35f)},
    {VA_P_DELAY_MIX, Q(0.3f)}, {VA_P_MIX_OSC1, Q(1.0f)}, {VA_P_OSC2_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(12))}, {VA_P_VOLUME, Q(1.0f)},
};
/* Frog: a low nasal croak: a square through a band-pass, chopped by a fast LFO on the level, the pitch dipping */
static const va_change_t FROG[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_FILTER_MODE, Q(FILTER_BP)},
    {VA_P_CUTOFF, Q(0.3f)}, {VA_P_RESO, Q(0.6f)}, {VA_P_FENV_AMT, Q(0.6f)}, {VA_P_F_DECAY, Q(0.558f)}, {VA_P_F_SUSTAIN, Q(0.2f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_LFO2))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_LEVEL))}, {VA_P_MOD1_AMT, Q(0.9f)},
    {VA_P_MOD2_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD2_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD2_AMT, Q(0.45f)},
    {VA_P_LFO2_RATE, Q(0.72f)}, {VA_P_LFO2_WAVE, Q(LFO_TRIANGLE)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.667f)},
    {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.667f)}, {VA_P_DRIVE, Q(0.3f)}, {VA_P_VOLUME, Q(0.816f)},
};
/* Bee: a buzzing saw, a resonant low-pass, wobbling (vibrato), gliding from flower to flower */
static const va_change_t BEE[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC2_FINE, Q(0.58f)}, {VA_P_MIX_OSC2, Q(0.5f)}, {VA_P_CUTOFF, Q(0.45f)}, {VA_P_RESO, Q(0.45f)},
    {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_LFO1_RATE, Q(0.75f)}, {VA_P_LFO1_PITCH, Q(0.05f)}, {VA_P_LFO2_RATE, Q(0.5f)},
    {VA_P_LFO2_CUTOFF, Q(0.15f)}, {VA_P_A_ATTACK, Q(0.08f)}, {VA_P_A_SUSTAIN, Q(0.9f)}, {VA_P_A_RELEASE, Q(0.25f)},
    {VA_P_GLIDE, Q(0.45f)}, {VA_P_DRIVE, Q(0.2f)}, {VA_P_VOLUME, Q(0.731f)},
};
/* Duck: a short nasal quack: a narrow square through a band-pass, the filter and the pitch snapping down */
static const va_change_t DUCK[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_PW, Q(0.15f)}, {VA_P_MIX_OSC2, Q(0.0f)},
    {VA_P_FILTER_MODE, Q(FILTER_BP)}, {VA_P_CUTOFF, Q(0.5f)}, {VA_P_RESO, Q(0.6f)}, {VA_P_FENV_AMT, Q(0.72f)},
    {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.558f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.6f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.6f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.6f)},
    {VA_P_DRIVE, Q(0.25f)}, {VA_P_MIX_OSC1, Q(1.0f)}, {VA_P_VOLUME, Q(1.0f)},
};
/* Toy piano: a bright little hammer: a triangle and a soft square an octave up, slightly out of tune, short */
static const va_change_t TOY_PIANO[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(12))},
    {VA_P_OSC2_FINE, Q(0.53f)}, {VA_P_MIX_OSC2, Q(0.3f)}, {VA_P_MIX_NOISE, Q(0.05f)}, {VA_P_CUTOFF, Q(0.6f)},
    {VA_P_RESO, Q(0.1f)}, {VA_P_KEYTRACK, Q(0.8f)}, {VA_P_FENV_AMT, Q(0.65f)}, {VA_P_F_DECAY, Q(0.59f)},
    {VA_P_F_SUSTAIN, Q(0.1f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.757f)}, {VA_P_A_SUSTAIN, Q(0.0f)},
    {VA_P_A_RELEASE, Q(0.757f)}, {VA_P_VEL_SENS, Q(0.6f)}, {VA_P_DELAY_MIX, Q(0.1f)}, {VA_P_MIX_OSC1, Q(1.0f)}, {VA_P_VOLUME, Q(1.0f)},
};
/* Xylo: a wooden strike: a triangle and a soft one two octaves up, a click of noise on the strike, very short */
static const va_change_t XYLO[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(24))},
    {VA_P_MIX_OSC2, Q(0.15f)}, {VA_P_MIX_NOISE, Q(0.1f)}, {VA_P_CUTOFF, Q(0.6f)}, {VA_P_RESO, Q(0.1f)}, {VA_P_KEYTRACK, Q(1.0f)},
    {VA_P_FENV_AMT, Q(0.7f)}, {VA_P_F_DECAY, Q(0.488f)}, {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_DECAY, Q(0.712f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.712f)}, {VA_P_VEL_SENS, Q(0.6f)},
    {VA_P_DELAY_TIME, Q(0.3f)}, {VA_P_DELAY_MIX, Q(0.12f)}, {VA_P_MIX_OSC1, Q(1.0f)}, {VA_P_MIX_SUB, Q(0.3f)}, {VA_P_VOLUME, Q(1.0f)},
};
/* Boing: a spring: the pitch jumps up and falls back, a wide fast wobble, fading out */
static const va_change_t BOING[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_SUB, Q(0.3f)},
    {VA_P_CUTOFF, Q(0.6f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.68f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.68f)},
    {VA_P_LFO1_RATE, Q(0.72f)}, {VA_P_LFO1_PITCH, Q(0.15f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.729f)},
    {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.729f)}, {VA_P_MIX_OSC1, Q(1.0f)}, {VA_P_VOLUME, Q(1.0f)},
};
/* Accordion: a musette accordion: two square reeds a little apart that beat, a mellow filter, chorus I */
static const va_change_t ACCORDION[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_FINE, Q(0.62f)}, {VA_P_PW, Q(0.4f)},
    {VA_P_MIX_OSC2, Q(0.8f)}, {VA_P_CUTOFF, Q(0.55f)}, {VA_P_RESO, Q(0.15f)}, {VA_P_FENV_AMT, Q(0.55f)},
    {VA_P_A_ATTACK, Q(0.08f)}, {VA_P_A_SUSTAIN, Q(0.9f)}, {VA_P_A_RELEASE, Q(0.25f)}, {VA_P_CHORUS_MODE, Q(CHORUS_I)},
    {VA_P_CHORUS_MIX, Q(0.4f)}, {VA_P_VOLUME, Q(0.528f)},
};
/* Tuba: round and low: a saw and a sub in a low filter that opens with the breath, a soft start */
static const va_change_t TUBA[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_SUB, Q(0.5f)}, {VA_P_CUTOFF, Q(0.2f)}, {VA_P_RESO, Q(0.1f)},
    {VA_P_FENV_AMT, Q(0.7f)}, {VA_P_F_ATTACK, Q(0.1f)}, {VA_P_F_DECAY, Q(0.4f)}, {VA_P_F_SUSTAIN, Q(0.2f)},
    {VA_P_A_ATTACK, Q(0.1f)}, {VA_P_A_SUSTAIN, Q(0.85f)}, {VA_P_A_RELEASE, Q(0.25f)}, {VA_P_GLIDE, Q(0.1f)},
    {VA_P_VEL_FILTER, Q(0.3f)}, {VA_P_VOLUME, Q(0.956f)},
};
/* Bounce bass: short and round: a square and a sub, a little pitch kick on each note, the filter snapping */
static const va_change_t BOUNCE_BASS[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_SUB, Q(0.6f)},
    {VA_P_CUTOFF, Q(0.3f)}, {VA_P_RESO, Q(0.35f)}, {VA_P_FENV_AMT, Q(0.75f)}, {VA_P_F_DECAY, Q(0.3f)}, {VA_P_F_SUSTAIN, Q(0.1f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.56f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.35f)}, {VA_P_A_SUSTAIN, Q(0.2f)}, {VA_P_A_RELEASE, Q(0.2f)},
    {VA_P_VOLUME, Q(1.0f)},
};
/* Fall: a cartoon fall: a whistle that starts high and dives as long as the key is held, a little wobble */
static const va_change_t FALL[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_CUTOFF, Q(0.75f)},
    {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.8f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.9f)},
    {VA_P_LFO1_RATE, Q(0.6f)}, {VA_P_LFO1_PITCH, Q(0.03f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_SUSTAIN, Q(1.0f)},
    {VA_P_A_RELEASE, Q(0.3f)}, {VA_P_VOLUME, Q(0.726f)},
};
/* Slide: a slide whistle: it glides from note to note (play two keys) and rises at the start of each, a breath */
static const va_change_t SLIDE[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(0.1f)},
    {VA_P_CUTOFF, Q(0.7f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.55f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.35f)},
    {VA_P_A_ATTACK, Q(0.03f)}, {VA_P_A_SUSTAIN, Q(1.0f)}, {VA_P_A_RELEASE, Q(0.25f)}, {VA_P_GLIDE, Q(0.75f)},
    {VA_P_VOLUME, Q(0.727f)},
};
/* Honk: a horn: two squares a major third apart, a nasal band, driven, a little vibrato */
static const va_change_t HONK[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(4))},
    {VA_P_OSC2_FINE, Q(0.5f)}, {VA_P_MIX_OSC2, Q(0.8f)}, {VA_P_FILTER_MODE, Q(FILTER_BP)}, {VA_P_CUTOFF, Q(0.45f)},
    {VA_P_RESO, Q(0.45f)}, {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_LFO1_RATE, Q(0.6f)}, {VA_P_LFO1_PITCH, Q(0.02f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_SUSTAIN, Q(1.0f)}, {VA_P_A_RELEASE, Q(0.1f)}, {VA_P_DRIVE, Q(0.4f)},
    {VA_P_VOLUME, Q(0.515f)},
};
/* Zip: a fast rising rasp: a saw and noise, the pitch rising from low, a band-pass that opens with it */
static const va_change_t ZIP[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(0.4f)}, {VA_P_FILTER_MODE, Q(FILTER_BP)},
    {VA_P_CUTOFF, Q(0.3f)}, {VA_P_RESO, Q(0.5f)}, {VA_P_FENV_AMT, Q(0.85f)}, {VA_P_F_ATTACK, Q(0.614f)}, {VA_P_F_DECAY, Q(0.512f)},
    {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))},
    {VA_P_MOD1_AMT, Q(0.8f)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.652f)}, {VA_P_A_SUSTAIN, Q(0.0f)},
    {VA_P_A_RELEASE, Q(0.652f)}, {VA_P_MIX_OSC1, Q(1.0f)}, {VA_P_DRIVE, Q(0.3f)}, {VA_P_VOLUME, Q(0.888f)},
};
/* Splash: a burst of water noise that settles: noise in a moving low-pass (random on each hit), an echo */
static const va_change_t SPLASH[] = {
    {VA_P_MIX_OSC1, Q(0.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(1.0f)}, {VA_P_CUTOFF, Q(0.55f)}, {VA_P_RESO, Q(0.3f)},
    {VA_P_FENV_AMT, Q(0.7f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.667f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_RANDOM))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_CUTOFF))}, {VA_P_MOD1_AMT, Q(0.6f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.757f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.757f)},
    {VA_P_DELAY_TIME, Q(0.35f)}, {VA_P_DELAY_FB, Q(0.3f)}, {VA_P_DELAY_MIX, Q(0.25f)}, {VA_P_VOLUME, Q(1.0f)},
};

/* --- added 11 Dec 2026 (acid, psy, pads: tools/sound_demos/new_sounds_2026-12.c has their demos) --- */

/* Psy Pluck: the goa riff: two saws a hair apart, a resonant filter snapped shut, an echo on the dotted 1/8 (3/16 at
 * 145 BPM) */
static const va_change_t PSY_PLUCK[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_WAVE, Q(WAVE_SAW)}, {VA_P_MIX_OSC2, Q(0.7f)},
    {VA_P_OSC2_FINE, Q(0.56f)}, {VA_P_CUTOFF, Q(0.4f)}, {VA_P_RESO, Q(0.6f)}, {VA_P_FENV_AMT, Q(0.82f)},
    {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.5327f)}, {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_KEYTRACK, Q(0.5f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.6144f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.5895f)},
    {VA_P_DELAY_TIME, Q(0.9665f)}, {VA_P_DELAY_FB, Q(0.55f)}, {VA_P_DELAY_MIX, Q(0.35f)}, {VA_P_VEL_SENS, Q(0.5f)},
    {VA_P_VOLUME, Q(0.95f)},
};

/* Supersaw: the trance and psy lead: two detuned saws and a sub through the chorus I+II, open, a touch of echo */
static const va_change_t SUPERSAW[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_WAVE, Q(WAVE_SAW)}, {VA_P_MIX_OSC2, Q(0.9f)},
    {VA_P_OSC2_FINE, Q(0.64f)}, {VA_P_MIX_SUB, Q(0.25f)}, {VA_P_CUTOFF, Q(0.8f)}, {VA_P_RESO, Q(0.1f)},
    {VA_P_FENV_AMT, Q(0.5f)}, {VA_P_A_ATTACK, Q(0.2562f)}, {VA_P_A_DECAY, Q(0.7686f)}, {VA_P_A_SUSTAIN, Q(0.85f)},
    {VA_P_A_RELEASE, Q(0.6667f)}, {VA_P_CHORUS_MODE, Q(0.875f)}, {VA_P_CHORUS_MIX, Q(0.65f)},
    {VA_P_DELAY_TIME, Q(0.9545f)}, {VA_P_DELAY_FB, Q(0.35f)}, {VA_P_DELAY_MIX, Q(0.2f)}, {VA_P_VOLUME, Q(0.551f)},
};

/* Acid 303 Dist: "Acid Tracks": a mono saw, high resonance, the velocity opens the filter (accents), glide on tied
 * notes, hard drive, an echo on 3/16 */
static const va_change_t ACID_303_DIST[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SAW)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_CUTOFF, Q(0.24f)}, {VA_P_RESO, Q(0.84f)},
    {VA_P_FENV_AMT, Q(0.76f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.5778f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_KEYTRACK, Q(0.3f)}, {VA_P_VEL_FILTER, Q(0.85f)}, {VA_P_VEL_SENS, Q(0.4f)}, {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_DECAY, Q(0.6667f)}, {VA_P_A_SUSTAIN, Q(0.6f)}, {VA_P_A_RELEASE, Q(0.3333f)}, {VA_P_MONO, Q(1.0f)},
    {VA_P_GLIDE, Q(0.3f)}, {VA_P_DRIVE, Q(0.85f)}, {VA_P_DRIVE_MODE, Q(0.5f)}, {VA_P_DELAY_TIME, Q(1.005f)},
    {VA_P_DELAY_FB, Q(0.4f)}, {VA_P_DELAY_MIX, Q(0.22f)}, {VA_P_VOLUME, Q(0.445f)},
};

/* Psy Fx: noise through a very resonant band-pass, swept slowly (LFO2) and chirping at random (LFO1 S&H on the
 * cutoff): breaks */
static const va_change_t PSY_FX[] = {
    {VA_P_MIX_OSC1, Q(0.0f)}, {VA_P_MIX_NOISE, Q(1.0f)}, {VA_P_FILTER_MODE, Q(0.375f)}, {VA_P_CUTOFF, Q(0.55f)},
    {VA_P_RESO, Q(0.92f)}, {VA_P_KEYTRACK, Q(1.0f)}, {VA_P_LFO2_RATE, Q(0.3251f)}, {VA_P_LFO2_WAVE, Q(0.125f)},
    {VA_P_LFO2_CUTOFF, Q(0.8f)}, {VA_P_LFO1_RATE, Q(0.8118f)}, {VA_P_LFO1_WAVE, Q(0.875f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_LFO1))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_CUTOFF))}, {VA_P_MOD1_AMT, Q(0.72f)},
    {VA_P_A_ATTACK, Q(0.4353f)}, {VA_P_A_SUSTAIN, Q(1.0f)}, {VA_P_A_RELEASE, Q(0.7438f)},
    {VA_P_DELAY_TIME, Q(0.9661f)}, {VA_P_DELAY_FB, Q(0.6f)}, {VA_P_DELAY_MIX, Q(0.3f)}, {VA_P_DRIVE, Q(0.3f)},
    {VA_P_VOLUME, Q(0.331f)},
};

/* Rolling Bass: the psy rolling bass: a dry mono saw and sub, a tight filter snap, for three 16ths after each beat */
static const va_change_t ROLLING_BASS[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SAW)}, {VA_P_MIX_SUB, Q(0.45f)}, {VA_P_CUTOFF, Q(0.3f)}, {VA_P_RESO, Q(0.35f)},
    {VA_P_FENV_AMT, Q(0.72f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.4556f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.5007f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.3784f)},
    {VA_P_MONO, Q(1.0f)}, {VA_P_DRIVE, Q(0.45f)}, {VA_P_VEL_SENS, Q(0.3f)}, {VA_P_VOLUME, Q(1.0f)},
};

/* Talking Drum: a hand drum whose pitch glides down at each hit (the filter envelope bends a triangle) */
static const va_change_t TALKING_DRUM[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_NOISE, Q(0.15f)}, {VA_P_CUTOFF, Q(0.6f)}, {VA_P_RESO, Q(0.2f)},
    {VA_P_FENV_AMT, Q(0.6f)}, {VA_P_F_DECAY, Q(0.5778f)}, {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_KEYTRACK, Q(0.5f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.7f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.6518f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.6518f)},
    {VA_P_DRIVE, Q(0.5f)}, {VA_P_VEL_SENS, Q(0.8f)}, {VA_P_DELAY_TIME, Q(0.8903f)}, {VA_P_DELAY_FB, Q(0.25f)},
    {VA_P_DELAY_MIX, Q(0.1f)}, {VA_P_VOLUME, Q(0.666f)},
};

/* Shimmer Pad: psychill: two saws an octave apart, a slow swell, chorus I+II, a long echo feeding back */
static const va_change_t SHIMMER_PAD[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_COARSE, Q(0.75f)},
    {VA_P_OSC2_FINE, Q(0.53f)}, {VA_P_MIX_OSC2, Q(0.6f)}, {VA_P_CUTOFF, Q(0.56f)}, {VA_P_RESO, Q(0.2f)},
    {VA_P_KEYTRACK, Q(0.5f)}, {VA_P_A_ATTACK, Q(0.7889f)}, {VA_P_A_DECAY, Q(0.8457f)}, {VA_P_A_SUSTAIN, Q(1.0f)},
    {VA_P_A_RELEASE, Q(0.8706f)}, {VA_P_LFO2_RATE, Q(0.1717f)}, {VA_P_LFO2_CUTOFF, Q(0.3f)},
    {VA_P_CHORUS_MODE, Q(0.875f)}, {VA_P_CHORUS_MIX, Q(0.7f)}, {VA_P_DELAY_TIME, Q(1.0f)}, {VA_P_DELAY_FB, Q(0.78f)},
    {VA_P_DELAY_MIX, Q(0.42f)}, {VA_P_VOLUME, Q(0.671f)},
};

/* Tape Pad: a worn pad: a saw and a square, a slow wow on the pitch (LFO1), crushed a little, chorus I */
static const va_change_t TAPE_PAD[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_FINE, Q(0.54f)},
    {VA_P_MIX_OSC2, Q(0.5f)}, {VA_P_CUTOFF, Q(0.46f)}, {VA_P_RESO, Q(0.15f)}, {VA_P_A_ATTACK, Q(0.7118f)},
    {VA_P_A_DECAY, Q(0.8457f)}, {VA_P_A_SUSTAIN, Q(0.9f)}, {VA_P_A_RELEASE, Q(0.7889f)}, {VA_P_LFO1_RATE, Q(0.3435f)},
    {VA_P_LFO1_WAVE, Q(0.125f)}, {VA_P_LFO1_PITCH, Q(0.05f)}, {VA_P_CRUSH, Q(0.35f)}, {VA_P_CHORUS_MODE, Q(0.375f)},
    {VA_P_CHORUS_MIX, Q(0.45f)}, {VA_P_DELAY_TIME, Q(0.9545f)}, {VA_P_DELAY_FB, Q(0.3f)}, {VA_P_DELAY_MIX, Q(0.15f)},
    {VA_P_VOLUME, Q(0.766f)},
};

/* Aah Pad: a choir "aah": two saws through a fixed band-pass (a vowel), slow movement, a light vibrato, chorus I+II
 * */
static const va_change_t AAH_PAD[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_FINE, Q(0.55f)},
    {VA_P_MIX_OSC2, Q(0.8f)}, {VA_P_FILTER_MODE, Q(0.375f)}, {VA_P_CUTOFF, Q(0.62f)}, {VA_P_RESO, Q(0.55f)},
    {VA_P_KEYTRACK, Q(0.0f)}, {VA_P_A_ATTACK, Q(0.7438f)}, {VA_P_A_DECAY, Q(0.8457f)}, {VA_P_A_SUSTAIN, Q(1.0f)},
    {VA_P_A_RELEASE, Q(0.8137f)}, {VA_P_LFO2_RATE, Q(0.2167f)}, {VA_P_LFO2_CUTOFF, Q(0.15f)},
    {VA_P_LFO1_RATE, Q(0.7199f)}, {VA_P_LFO1_PITCH, Q(0.02f)}, {VA_P_CHORUS_MODE, Q(0.875f)},
    {VA_P_CHORUS_MIX, Q(0.6f)}, {VA_P_DELAY_TIME, Q(1.0f)}, {VA_P_DELAY_FB, Q(0.5f)}, {VA_P_DELAY_MIX, Q(0.25f)},
    {VA_P_DRIVE, Q(0.3f)}, {VA_P_VOLUME, Q(0.835f)},
};

/* Space Drone: a drone that moves by itself: saws a fifth apart and a sub, a slow sweep (LFO2), random steps (LFO1
 * S&H), phaser, long echo */
static const va_change_t SPACE_DRONE[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_COARSE, Q(0.6458f)},
    {VA_P_OSC2_FINE, Q(0.52f)}, {VA_P_MIX_OSC2, Q(0.7f)}, {VA_P_MIX_SUB, Q(0.3f)}, {VA_P_MIX_NOISE, Q(0.08f)},
    {VA_P_CUTOFF, Q(0.4f)}, {VA_P_RESO, Q(0.5f)}, {VA_P_LFO2_RATE, Q(0.0735f)}, {VA_P_LFO2_WAVE, Q(0.375f)},
    {VA_P_LFO2_CUTOFF, Q(0.7f)}, {VA_P_LFO1_RATE, Q(0.2801f)}, {VA_P_LFO1_WAVE, Q(0.875f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_LFO1))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_CUTOFF))}, {VA_P_MOD1_AMT, Q(0.6f)},
    {VA_P_PHASER_RATE, Q(0.15f)}, {VA_P_PHASER_DEPTH, Q(0.6f)}, {VA_P_PHASER_MIX, Q(0.4f)},
    {VA_P_A_ATTACK, Q(0.8457f)}, {VA_P_A_SUSTAIN, Q(1.0f)}, {VA_P_A_RELEASE, Q(0.8909f)}, {VA_P_DELAY_TIME, Q(1.0f)},
    {VA_P_DELAY_FB, Q(0.7f)}, {VA_P_DELAY_MIX, Q(0.35f)}, {VA_P_VOLUME, Q(0.665f)},
};

/* Piano: plain, for a child who plays the real one: a saw and a soft octave above, the brightness falling fast after
 * the hammer (the filter's envelope, harder with the velocity), the note dying away in ~2.5 s with no sustain, a short
 * release, a touch of chorus. Velocity matters, as on a piano. */
static const va_change_t PIANO[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SAW)}, {VA_P_OSC2_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(12))},
    {VA_P_OSC2_FINE, Q(0.51f)}, {VA_P_MIX_OSC2, Q(0.35f)}, {VA_P_MIX_SUB, Q(0.1f)},
    {VA_P_CUTOFF, Q(0.42f)}, {VA_P_RESO, Q(0.05f)}, {VA_P_KEYTRACK, Q(0.7f)}, {VA_P_FENV_AMT, Q(0.7f)},
    {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.6915f)}, {VA_P_F_SUSTAIN, Q(0.12f)}, {VA_P_VEL_FILTER, Q(0.7f)},
    {VA_P_A_ATTACK, Q(0.077f)}, {VA_P_A_DECAY, Q(0.871f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.635f)},
    {VA_P_VEL_SENS, Q(0.75f)}, {VA_P_CHORUS_MODE, Q(CHORUS_I)}, {VA_P_CHORUS_MIX, Q(0.25f)}, {VA_P_VOLUME, Q(0.707f)},
};

/* FM Piano: the 80s FM electric piano, as near as a VA gets: a soft triangle body and a triangle two octaves up, a bell
 * on the attack (the filter wide open for a moment then closing on the keytracked body, a little resonance ringing),
 * slightly detuned for the shimmer, a long decay with a little sustain, chorus. */
static const va_change_t FM_PIANO[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(24))},
    {VA_P_OSC2_FINE, Q(0.53f)}, {VA_P_MIX_OSC2, Q(0.4f)},
    {VA_P_CUTOFF, Q(0.3f)}, {VA_P_RESO, Q(0.25f)}, {VA_P_KEYTRACK, Q(1.0f)}, {VA_P_FENV_AMT, Q(0.78f)},
    {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.6135f)}, {VA_P_F_SUSTAIN, Q(0.0f)}, {VA_P_VEL_FILTER, Q(0.6f)},
    {VA_P_A_ATTACK, Q(0.077f)}, {VA_P_A_DECAY, Q(0.846f)}, {VA_P_A_SUSTAIN, Q(0.12f)}, {VA_P_A_RELEASE, Q(0.667f)},
    {VA_P_VEL_SENS, Q(0.7f)}, {VA_P_CHORUS_MODE, Q(CHORUS_I)}, {VA_P_CHORUS_MIX, Q(0.45f)}, {VA_P_VOLUME, Q(0.707f)},
};

/* Kids' drums to play on A (the kits are for the tracks and the pads), cartoon and manga. Their pitch drops last 60 ms
 * and more: shorter, a small speaker does not tell them (doc 23). */
/* Boing Drum: a cartoon spring: a triangle and an octave square falling a long way in 250 ms, wobbling at 11 Hz */
static const va_change_t BOING_DRUM[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(12))},
    {VA_P_MIX_OSC2, Q(0.2f)}, {VA_P_CUTOFF, Q(0.55f)}, {VA_P_KEYTRACK, Q(0.5f)}, {VA_P_FENV_AMT, Q(0.62f)},
    {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.614f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.8f)},
    {VA_P_LFO1_RATE, Q(0.845f)}, {VA_P_LFO1_WAVE, Q(LFO_SINE)},
    {VA_P_MOD2_SRC, Q(MOD_SRC(VA_SRC_LFO1))}, {VA_P_MOD2_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD2_AMT, Q(0.56f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.712f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.635f)},
    {VA_P_VEL_SENS, Q(0.7f)}, {VA_P_VOLUME, Q(0.619f)},
};
/* Taiko: a manga "don": a triangle and its sub with a slap of noise, an 80 ms drop, warm tube drive, a short echo */
static const va_change_t TAIKO[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_MIX_SUB, Q(0.4f)}, {VA_P_MIX_NOISE, Q(0.3f)},
    {VA_P_CUTOFF, Q(0.45f)}, {VA_P_RESO, Q(0.1f)}, {VA_P_KEYTRACK, Q(0.5f)}, {VA_P_FENV_AMT, Q(0.7f)},
    {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.4876f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.6f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.712f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.712f)},
    {VA_P_DRIVE, Q(0.6f)}, {VA_P_DRIVE_MODE, Q(0.167f)}, {VA_P_VEL_SENS, Q(0.85f)},
    {VA_P_DELAY_TIME, Q(0.6f)}, {VA_P_DELAY_FB, Q(0.3f)}, {VA_P_DELAY_MIX, Q(0.12f)}, {VA_P_VOLUME, Q(0.619f)},
};
/* Pop Drum: a toy "pon": a square and a triangle an octave up, a 60 ms blip down, short, bright, a little chorus */
static const va_change_t POP_DRUM[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(12))},
    {VA_P_MIX_OSC2, Q(0.3f)}, {VA_P_CUTOFF, Q(0.6f)}, {VA_P_RESO, Q(0.3f)}, {VA_P_KEYTRACK, Q(0.6f)},
    {VA_P_FENV_AMT, Q(0.65f)}, {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.4556f)}, {VA_P_F_SUSTAIN, Q(0.0f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.66f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.64f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.64f)},
    {VA_P_VEL_SENS, Q(0.7f)}, {VA_P_CHORUS_MODE, Q(CHORUS_I)}, {VA_P_CHORUS_MIX, Q(0.3f)}, {VA_P_VOLUME, Q(0.547f)},
};

/* a synth sound left out (sounds.conf "-", va_built.h VA_ON_x 0): no changes, its table unused and dropped; a theme
 * (profiles/) brings its own list */
#include "../../../profiles/select.h"
#ifdef OLS_VA_BUILT
#include OLS_VA_BUILT
#else
#include "va_built.h"
#endif
/* Jingle: sleigh bells: a square and another a 19th up (metal), noise, through a high-pass, shaken (LFO2 on the level) */
static const va_change_t JINGLE[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_PW, Q(0.3f)}, {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(19))},
    {VA_P_OSC2_FINE, Q(0.6f)}, {VA_P_MIX_OSC2, Q(0.7f)}, {VA_P_MIX_NOISE, Q(0.45f)}, {VA_P_FILTER_MODE, Q(FILTER_HP)},
    {VA_P_CUTOFF, Q(0.5f)}, {VA_P_RESO, Q(0.3f)}, {VA_P_DRIVE, Q(0.3f)}, {VA_P_KEYTRACK, Q(0.5f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_LFO2))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_LEVEL))}, {VA_P_MOD1_AMT, Q(0.72f)},
    {VA_P_LFO2_RATE, Q(0.82f)}, {VA_P_LFO2_WAVE, Q(LFO_TRIANGLE)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.712f)},
    {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.712f)}, {VA_P_DELAY_MIX, Q(0.15f)}, {VA_P_MIX_OSC1, Q(1.0f)},
    {VA_P_VOLUME, Q(0.879f)},
};
/* Xmas bells: a triangle and its out-of-tune 19th (a bell's partial), a long ring, chorus and a hall-like echo */
static const va_change_t XMAS_BELLS[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(19))},
    {VA_P_OSC2_FINE, Q(0.55f)}, {VA_P_MIX_OSC2, Q(0.5f)}, {VA_P_CUTOFF, Q(0.8f)}, {VA_P_RESO, Q(0.1f)}, {VA_P_KEYTRACK, Q(0.8f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.75f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.7f)},
    {VA_P_VEL_SENS, Q(0.5f)}, {VA_P_CHORUS_MODE, Q(CHORUS_I)}, {VA_P_CHORUS_MIX, Q(0.4f)}, {VA_P_DELAY_TIME, Q(0.45f)},
    {VA_P_DELAY_FB, Q(0.35f)}, {VA_P_DELAY_MIX, Q(0.25f)}, {VA_P_MIX_OSC1, Q(1.0f)}, {VA_P_VOLUME, Q(0.771f)},
};
/* Elf: a squeaky little voice: a narrow square in a resonant band-pass, the pitch jumping up on each note, a fast
 * vibrato, a short glide */
static const va_change_t ELF[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC1_WAVE, Q(WAVE_SQUARE)}, {VA_P_PW, Q(0.2f)}, {VA_P_MIX_OSC2, Q(0.0f)},
    {VA_P_FILTER_MODE, Q(FILTER_BP)}, {VA_P_CUTOFF, Q(0.6f)}, {VA_P_RESO, Q(0.65f)}, {VA_P_FENV_AMT, Q(0.68f)},
    {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.2f)}, {VA_P_F_SUSTAIN, Q(0.3f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD1_AMT, Q(0.6f)},
    {VA_P_LFO1_RATE, Q(0.8f)}, {VA_P_LFO1_PITCH, Q(0.06f)}, {VA_P_GLIDE, Q(0.15f)}, {VA_P_A_ATTACK, Q(0.0f)},
    {VA_P_A_DECAY, Q(0.4f)}, {VA_P_A_SUSTAIN, Q(0.5f)}, {VA_P_A_RELEASE, Q(0.2f)}, {VA_P_DRIVE, Q(0.15f)},
    {VA_P_MIX_OSC1, Q(1.0f)}, {VA_P_VOLUME, Q(0.97f)},
};
/* Crystal: two glassy triangles two octaves apart, a little out of tune, a shimmering echo and chorus II */
static const va_change_t CRYSTAL[] = {
    {VA_P_OSC1_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_WAVE, Q(WAVE_TRIANGLE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(24))},
    {VA_P_OSC2_FINE, Q(0.56f)}, {VA_P_MIX_OSC2, Q(0.4f)}, {VA_P_CUTOFF, Q(0.85f)}, {VA_P_KEYTRACK, Q(1.0f)},
    {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.55f)}, {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.6f)},
    {VA_P_VEL_SENS, Q(0.6f)}, {VA_P_CHORUS_MODE, Q(CHORUS_II)}, {VA_P_CHORUS_MIX, Q(0.5f)}, {VA_P_DELAY_TIME, Q(0.35f)},
    {VA_P_DELAY_FB, Q(0.45f)}, {VA_P_DELAY_MIX, Q(0.35f)}, {VA_P_MIX_OSC1, Q(1.0f)}, {VA_P_VOLUME, Q(1.0f)},
};
/* Handclap: noise in a band-pass that follows the keys, cut into quick bursts (LFO2 on the level, from the hit), a
 * small room */
static const va_change_t HANDCLAP[] = {
    {VA_P_MIX_OSC1, Q(0.0f)}, {VA_P_MIX_OSC2, Q(0.0f)}, {VA_P_MIX_NOISE, Q(1.0f)}, {VA_P_FILTER_MODE, Q(FILTER_BP)},
    {VA_P_CUTOFF, Q(0.5f)}, {VA_P_RESO, Q(0.25f)}, {VA_P_DRIVE, Q(0.6f)}, {VA_P_KEYTRACK, Q(0.6f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_LFO2))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_LEVEL))}, {VA_P_MOD1_AMT, Q(0.62f)},
    {VA_P_LFO2_RATE, Q(0.88f)}, {VA_P_LFO2_TRIG, Q(LFO_RETRIG)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.578f)},
    {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.578f)}, {VA_P_DELAY_TIME, Q(0.15f)}, {VA_P_DELAY_MIX, Q(0.1f)},
    {VA_P_VOLUME, Q(0.872f)},
};
/* Oink: a pig's snort: a saw and a square a fourth down in a band-pass, rattled (LFO2 on the level), the pitch
 * dropping a little, driven */
static const va_change_t OINK[] = {
    {VA_P_MONO, Q(1.0f)}, {VA_P_OSC2_WAVE, Q(WAVE_SQUARE)}, {VA_P_OSC2_COARSE, Q(SEMITONES(-5))}, {VA_P_MIX_OSC2, Q(0.6f)},
    {VA_P_FILTER_MODE, Q(FILTER_BP)}, {VA_P_CUTOFF, Q(0.42f)}, {VA_P_RESO, Q(0.55f)}, {VA_P_FENV_AMT, Q(0.62f)},
    {VA_P_F_ATTACK, Q(0.0f)}, {VA_P_F_DECAY, Q(0.59f)}, {VA_P_F_SUSTAIN, Q(0.1f)},
    {VA_P_MOD1_SRC, Q(MOD_SRC(VA_SRC_LFO2))}, {VA_P_MOD1_DST, Q(MOD_DST(VA_DST_CUTOFF))}, {VA_P_MOD1_AMT, Q(0.8f)},
    {VA_P_MOD2_SRC, Q(MOD_SRC(VA_SRC_FENV))}, {VA_P_MOD2_DST, Q(MOD_DST(VA_DST_PITCH))}, {VA_P_MOD2_AMT, Q(0.42f)},
    {VA_P_LFO2_RATE, Q(0.78f)}, {VA_P_LFO2_WAVE, Q(LFO_TRIANGLE)}, {VA_P_A_ATTACK, Q(0.0f)}, {VA_P_A_DECAY, Q(0.652f)},
    {VA_P_A_SUSTAIN, Q(0.0f)}, {VA_P_A_RELEASE, Q(0.652f)}, {VA_P_DRIVE, Q(0.55f)}, {VA_P_MIX_OSC1, Q(1.0f)},
    {VA_P_VOLUME, Q(0.804f)},
};

#define CHANGES(t) { VA_ON_##t ? t : 0, VA_ON_##t ? (uint8_t)(sizeof t / sizeof t[0]) : 0u }
static const struct {
    const va_change_t *c;
    uint8_t n;
} PRESET_CHANGES[VA_PRESET_COUNT] = {
    [VA_PRESET_BASS] = CHANGES(BASS),
    [VA_PRESET_PAD] = CHANGES(PAD),
    [VA_PRESET_LEAD] = CHANGES(LEAD),
    [VA_PRESET_ACID] = CHANGES(ACID),
    [VA_PRESET_STRINGS] = CHANGES(STRINGS),
    [VA_PRESET_BRASS] = CHANGES(BRASS),
    [VA_PRESET_PLUCK] = CHANGES(PLUCK),
    [VA_PRESET_ORGAN] = CHANGES(ORGAN),
    [VA_PRESET_SUB] = CHANGES(SUB),
    [VA_PRESET_SWEEP] = CHANGES(SWEEP),
    [VA_PRESET_WIND] = CHANGES(WIND),
    [VA_PRESET_HOLD] = CHANGES(HOLD),
    [VA_PRESET_WHALE] = CHANGES(WHALE),
    [VA_PRESET_SCREECH] = CHANGES(SCREECH),
    [VA_PRESET_GRUNGE] = CHANGES(GRUNGE),
    [VA_PRESET_DRONE] = CHANGES(DRONE),
    [VA_PRESET_ACID_SQUARE] = CHANGES(ACID_SQUARE),
    [VA_PRESET_ACID_SCREAM] = CHANGES(ACID_SCREAM),
    [VA_PRESET_ACID_DEEP] = CHANGES(ACID_DEEP),
    [VA_PRESET_REESE] = CHANGES(REESE),
    [VA_PRESET_WOBBLE] = CHANGES(WOBBLE),
    [VA_PRESET_DEEP_SUB] = CHANGES(DEEP_SUB),
    [VA_PRESET_DUB_SIREN] = CHANGES(DUB_SIREN),
    [VA_PRESET_STAB] = CHANGES(STAB),
    [VA_PRESET_POLY] = CHANGES(POLY),
    [VA_PRESET_THUNDER] = CHANGES(THUNDER),
    [VA_PRESET_RAIN] = CHANGES(RAIN),
    [VA_PRESET_CREAK] = CHANGES(CREAK),
    [VA_PRESET_STRINGS70] = CHANGES(STRINGS70),
    [VA_PRESET_VKEYS] = CHANGES(VKEYS),
    [VA_PRESET_TALK] = CHANGES(TALK),
    [VA_PRESET_PSY_BASS] = CHANGES(PSY_BASS),
    [VA_PRESET_ZAP] = CHANGES(ZAP),
    [VA_PRESET_LASER] = CHANGES(LASER),
    [VA_PRESET_BLIP] = CHANGES(BLIP),
    [VA_PRESET_METAL] = CHANGES(METAL),
    [VA_PRESET_ARP] = CHANGES(ARP),
    [VA_PRESET_CHOIR] = CHANGES(CHOIR),
    [VA_PRESET_NOISE] = CHANGES(NOISE),
    [VA_PRESET_RISER] = CHANGES(RISER),
    [VA_PRESET_DOWNLIFTER] = CHANGES(DOWNLIFTER),
    [VA_PRESET_SHAKER] = CHANGES(SHAKER),
    [VA_PRESET_PLATE] = CHANGES(PLATE),
    [VA_PRESET_DUB_CHORD] = CHANGES(DUB_CHORD),
    [VA_PRESET_DEEP_PAD] = CHANGES(DEEP_PAD),
    [VA_PRESET_DEEP_STAB] = CHANGES(DEEP_STAB),
    [VA_PRESET_BOOM] = CHANGES(BOOM),
    [VA_PRESET_RUMBLE] = CHANGES(RUMBLE),
    [VA_PRESET_HOOVER] = CHANGES(HOOVER),
    [VA_PRESET_GOA_LEAD] = CHANGES(GOA_LEAD),
    [VA_PRESET_SQUELCH] = CHANGES(SQUELCH),
    [VA_PRESET_RUBBER] = CHANGES(RUBBER),
    [VA_PRESET_BLEEP] = CHANGES(BLEEP),
    [VA_PRESET_CLICK] = CHANGES(CLICK),
    [VA_PRESET_SAX] = CHANGES(SAX),
    [VA_PRESET_LUTE] = CHANGES(LUTE),
    [VA_PRESET_FLUTE] = CHANGES(FLUTE),
    [VA_PRESET_BAGPIPE] = CHANGES(BAGPIPE),
    [VA_PRESET_DROPS] = CHANGES(DROPS),
    [VA_PRESET_TRIBAL] = CHANGES(TRIBAL),
    [VA_PRESET_PWM_PAD] = CHANGES(PWM_PAD),
    [VA_PRESET_SYNTH_BASS] = CHANGES(SYNTH_BASS),
    [VA_PRESET_FAT_MONO] = CHANGES(FAT_MONO),
    [VA_PRESET_FOREST_BASS] = CHANGES(FOREST_BASS),
    [VA_PRESET_AIRPORT_PAD] = CHANGES(AIRPORT_PAD),
    [VA_PRESET_BREATH] = CHANGES(BREATH),
    [VA_PRESET_OB_BRASS] = CHANGES(OB_BRASS),
    [VA_PRESET_HARP] = CHANGES(HARP),
    [VA_PRESET_GLASS] = CHANGES(GLASS),
    [VA_PRESET_DUNGEON] = CHANGES(DUNGEON),
    [VA_PRESET_MUSIC_BOX] = CHANGES(MUSIC_BOX),
    [VA_PRESET_ACID_FOLD] = CHANGES(ACID_FOLD),
    [VA_PRESET_LIVING_PAD] = CHANGES(LIVING_PAD),
    [VA_PRESET_SPARKLE] = CHANGES(SPARKLE),
    [VA_PRESET_WAND] = CHANGES(WAND),
    [VA_PRESET_BUBBLES] = CHANGES(BUBBLES),
    [VA_PRESET_RAINBOW] = CHANGES(RAINBOW),
    [VA_PRESET_MEOW] = CHANGES(MEOW),
    [VA_PRESET_BIRD] = CHANGES(BIRD),
    [VA_PRESET_FROG] = CHANGES(FROG),
    [VA_PRESET_BEE] = CHANGES(BEE),
    [VA_PRESET_DUCK] = CHANGES(DUCK),
    [VA_PRESET_TOY_PIANO] = CHANGES(TOY_PIANO),
    [VA_PRESET_XYLO] = CHANGES(XYLO),
    [VA_PRESET_BOING] = CHANGES(BOING),
    [VA_PRESET_ACCORDION] = CHANGES(ACCORDION),
    [VA_PRESET_TUBA] = CHANGES(TUBA),
    [VA_PRESET_BOUNCE_BASS] = CHANGES(BOUNCE_BASS),
    [VA_PRESET_FALL] = CHANGES(FALL),
    [VA_PRESET_SLIDE] = CHANGES(SLIDE),
    [VA_PRESET_HONK] = CHANGES(HONK),
    [VA_PRESET_ZIP] = CHANGES(ZIP),
    [VA_PRESET_SPLASH] = CHANGES(SPLASH),
    [VA_PRESET_JINGLE] = CHANGES(JINGLE),
    [VA_PRESET_XMAS_BELLS] = CHANGES(XMAS_BELLS),
    [VA_PRESET_ELF] = CHANGES(ELF),
    [VA_PRESET_CRYSTAL] = CHANGES(CRYSTAL),
    [VA_PRESET_HANDCLAP] = CHANGES(HANDCLAP),
    [VA_PRESET_OINK] = CHANGES(OINK),
    [VA_PRESET_PSY_PLUCK] = CHANGES(PSY_PLUCK),
    [VA_PRESET_SUPERSAW] = CHANGES(SUPERSAW),
    [VA_PRESET_ACID_303_DIST] = CHANGES(ACID_303_DIST),
    [VA_PRESET_PSY_FX] = CHANGES(PSY_FX),
    [VA_PRESET_ROLLING_BASS] = CHANGES(ROLLING_BASS),
    [VA_PRESET_TALKING_DRUM] = CHANGES(TALKING_DRUM),
    [VA_PRESET_SHIMMER_PAD] = CHANGES(SHIMMER_PAD),
    [VA_PRESET_TAPE_PAD] = CHANGES(TAPE_PAD),
    [VA_PRESET_AAH_PAD] = CHANGES(AAH_PAD),
    [VA_PRESET_SPACE_DRONE] = CHANGES(SPACE_DRONE),
    [VA_PRESET_PIANO] = CHANGES(PIANO),
    [VA_PRESET_FM_PIANO] = CHANGES(FM_PIANO),
    [VA_PRESET_BOING_DRUM] = CHANGES(BOING_DRUM),
    [VA_PRESET_TAIKO] = CHANGES(TAIKO),
    [VA_PRESET_POP_DRUM] = CHANGES(POP_DRUM),
};

#ifdef OLS_DEV_SOUNDS
static float va_dev_value[VA_PRESET_COUNT][VA_P_COUNT];
static uint8_t va_dev_on[VA_PRESET_COUNT][VA_P_COUNT];

void engine_va_dev_set(int preset, uint16_t id, float value01)
{
    if (preset < 0 || preset >= VA_PRESET_COUNT || id >= VA_P_COUNT) {
        return;
    }
    va_dev_on[preset][id] = value01 >= 0.0f;
    va_dev_value[preset][id] = value01 > 1.0f ? 1.0f : value01;
}

void engine_va_dev_clear(int preset)
{
    for (int p = 0; p < VA_PRESET_COUNT; p++) {
        if (preset < 0 || p == preset) {
            for (int i = 0; i < VA_P_COUNT; i++) {
                va_dev_on[p][i] = 0;
            }
        }
    }
}
#endif

void engine_va_load_preset(engine_va_t *e, va_preset_t preset)
{
    for (int i = 0; i < VA_P_COUNT; i++) {
        engine_va_set_param(e, (uint16_t)i, PRESET_INIT[i]);
    }

    if ((unsigned)preset < VA_PRESET_COUNT) {
        for (uint32_t i = 0; i < PRESET_CHANGES[preset].n; i++) {
            engine_va_set_param(e, PRESET_CHANGES[preset].c[i].id,
                                 (float)PRESET_CHANGES[preset].c[i].value * (1.0f / 65535.0f));
        }
#ifdef OLS_DEV_SOUNDS
        for (int i = 0; i < VA_P_COUNT; i++) {
            if (va_dev_on[preset][i]) {
                engine_va_set_param(e, (uint16_t)i, va_dev_value[preset][i]);
            }
        }
#endif
    }
    /* a new sound starts exactly where it should, without gliding from the old one */
    engine_va_snap(e);
}
