/*
 * OpenVALive - FM-1 app: what is kept in flash (fm1-base's store).
 *
 *   OBJ_SETTINGS     octave, knob page, presets shown per track (a few bytes)
 *   OBJ_PROJECT_A/B  the live set: every sound, loop and scene (core/live/project.c),
 *                    split in two objects because one holds at most 3840 bytes
 *
 * The project chunk A starts with the total size (2 bytes), so a loader
 * knows whether chunk B belongs to it.
 */

#include <stddef.h>                             /* (offsetof: a format that grew at its end) */

#define CHUNK_A_DATA (PLAT_STORE_MAX - 2u)
/* a full live set (every pattern full, its motion lanes left out) must fit the two objects: more engine parameters
 * need a third one */
typedef char project_fits_two_objects[(OLS_PROJECT_NO_LANE <= CHUNK_A_DATA + PLAT_STORE_MAX) ? 1 : -1];

/* the settings OLSB added, from an older format: each D# / G# key as its D# / G# was, the EQ flat, the page kept */
static void settings_fill_new(void)
{
    for (uint32_t j = 0; j < PERC_KEYS; j++) {
        set.perc[j] = (j & 1u) ? set.drum_gs : set.drum_ds;
    }
    for (uint32_t b = 0; b < EQ_BANDS; b++) {
        set.eq[b] = 128u;
    }
    ols_zero(set.new_page, sizeof set.new_page);
    set.pad_kit = PAD_KIT_DEFAULT;
}

/* QUANTIZE and its force, from the settings (OPTION CONTROL): AUTO at 60 % until set */
static uint8_t quant_mode(void)
{
    return (set.quant & QUANT_SET) ? (uint8_t)(set.quant & 3u) : OLS_QUANT_AUTO;
}

static uint8_t quant_force(void)
{
    return (set.quant & QUANT_SET) ? (uint8_t)(((set.quant >> 2) & 15u) * 10u) : OLS_QUANT_FORCE;
}

static void conf_defaults(void)
{
    set.drum_map = DRUM_MAP_ORIGINAL;
    set.drum_ds = 0;                            /* COWBELL */
    set.drum_gs = 2;                            /* TRIANGLE */
    set.keys_screen = APP_KEYS_SCREEN;
    set.wheel_pan = 0;
    set.no_help = 0;                            /* the help pages at start */
    set.quant = 0;                              /* AUTO at 60 % */
    set.max_vol = OLS_PROFILE_MAX_VOL;          /* the theme's (electro: none, 100 %) */
    set.scale = OLS_PROFILE_SCALE;              /* the theme's (electro: off) */
    for (uint32_t i = 0; i < sizeof set.hidden; i++) {   /* every sound offered but the ones sounds.conf hides (~) */
        set.hidden[i] = SOUND_HIDDEN_START[i];
    }
    settings_fill_new();
}

/* Settings another theme saved (installed over it): this theme's sounds at start, hidden sounds, pad kit, MAX VOLUME
 * and SCALE LOCK; the rest (octaves, MIDI, drum keys, EQ...) is kept */
static void theme_start(void)
{
    for (int t = 0; t < TRACKS; t++) {
        set.preset[t] = DEFAULT_SOUND[t];
    }
    set.live_sound = LIVE_DEFAULT_SOUND;
    for (uint32_t i = 0; i < sizeof set.hidden; i++) {
        set.hidden[i] = SOUND_HIDDEN_START[i];
    }
    set.pad_kit = PAD_KIT_DEFAULT;
    set.max_vol = OLS_PROFILE_MAX_VOL;
    set.scale = OLS_PROFILE_SCALE;
    set.theme = OLS_PROFILE_ID;
}

static void settings_defaults(void)
{
    set.magic = SET_MAGIC;
    for (int l = 0; l <= TRACKS; l++) {
        set.octave[l] = 0;
    }
    set.page = PAGE_SOUND;
    for (int t = 0; t < TRACKS; t++) {
        set.preset[t] = DEFAULT_SOUND[t];
    }
    set.controller = 0;
    set.midi_ch = 0;
    set.live_sound = LIVE_DEFAULT_SOUND;
    set.arp_mode = ARP_OFF;
    set.clock = 0;                              /* CLOCK IN and OUT off */
    set.theme = OLS_PROFILE_ID;
    conf_defaults();
}

/* CLOCK IN / CLOCK OUT as saved, before the audio starts (straight into the Live Core) */
static void apply_clock_settings(void)
{
    clock_set_external(&live.clock, (set.clock & CLOCK_IN_BIT) != 0u);
    engine_va_delay_sync = !(set.clock & DELAY_FREE_BIT);   /* DELAY TIME: SYNC unless FREE */
    live.send_clock = (uint8_t)((set.clock & CLOCK_OUT_BIT) != 0u);
}

/* The MIDI parser's channel (a byte the audio side reads: one store, no tearing). */
static void apply_midi_channel(void)
{
    if (set.midi_ch == 0u) {
        midi.channel = MIDI_OMNI;
    } else if (set.midi_ch == MIDI_CH_CLOCK) {
        midi.channel = MIDI_NONE;
    } else {
        midi.channel = (uint8_t)(set.midi_ch - 1u);
    }
}

static int new_valid(void)
{
    for (int u = 0; u < OLS_USER_SOUNDS; u++) {
        if (!ols_sound_exists(set.user_from[u])) {
            set.user_from[u] = USER_FROM_NONE;  /* (not a reason to drop the settings) */
        }
    }
    if (set.no_help > 1u) {
        set.no_help = 0;                        /* (padding before: not a reason to drop the settings) */
    }
    if (set.max_vol != 0u && (set.max_vol < MAX_VOL_MIN || set.max_vol >= 100u || set.max_vol % MAX_VOL_STEP)) {
        set.max_vol = 0;                        /* (not a reason to drop the settings: no ceiling) */
    }
    if (set.scale >= SCALES) {
        set.scale = SCALE_OFF;                  /* (padding before: not a reason to drop the settings) */
    }
    if (set.clock & 4u) {
        set.clock = 0;                          /* (the one bit no setting uses: not ours, start clean) */
    }
    if (!(set.quant & QUANT_SET) || (set.quant & 3u) > OLS_QUANT_AUTO || ((set.quant >> 2) & 15u) > 10u) {
        set.quant = 0;                          /* (padding before: AUTO at 60 %) */
    }
    if (set.pad_kit >= DR_KIT_COUNT) {
        set.pad_kit = PAD_KIT_DEFAULT;          /* (padding before: not a reason to drop the settings) */
    }
    for (uint32_t j = 0; j < PERC_KEYS; j++) {
        if (set.perc[j] >= DRUM_PERCS) {
            return 0;
        }
    }
    for (int l = 0; l <= TRACKS; l++) {
        if (set.new_page[l] > PAGE_COUNT) {
            return 0;
        }
    }
    return 1;
}

static int settings_valid(int loaded_size)
{
    if (loaded_size != (int)sizeof set || set.magic != SET_MAGIC || set.page >= PAGE_COUNT) {
        return 0;
    }
    for (int l = 0; l <= TRACKS; l++) {
        if (set.octave[l] < -3 || set.octave[l] > 3) {
            return 0;
        }
    }
    for (int t = 0; t < TRACKS; t++) {
        if (!sound_built(set.preset[t])) {
            set.preset[t] = DEFAULT_SOUND[t];   /* a sound this firmware leaves out (sounds.conf): the line's own */
        }
    }
    if (set.live_sound < OLS_SOUND_TOTAL && !sound_built(set.live_sound)) {
        set.live_sound = LIVE_DEFAULT_SOUND;
    }
    if (set.out[OUT_LIMITER] >= LIMITER_CHOICES || set.out[OUT_SPK_BASS] >= SPK_BASS_CHOICES) {
        set.out[OUT_LIMITER] = set.out[OUT_SPK_BASS] = 0;   /* (off their range: their defaults, the rest kept) */
    }
    for (uint32_t p = 0; p < APP_MIDI_PADS; p++) {
        if (set.pad_ch[p] > 16u || set.pad_note[p] > 128u) {
            set.pad_ch[p] = set.pad_note[p] = 0;   /* (one pad off its range: back to its default, the rest kept) */
        }
    }
    return set.controller <= 1u && set.midi_ch <= MIDI_CH_CLOCK && set.arp_mode < ARP_MODES
           && live_sound_ok(set.live_sound) && set.drum_map <= DRUM_MAP_GM && set.drum_ds < DRUM_PERCS
           && set.drum_gs < DRUM_PERCS && set.keys_screen <= 1u && set.wheel_pan <= 1u && new_valid();
}

/* Before OLS8 the 17 synth sounds came first, the drum kits and USER sounds right after: 7 synth sounds were added
 * after INIT, so those move 7 up (every older format ends here) */
#define OLD_VA_SOUNDS 17u
/* a sound numbered in a row (every format before OLSI: the synth sounds, then from `first` its `kits` drum kits and the
 * USER sounds) -> its fixed number now (bank.h), or 0xFF */
static uint32_t sound_row(uint32_t s, uint32_t first, uint32_t kits)
{
    if (s < first) {
        return s;
    }
    s -= first;
    return s < kits ? OLS_SOUND_FIRST_DRUM + s
           : (s - kits < OLS_USER_SOUNDS ? OLS_SOUND_FIRST_USER + s - kits : 0xFFu);
}

/* every format from OLS4 to OLSG had five drum kits (606 and PSY came with OLSH) */
static uint32_t sound_old(uint32_t s, uint32_t first)
{
    return sound_row(s, first, KITS_BEFORE_H);
}

static void sounds_from_row(uint32_t first, uint32_t kits)
{
    for (int t = 0; t < TRACKS; t++) {
        set.preset[t] = (uint8_t)sound_row(set.preset[t], first, kits);
    }
    if (set.live_sound < 0xF0u) {
        set.live_sound = (uint8_t)sound_row(set.live_sound, first, kits);
    }
}

static void sounds_from(uint32_t first)
{
    sounds_from_row(first, KITS_BEFORE_H);
}

/* the USER sounds' origins (factory sounds) of a format whose drum kits started at `first` */
static void origins_from_row(const uint8_t *old, uint32_t first, uint32_t kits)
{
    for (int u = 0; u < OLS_USER_SOUNDS; u++) {
        uint32_t f = old ? sound_row(old[u], first, kits) : 0xFFu;
        set.user_from[u] = f < OLS_SOUND_FIRST_USER ? (uint8_t)f : USER_FROM_NONE;
    }
}

static void origins_from(const uint8_t *old, uint32_t first)
{
    origins_from_row(old, first, KITS_BEFORE_H);
}
static void sounds_v7(void) { sounds_from(OLD_VA_SOUNDS); }

/* the hidden sounds of an older format whose drum kits and USER sounds started at `first`: they move up with them */
static void hidden_from_row(const uint8_t *old, uint32_t old_bytes, uint32_t first, uint32_t kits)
{
    ols_zero(set.hidden, sizeof set.hidden);
    for (uint32_t s = 0; s < 8u * old_bytes; s++) {
        uint32_t now = sound_row(s, first, kits);
        if (((old[s >> 3] >> (s & 7u)) & 1u) && now < OLS_SOUND_TOTAL) {
            set.hidden[now >> 3] = (uint8_t)(set.hidden[now >> 3] | (1u << (now & 7u)));
        }
    }
}

static void hidden_from(const uint8_t *old, uint32_t old_bytes, uint32_t first)
{
    hidden_from_row(old, old_bytes, first, KITS_BEFORE_H);
}

static uint8_t origins_migrated;                /* a migration set the USER sounds' origins itself */

/* OLSH (dev-sons): the last format with the sounds numbered in a row (74 synth sounds, the 7 drum kits from 74, USER
 * from 81); the same fields, `hidden` 12 bytes; every sound to its fixed number (bank.h), for good */
static int settings_migrate_vh(void)
{
    static settings_vh_t old;
    ols_zero(&old, sizeof old);
    int size = plat_store_load(OBJ_SETTINGS, &old, sizeof old);
    if (size != (int)sizeof old || old.magic != SET_MAGIC_VH) {
        return 0;
    }
    ols_zero(&set, sizeof set);
    for (uint32_t i = 0; i < sizeof(settings_v9_t); i++) {  /* the same up to `hidden` */
        ((uint8_t *)&set)[i] = ((const uint8_t *)&old)[i];
    }
    hidden_from_row(old.hidden, sizeof old.hidden, VA_SOUNDS_VH, KITS_VH);
    for (uint32_t j = 0; j < PERC_KEYS; j++) {
        set.perc[j] = old.perc[j];
    }
    for (uint32_t b = 0; b < EQ_BANDS; b++) {
        set.eq[b] = old.eq[b];
    }
    for (int l = 0; l <= TRACKS; l++) {
        set.new_page[l] = old.new_page[l];
    }
    set.pad_kit = old.pad_kit < DR_KIT_COUNT ? old.pad_kit : PAD_KIT_DEFAULT;
    origins_from_row(old.user_from, VA_SOUNDS_VH, KITS_VH);
    set.no_help = old.no_help;
    set.quant = old.quant;
    set.clock = old.clock;
    set.magic = SET_MAGIC;
    sounds_from_row(VA_SOUNDS_VH, KITS_VH);
    origins_migrated = 1;
    return settings_valid((int)sizeof set);
}

/* OLSG (61 synth sounds, dev-tribal) and OLSF (60, the 0.1.x releases): the same fields, `hidden` 10 bytes, five kits */
static int settings_migrate_vfg(void)
{
    static settings_vfg_t old;
    ols_zero(&old, sizeof old);
    int size = plat_store_load(OBJ_SETTINGS, &old, sizeof old);
    if (size != (int)sizeof old || (old.magic != SET_MAGIC_VF && old.magic != SET_MAGIC_VG)) {
        return 0;
    }
    uint32_t first = old.magic == SET_MAGIC_VG ? VA_SOUNDS_VG : VA_SOUNDS_VF;
    ols_zero(&set, sizeof set);
    for (uint32_t i = 0; i < sizeof(settings_v9_t); i++) {  /* the same up to `hidden` */
        ((uint8_t *)&set)[i] = ((const uint8_t *)&old)[i];
    }
    hidden_from(old.hidden, sizeof old.hidden, first);
    for (uint32_t j = 0; j < PERC_KEYS; j++) {
        set.perc[j] = old.perc[j];
    }
    for (uint32_t b = 0; b < EQ_BANDS; b++) {
        set.eq[b] = old.eq[b];
    }
    for (int l = 0; l <= TRACKS; l++) {
        set.new_page[l] = old.new_page[l];
    }
    set.pad_kit = old.pad_kit < DR_KIT_COUNT ? old.pad_kit : 0u;
    origins_from(old.user_from, first);
    set.no_help = old.no_help;
    set.quant = old.quant;                      /* (dev-quant's QUANT; 0 before it: AUTO at 60 %) */
    set.clock = old.clock;                      /* (evo's MIDI clock; 0 before it) */
    set.magic = SET_MAGIC;
    sounds_from(first);
    origins_migrated = 1;
    return settings_valid((int)sizeof set);
}

/* OLSE: 60 sounds (RAVE SAX .. DROPS came after); OLSD: the same without the USER sounds' origins (unknown: they
 * show as "U3 -- NA --") */
static int settings_migrate_ve(void)
{
    static settings_ve_t old;
    ols_zero(&old, sizeof old);
    int size = plat_store_load(OBJ_SETTINGS, &old, sizeof old);
    int ve = size == (int)sizeof old && old.magic == SET_MAGIC_VE;
    if (!ve && !(size == (int)SETTINGS_VD_SIZE && old.magic == SET_MAGIC_VD)) {
        return 0;
    }
    ols_zero(&set, sizeof set);
    for (uint32_t i = 0; i < sizeof(settings_v9_t); i++) {  /* the same up to `hidden` */
        ((uint8_t *)&set)[i] = ((const uint8_t *)&old)[i];
    }
    hidden_from(old.hidden, sizeof old.hidden, VA_SOUNDS_VE);
    for (uint32_t j = 0; j < PERC_KEYS; j++) {
        set.perc[j] = old.perc[j];
    }
    for (uint32_t b = 0; b < EQ_BANDS; b++) {
        set.eq[b] = old.eq[b];
    }
    for (int l = 0; l <= TRACKS; l++) {
        set.new_page[l] = old.new_page[l];
    }
    set.pad_kit = old.pad_kit < DR_KIT_COUNT ? old.pad_kit : 0u;
    origins_from(ve ? old.user_from : 0, VA_SOUNDS_VE);
    set.magic = SET_MAGIC;
    sounds_from(VA_SOUNDS_VE);
    origins_migrated = 1;
    return settings_valid((int)sizeof set);
}

/* OLSC: 48 sounds (PLATE .. CLICK came after) */
static int settings_migrate_vc(void)
{
    static settings_vc_t old;
    int size = plat_store_load(OBJ_SETTINGS, &old, sizeof old);
    if (size != (int)sizeof old || old.magic != SET_MAGIC_VC) {
        return 0;
    }
    ols_zero(&set, sizeof set);
    for (uint32_t i = 0; i < sizeof(settings_v9_t); i++) {  /* the same up to `hidden` */
        ((uint8_t *)&set)[i] = ((const uint8_t *)&old)[i];
    }
    hidden_from(old.hidden, sizeof old.hidden, VA_SOUNDS_VC);
    for (uint32_t j = 0; j < PERC_KEYS; j++) {
        set.perc[j] = old.perc[j];
    }
    for (uint32_t b = 0; b < EQ_BANDS; b++) {
        set.eq[b] = old.eq[b];
    }
    for (int l = 0; l <= TRACKS; l++) {
        set.new_page[l] = old.new_page[l];
    }
    set.pad_kit = old.pad_kit < DR_KIT_COUNT ? old.pad_kit : 0u;
    set.magic = SET_MAGIC;
    sounds_from(VA_SOUNDS_VC);
    return settings_valid((int)sizeof set);
}

/* OLSB: 36 sounds (TALK .. SHAKER came after) */
static int settings_migrate_vb(void)
{
    static settings_vb_t old;
    int size = plat_store_load(OBJ_SETTINGS, &old, sizeof old);
    if (size != (int)sizeof old || old.magic != SET_MAGIC_VB) {
        return 0;
    }
    ols_zero(&set, sizeof set);
    for (uint32_t i = 0; i < sizeof(settings_v9_t); i++) {  /* the same up to `hidden` */
        ((uint8_t *)&set)[i] = ((const uint8_t *)&old)[i];
    }
    hidden_from(old.hidden, sizeof old.hidden, VA_SOUNDS_VB);
    for (uint32_t j = 0; j < PERC_KEYS; j++) {
        set.perc[j] = old.perc[j];
    }
    for (uint32_t b = 0; b < EQ_BANDS; b++) {
        set.eq[b] = old.eq[b];
    }
    for (int l = 0; l <= TRACKS; l++) {
        set.new_page[l] = old.new_page[l];
    }
    set.magic = SET_MAGIC;
    sounds_from(VA_SOUNDS_VB);
    return settings_valid((int)sizeof set);
}

/* OLSA: 31 sounds (THUNDER .. VINTAGE KEYS came after), its hidden sounds by those numbers too */
static int settings_migrate_va(void)
{
    static settings_va_t old;
    int size = plat_store_load(OBJ_SETTINGS, &old, sizeof old);
    if (size != (int)sizeof old || old.magic != SET_MAGIC_VA) {
        return 0;
    }
    ols_zero(&set, sizeof set);
    for (uint32_t i = 0; i < sizeof(settings_v9_t); i++) {  /* the same up to `hidden` */
        ((uint8_t *)&set)[i] = ((const uint8_t *)&old)[i];
    }
    hidden_from(old.hidden, sizeof old.hidden, VA_SOUNDS_VA);
    set.magic = SET_MAGIC;
    settings_fill_new();
    sounds_from(VA_SOUNDS_VA);
    return settings_valid((int)sizeof set);
}

/* OLS8: 24 synth sounds (STAB and POLY came after); its padding byte is now the wheel's mode */
/* OLS9: the same without `hidden` */
static int settings_migrate_v9(void)
{
    ols_zero(&set, sizeof set);
    int size = plat_store_load(OBJ_SETTINGS, &set, sizeof(settings_v9_t));
    if (size != (int)sizeof(settings_v9_t) || set.magic != SET_MAGIC_V9) {
        return 0;
    }
    set.magic = SET_MAGIC;
    settings_fill_new();
    sounds_from(VA_SOUNDS_VA);
    return settings_valid((int)sizeof set);
}

static int settings_migrate_v8(void)
{
    ols_zero(&set, sizeof set);
    int size = plat_store_load(OBJ_SETTINGS, &set, sizeof(settings_v9_t));
    if (size != (int)sizeof(settings_v9_t) || set.magic != SET_MAGIC_V8) {
        return 0;
    }
    set.magic = SET_MAGIC;
    set.wheel_pan = 0;
    settings_fill_new();
    sounds_from(24u);
    return settings_valid((int)sizeof set);
}

/* OLS7: the same settings */
static int settings_migrate_v7(void)
{
    ols_zero(&set, sizeof set);
    int size = plat_store_load(OBJ_SETTINGS, &set, sizeof(settings_v9_t));
    if (size != (int)sizeof(settings_v9_t) || set.magic != SET_MAGIC_V7) {
        return 0;
    }
    set.magic = SET_MAGIC;
    set.wheel_pan = 0;
    settings_fill_new();
    sounds_v7();
    return settings_valid((int)sizeof set);
}

/* OLS5 numbered the synth sounds INIT BASS PAD LEAD ACID STRINGS BRASS PLUCK ORGAN SUB SWEEP WIND HOLD WHALE
 * SCREECH GRUNGE DRONE: where each is now */
static uint8_t sound_v5(uint8_t sound)
{
    static const uint8_t NOW[OLD_VA_SOUNDS] = {
        VA_PRESET_INIT, VA_PRESET_BASS, VA_PRESET_PAD, VA_PRESET_LEAD, VA_PRESET_ACID, VA_PRESET_STRINGS,
        VA_PRESET_BRASS, VA_PRESET_PLUCK, VA_PRESET_ORGAN, VA_PRESET_SUB, VA_PRESET_SWEEP, VA_PRESET_WIND,
        VA_PRESET_HOLD, VA_PRESET_WHALE, VA_PRESET_SCREECH, VA_PRESET_GRUNGE, VA_PRESET_DRONE,
    };
    return sound < OLD_VA_SOUNDS ? NOW[sound] : sound;
}

/* OLS4 had no DRUMS 909 (now right after DRUMS 808): its sounds past DRUMS 808 move one up */
static uint8_t sound_v4(uint8_t sound)
{
    return sound_v5((uint8_t)(sound > OLD_VA_SOUNDS ? sound + 1u : sound));
}

/* OLS6: the same, the drum keys and the keys on screen at their defaults */
static int settings_migrate_v6(void)
{
    int size = plat_store_load(OBJ_SETTINGS, &set, sizeof(settings_v6_t));
    if (size != (int)sizeof(settings_v6_t) || set.magic != SET_MAGIC_V6) {
        return 0;
    }
    set.magic = SET_MAGIC;
    conf_defaults();
    sounds_v7();
    return settings_valid((int)sizeof set);
}

static int settings_migrate_v5(void)
{
    int size = plat_store_load(OBJ_SETTINGS, &set, sizeof(settings_v6_t));
    if (size != (int)sizeof(settings_v6_t) || set.magic != SET_MAGIC_V5) {
        return 0;
    }
    set.magic = SET_MAGIC;
    conf_defaults();
    for (int t = 0; t < TRACKS; t++) {
        set.preset[t] = sound_v5(set.preset[t]);
    }
    set.live_sound = sound_v5(set.live_sound);
    sounds_v7();
    return settings_valid((int)sizeof set);
}

static int settings_migrate_v4(void)
{
    int size = plat_store_load(OBJ_SETTINGS, &set, sizeof(settings_v6_t));
    if (size != (int)sizeof(settings_v6_t) || set.magic != SET_MAGIC_V4) {
        return 0;
    }
    set.magic = SET_MAGIC;
    conf_defaults();
    for (int t = 0; t < TRACKS; t++) {
        set.preset[t] = sound_v4(set.preset[t]);
    }
    set.live_sound = sound_v4(set.live_sound);
    sounds_v7();
    return settings_valid((int)sizeof set);
}

static void octave_all(int8_t octave)
{
    for (int l = 0; l <= TRACKS; l++) {
        set.octave[l] = (int8_t)(octave >= -3 && octave <= 3 ? octave : 0);
    }
}

/* OLS3: the same with one octave: every line gets it */
static int settings_migrate_v3(void)
{
    static settings_v3_t old;
    int size = plat_store_load(OBJ_SETTINGS, &old, sizeof old);
    if (size != (int)sizeof old || old.magic != SET_MAGIC_V3) {
        return 0;
    }
    settings_defaults();
    octave_all(old.octave);
    set.page = old.page;
    for (int t = 0; t < TRACKS; t++) {
        set.preset[t] = sound_v4(old.preset[t]);
    }
    set.controller = old.controller;
    set.midi_ch = old.midi_ch;
    set.live_sound = sound_v4(old.live_sound);
    set.arp_mode = old.arp_mode;
    sounds_v7();
    return settings_valid((int)sizeof set);
}

/* 0.0.3's settings: the same, A gets its default sound */
static int settings_migrate_v2(void)
{
    static settings_v2_t old;
    int size = plat_store_load(OBJ_SETTINGS, &old, sizeof old);
    if (size != (int)sizeof old || old.magic != SET_MAGIC_V2) {
        return 0;
    }
    settings_defaults();
    octave_all(old.octave);
    set.page = old.page;
    for (int t = 0; t < TRACKS; t++) {
        set.preset[t] = sound_v4(old.preset[t]);
    }
    set.controller = old.controller;
    set.midi_ch = old.midi_ch;
    sounds_v7();
    return settings_valid((int)sizeof set);
}

/* 0.1 kept one sound: it becomes track 1's sound, so an update keeps it. */
static int settings_migrate_v1(void)
{
    static settings_v1_t old;
    int size = plat_store_load(OBJ_SETTINGS, &old, sizeof old);
    if (size != (int)sizeof old || old.magic != SET_MAGIC_V1 || old.preset >= VA_PRESET_COUNT) {
        return 0;
    }
    settings_defaults();
    octave_all(old.octave);
    set.preset[0] = sound_v5(old.preset);
    for (uint32_t i = 0; i < 40u; i++) {               /* 0.1 had 40 parameters */
        engine_va_set_param(&va[0], (uint16_t)i, old.p[i]);
    }
    engine_va_snap(&va[0]);
    return 1;
}

/* ------------------------------------------------------------ project */

/* At boot (audio not running): reads the set into project_buf. It is applied by the audio side
 * once the UI is up (load_pending_project), unless HOME is held (safe start). */
static int project_load(void)
{
    int a = plat_store_load(OBJ_PROJECT_A, project_buf, PLAT_STORE_MAX);
    if (a < 3) {
        return 0;
    }
    uint32_t total = (uint32_t)project_buf[0] | (uint32_t)project_buf[1] << 8;
    if (total > OLS_PROJECT_MAX) {
        return 0;
    }
    if (total > CHUNK_A_DATA) {
        int b = plat_store_load(OBJ_PROJECT_B, project_buf + PLAT_STORE_MAX, PROJECT_ROOM - CHUNK_A_DATA);
        if (b != (int)(total - CHUNK_A_DATA)) {
            return 0;
        }
    } else if ((uint32_t)a != total + 2u) {
        return 0;
    }
    /* the project starts 2 bytes in: everything after the size word is contiguous */
    project_size = total;
    project_pending = 2;                        /* 2: read, waiting for the UI's go (or HOME: safe start) */
    return 1;
}

/* The user sounds of an older firmware: 0.3 kept 48 parameters per sound, 0.4 61 (the modulation matrix), 0.5 62
 * (DIST's mode), 0.6 66 (MOVE). An update keeps the sounds: the count read from the size, the new parameters at
 * INIT's values (the matrix amounts at their middle: none; MOVE's mix 0: off). */
static int user_sounds_migrate(int size)
{
    if (size <= 0 || size % OLS_USER_SOUNDS != 0) {
        return 0;
    }
    uint32_t each = (uint32_t)size / OLS_USER_SOUNDS, params = (each - 2u) / 2u;
    if (each < 2u + 2u * 48u || params >= OLS_MAX_PARAMS || each != 2u + 2u * params) {
        return 0;
    }
    uint8_t *old = project_buf;                 /* (free at boot) */
    if (plat_store_load(OBJ_USER_SOUNDS, old, (uint32_t)size) != size) {
        return 0;
    }
    ols_zero(user_sounds, sizeof user_sounds);
    for (int u = 0; u < OLS_USER_SOUNDS; u++) {
        const uint8_t *o = old + (uint32_t)u * each;
        user_sounds[u].valid = o[0];
        user_sounds[u].kind = o[1];
        for (uint32_t id = 0; id < OLS_MAX_PARAMS; id++) {
            float init = user_sounds[u].kind == OLS_KIND_VA ? engine_va_init_value((uint16_t)id) : 0.0f;
            user_sounds[u].v[id] = id < params ? (uint16_t)(o[2u + 2u * id] | (o[3u + 2u * id] << 8))
                                               : (uint16_t)(init * 65535.0f + 0.5f);
        }
    }
    return 1;
}

static int user_sounds_load(void)              /* 1: as stored */
{
    int size = plat_store_load(OBJ_USER_SOUNDS, user_sounds, sizeof user_sounds);
    if (size != (int)sizeof user_sounds && !user_sounds_migrate(size)) {
        ols_zero(user_sounds, sizeof user_sounds);
    }
    for (int u = 0; u < OLS_USER_SOUNDS; u++) {
        if (user_sounds[u].valid > 1u || user_sounds[u].kind >= OLS_KIND_COUNT) {
            user_sounds[u].valid = 0;           /* damaged: forget that one */
            size = 0;
        }
    }
    return size == (int)sizeof user_sounds;
}

/* From the main loop while audio runs: the audio side may change the set
 * during the copy, so the copy is taken again until it is a quiet one. */
static uint32_t project_serialise(void)
{
    for (int attempt = 0; attempt < 4; attempt++) {
        uint32_t before = live.changes;
        uint32_t size = ols_project_save(&live, project_buf + 2, PROJECT_ROOM);   /* (a set this full: its last
                                                 * motion lanes left out, see project.c) */
        if (size > 0u && live.changes == before) {
            return size;
        }
    }
    return 0;
}

/* ------------------------------------------------------------ boot and SAVE */

/* what each object held when last read or written (FNV-1a): SAVE writes only what changed */
enum { STORED_SETTINGS, STORED_PROJECT, STORED_USER, STORED_COUNT };
static uint32_t stored_hash[STORED_COUNT];

static uint32_t bytes_hash(const void *p, uint32_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < n; i++) {
        h = (h ^ b[i]) * 16777619u;
    }
    return h;
}

/* At boot, before audio starts. */
/* OLSI (0.3.0): the same up to `theme`, then the MIDI pads (their defaults: zeros) */
static int settings_migrate_vi(void)
{
    const uint32_t old = ((uint32_t)offsetof(settings_t, pad_ch) + 3u) & ~3u;   /* (its size: padded to 4) */
    ols_zero(&set, sizeof set);
    int size = plat_store_load(OBJ_SETTINGS, &set, old);
    if (size != (int)old || set.magic != SET_MAGIC_VI) {
        return 0;
    }
    ols_zero(set.pad_ch, sizeof set - offsetof(settings_t, pad_ch));   /* (its padding bytes: not pads) */
    set.magic = SET_MAGIC;
    origins_migrated = 1;                       /* (the USER sounds' origins came with it) */
    return settings_valid((int)sizeof set);
}

/* OLSJ: the same fields up to the pads; the output's settings (LIMITER, SPEAKER BASS) at their defaults */
static int settings_migrate_vj(void)
{
    const uint32_t old = (uint32_t)offsetof(settings_t, out);   /* (a multiple of 4: no padding) */
    ols_zero(&set, sizeof set);
    int size = plat_store_load(OBJ_SETTINGS, &set, old);
    if (size != (int)old || set.magic != SET_MAGIC_VJ) {
        return 0;
    }
    set.magic = SET_MAGIC;
    origins_migrated = 1;                       /* (the USER sounds' origins came with it) */
    return settings_valid((int)sizeof set);
}

static void settings_load(void)
{
    int size = plat_store_load(OBJ_SETTINGS, &set, sizeof set);
    int as_stored = settings_valid(size);       /* (migrated or new: the next SAVE writes them) */
    if (!as_stored && !settings_migrate_vj() && !settings_migrate_vi() && !settings_migrate_vh() && !settings_migrate_vfg() && !settings_migrate_ve() && !settings_migrate_vc() && !settings_migrate_vb() && !settings_migrate_va() && !settings_migrate_v9() && !settings_migrate_v8() && !settings_migrate_v7() && !settings_migrate_v6() && !settings_migrate_v5() && !settings_migrate_v4()
        && !settings_migrate_v3() && !settings_migrate_v2() && !settings_migrate_v1()) {
        settings_defaults();
    }
    if (!as_stored && !origins_migrated) {
        for (int u = 0; u < OLS_USER_SOUNDS; u++) {
            set.user_from[u] = USER_FROM_NONE;  /* (an older format, or the defaults: not known) */
        }
    }
    if (set.theme != OLS_PROFILE_ID) {
        theme_start();                          /* another theme's settings: this one's sounds and limits */
        as_stored = 0;                          /* (the next SAVE writes them) */
    }
    int user_as_stored = user_sounds_load();
    map_load();
    project_load();
    saved_changes = live.changes;
    stored_hash[STORED_SETTINGS] = bytes_hash(&set, sizeof set) ^ (as_stored ? 0u : 1u);
    stored_hash[STORED_USER] = bytes_hash(user_sounds, sizeof user_sounds)
                               ^ (user_as_stored ? 0u : 1u);
}

/* A setting made to last (the drum keys, the keys on screen): kept at once, without SAVE */
/* SAVE: the settings and the whole live set as it is heard (MIDI changes included). */
/* A target whose flash writes each pause the audio (the SMK-37) wraps the whole SAVE in one pause: one short clean
 * silence instead of a choppy one */
#ifndef APP_SAVE_BEGIN
#define APP_SAVE_BEGIN()
#define APP_SAVE_END()
#endif

/* A setting made to last (HELP AT START, the drum keys...): written at once, the audio paused around it as SAVE does;
 * a write refused (the flash busy) is tried again a little later, up to KEEP_TRIES times (keep_tick, every frame) */
#define KEEP_TRIES 8u
#define KEEP_RETRY_MS 300u
static uint8_t keep_left;
static uint32_t keep_at;

static int keep_now(void)
{
    APP_SAVE_BEGIN();
    int r = plat_store_save(OBJ_SETTINGS, &set, sizeof set);
    APP_SAVE_END();
    if (r == 0) {
        stored_hash[STORED_SETTINGS] = bytes_hash(&set, sizeof set);
    }
    return r == 0;
}

static void settings_keep(void)
{
    keep_left = keep_now() ? 0u : KEEP_TRIES;
    keep_at = plat_ms();
}

static void keep_tick(void)
{
    if (keep_left && plat_ms() - keep_at >= KEEP_RETRY_MS) {
        keep_left = keep_now() ? 0u : (uint8_t)(keep_left - 1u);
        keep_at = plat_ms();
    }
}

/* SAVE in steps, a fifth of a second apart (about a second in all): the settings, the live set (one or two objects),
 * the USER sounds, the map; each only if it changed. A flash write holds the CPU (and, on some targets, the audio)
 * a moment: one at a time, the sound and the screen go on between them. */
#define SAVE_STEP_MS 200u
static struct {
    uint8_t step, ok;                           /* step 0: not saving */
    uint8_t quiet;                              /* the automatic save (autosave_tick): nothing said unless it fails */
    uint32_t at, changes, size;
} saving;

static int store_if_changed(uint32_t obj, const void *p, uint32_t n, uint32_t *hash)
{
    uint32_t h = bytes_hash(p, n);
    if (hash && h == *hash) {
        return 1;                               /* the same as in the flash: nothing to write */
    }
    APP_SAVE_BEGIN();
    int ok = plat_store_save(obj, p, n) == 0;
    APP_SAVE_END();
    if (ok && hash) {
        *hash = h;
    }
    return ok;
}

static void settings_save_start(void)
{
    if (saving.step) {
        return;                                 /* (one at a time) */
    }
    saving.step = 1;
    saving.ok = 1;
    saving.quiet = 0;
#ifdef APP_SAVE_ONE_GO
    out_hold = 1;                               /* the sound fades out first (one frame or so), the writes come */
    saving.at = plat_ms() - SAVE_STEP_MS + 40u; /* after it, all in one go: one clean short silence, then it */
#else                                           /* fades back in */
    saving.at = plat_ms() - SAVE_STEP_MS;      /* the first step at once */
#endif
}

static int settings_saving(void) { return saving.step != 0; }

/* The live set kept by itself, as SAVE ALL does: the transport stopped, something changed, no hand on the keyboard
 * for AUTOSAVE_IDLE_MS (a flash write pauses the sound a moment on some targets: never while playing). At most every
 * AUTOSAVE_GAP_MS (a MIDI controller sending all the time: a write now and then, not each second). Power can go any
 * time: what was made stopped is there at the next start; what was made since the last stop is not. Not after a
 * SAFE START (the set left in the flash: SAVE ALL replaces it). */
#define AUTOSAVE_IDLE_MS 3000u
#define AUTOSAVE_GAP_MS 15000u
static uint8_t autosave_off;
static uint8_t autosave_fails;                  /* automatic saves failed in a row: each waits twice as long (up to 4 min) */
static uint32_t autosave_hands, autosave_last, autosave_seen;

static void autosave_tick(uint32_t now, int touched)
{
    uint32_t seen = live.changes ^ bytes_hash(&set, sizeof set);   /* (a fader, a MIDI controller: the set moving) */
    if (touched || ui.keys || ui.buttons || live.clock.running || live.recording || ui.cap_armed
        || seen != autosave_seen) {
        autosave_hands = now;
        autosave_seen = seen;
        return;
    }
    if (autosave_off || saving.step || project_pending || ui.splash_until || ui.help
        || (!set_dirty && live.changes == saved_changes)
        || now - autosave_hands < AUTOSAVE_IDLE_MS
        || now - autosave_last < (AUTOSAVE_GAP_MS << (autosave_fails < 4u ? autosave_fails : 4u))) {
        return;
    }
    autosave_last = now;
    settings_save_start();
    saving.quiet = 1;
}

/* from app_frame: the next step when its time comes; 1 when the save just ended (saving.ok: how) */
static int settings_save_step(void);
static int settings_save_tick(void)
{
    if (!saving.step || plat_ms() - saving.at < SAVE_STEP_MS) {
        return 0;
    }
#ifdef APP_SAVE_ONE_GO                          /* (a target whose flash writes stop the sound anyway: the SMK-37) */
    int done = 0;
    APP_SAVE_BEGIN();
    while (!done) {
        done = settings_save_step();
    }
    APP_SAVE_END();
    out_hold = 0;
    return 1;
#else
    return settings_save_step();
#endif
}

/* one step of SAVE: 1 when it is over */
static int settings_save_step(void)
{
    saving.at = plat_ms();
    switch (saving.step) {
    case 1:
        saving.ok &= (uint8_t)store_if_changed(OBJ_SETTINGS, &set, sizeof set, &stored_hash[STORED_SETTINGS]);
        set_dirty = 0;
        break;
    case 2:                                     /* the live set: copied now, as it is heard */
        saving.changes = live.changes;
        saving.size = project_serialise();
        if (saving.size == 0u) {
            saving.ok = 0;
            break;
        }
        project_buf[0] = (uint8_t)saving.size;
        project_buf[1] = (uint8_t)(saving.size >> 8);
        if (bytes_hash(project_buf, saving.size + 2u) == stored_hash[STORED_PROJECT]) {
            saving.size = 0;                    /* unchanged: nothing to write */
            break;
        }
        saving.ok &= (uint8_t)store_if_changed(OBJ_PROJECT_A, project_buf,
                                               (saving.size < CHUNK_A_DATA ? saving.size : CHUNK_A_DATA) + 2u, 0);
        break;
    case 3:
        if (saving.size > CHUNK_A_DATA) {       /* chunk B: the rest, right after chunk A in the buffer */
            saving.ok &= (uint8_t)store_if_changed(OBJ_PROJECT_B, project_buf + PLAT_STORE_MAX,
                                                   saving.size - CHUNK_A_DATA, 0);
        }
        if (saving.size && saving.ok) {
            stored_hash[STORED_PROJECT] = bytes_hash(project_buf, saving.size + 2u);
        }
        break;
    case 4:
        saving.ok &= (uint8_t)store_if_changed(OBJ_USER_SOUNDS, user_sounds, sizeof user_sounds,
                                               &stored_hash[STORED_USER]);
        break;
    default:
        saving.ok &= (uint8_t)map_save();
        saving.step = 0;
        if (saving.ok) {
            saved_changes = saving.changes;
            autosave_fails = 0;
        } else {
            set_dirty = 1;
            if (saving.quiet && autosave_fails < 255u) {
                autosave_fails++;               /* (a flash that keeps refusing: "SAVE FAILED" not every 15 s) */
            }
        }
        return 1;
    }
    saving.step++;
    return 0;
}
