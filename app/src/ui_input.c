/*
 * OpenVALive - FM-1 app: keys, buttons and encoders (main loop).
 *
 *   keys             notes on the selected track (velocity), also out over USB-MIDI
 *   SELECT (turn)    track 1..4                ALGO (turn)    tempo
 *   PRESET (turn)    sound of the track (12 synths, 3 drum kits)    K1..K4   the knob page
 *   SELECT past 4    A: the live line (keys play A's own sound, live; gestures act on every track)
 *   FX               next knob page (on release): SOUND (the track's 4 macros) / MACRO (ENERGY SPACE TENSION DENSITY,
 *                    on every track) / LIVE (MORPH SWING PUMP LEVEL) / SETUP (MIDI IN, XFADE, -, BARS) / USER
 *   GLO + PLAY       scene chain on / off (the stored scenes in turn)   GLO + ALGO   bars per scene 4 / 8 / 16
 *   GLO + SEL        MAP CONTROL: the pages, what the knobs of MACRO LIVE EQ USER control
 *   ARP + SEL        SOUND EDIT: every parameter of the track's sound, the modulation matrix (src/sound_edit.c)
 *   ARP tapped (A)   A's arpeggio: OFF, UP, DOWN, UP/DOWN, RANDOM
 *   PLAY             play / stop               REC            record into the track; at STOP: STEP REC (step_rec.c)
 *   EDIT tapped      CAPTURE: what you just played becomes the loop (on release)
 *   REC held + keys PUNCH (playing): records over the track, replacing what the playhead passes; REC let go stops
 *   ENV / LFO        UNDO / REDO of the selected track (lit when there is one; none on A)   SAVE   save (on release)
 *   SAVE + white key 1..8   keep the track's sound as USER 1..8 (then on PRESET, after the factory sounds)
 *   SEL + PLAY       tap tempo                 SEL + REC      metronome on / off (also HOME + white key 4)
 *   SEL pressed      takes a sound waiting (PRESET on a track whose loop plays: red in the header, +SEL)
 *   SEL + SELECT     points at a line (violet); SEL let go selects it (from A, SEL lit: A swaps with that track)
 *   HOME held while switching on: safe start (the saved set is not loaded); HOME + white key 1 / 2 / 3: PANIC /
 *                    RESTART / STOP, 8 / 9 / 10 (from F4): SOUNDS / LOOP EDIT / OPTIONS (valid on release)
 *   OCT- / OCT+      octave of the line; a loop running: twice as long / half as long   HOME   panic
 *
 * Hold a layer button and play the white keys (the 16 white keys, F3 to G5). On a track, ARP / SEQ / GLO + key only
 * names the gesture ("LET GO .."): the button let go first takes it (mint), the key first gives it up (orange).
 *   ARP  creative    MUTATE HUMANIZE FILL SIMPLIFY TRANSP- TRANSP+ EXPAND CONTRACT CHANCE RATCHET OCT- OCT+
 *                    (the harder you hit, the stronger)
 *   GLO  scenes      keys 1-8 recall scene 1-8 (playing: on the next bar, cut or cross-fade: SETUP page),
 *                    keys 9-16 store scene 1-8
 *   SEQ  perform     LOOP 1 BAR 1/2 1/4 1/8 1/16 (1/32), SLICER, DELAY THROW (the time effects), FILTER SHUT, FILTER
 *                    OPEN, DRIVE, CRUSH,
 *                    BREAK (drums out), SOLO, DRUMS ONLY, ALL OUT, ALL FX OFF. Taken: on, latched (again: off);
 *                    on A: hold the key = while held, tap = latched. SEQ tapped: the loop lets go (A: every loop).
 *                    Tracks taken out come back on the next bar, on the one.
 *   SEL  tracks      MUTE 1 2 3 4, MUTE OTHERS (the selected track alone; again: the mutes back) (at once), A VOL
 *                    (the levels brought together over the longest loop), then valid on release (SEL let go first):
 *                    ROTATE < >, REVERSE, (free), EUCLID 3..8 hits; black keys: 1st MUTE ALL 4 (A plays on), 3rd LOOP
 *                    EDIT (at once), 4th CLEAR TRACK (A: every track; valid on release)
 *   FX   pages       keys 1-8 go to SOUND MOOD LIVE SETUP USER DIST EQ (DRUM EQ on drums) MOVE at once; black keys, valid
 *                    on release: 1st the wheel BEND / PAN (SMK-37), 3rd FX RESET (the line as made)
 *   HOME             1-3 PANIC RESTART STOP, 7 OPTIONS, 8 SOUNDS, 4th black LOOP EDIT, then the quick settings on
 *                    the right: CLOCK IN, CLOCK OUT, FULL MIDI, DRUMS ORIGINAL, DRUMS GM (all valid on release)
 *
 * Hold SEL and turn PRESET: MIDI IN channel (ALL, 1..16, CLOCK only: follow a drum machine
 * without playing its notes). Key pressure (aftertouch) opens the filter and deepens the vibrato.
 *
 * CONTROLLER mode ("local off"): the keys and knobs only send MIDI (channel =
 * track number, knobs = CC 74 71 75 94); the loops keep playing inside.
 */

#define FIRST_KEY_NOTE 53           /* key 0 is F3 */
#define ENCODER_STEP (1.0f / 64.0f) /* one detent = 1/64 of the range (what is left on it: MOTION's lane) */
#define STEP_COARSE 0.05f           /* one detent = 5 %: the big 0..100 % controls (DRIVE, ENV, FX, MOOD...) */
#define STEP_FINE 0.02f             /* 2 %: the levels, CUTOFF and RESO (a filter sweep stays smooth) */

/* a knob's new value: `turn` steps of `step`, on the marks of `step` (a value between two marks goes to the next one
 * first, so the screen shows round numbers), kept in 0..hi */
static float knob_step(float v, int32_t turn, float step, float hi)
{
    float x = (v + (float)turn * step) / step;
    int32_t n = x > 0.0f ? (int32_t)(x + 0.5f) : 0;
    return fm_clampf((float)n * step, 0.0f, hi);
}

/* the step of an engine parameter on the knobs: CUTOFF, RESO and the levels fine, the rest coarse */
static float param_step(uint16_t id, const ols_engine_api_t *api)
{
    if (api == &ENGINE_VA_API) {
        return id == VA_P_CUTOFF || id == VA_P_RESO || id == VA_P_VOLUME ? STEP_FINE : STEP_COARSE;
    }
    return id == DR_P_CUTOFF || id == DR_P_LEVEL_KICK || id == DR_P_LEVEL_HAT ? STEP_FINE : STEP_COARSE;
}

/* a level (0..1.5, shown as % of the top) by 2 % of what is shown */
#define LEVEL_TOP 1.5f
static float level_step(float v, int32_t turn)
{
    return knob_step(v, turn, STEP_FINE * LEVEL_TOP, LEVEL_TOP);
}
#define WHITE_KEYS 16
#define SEL_AVOL 16                             /* SEL + A VOL armed (valid on release): its role's w */
#define SAVE_ALL 16                             /* SAVE + the 6th black key (SAVE ALL) armed: its role's w */
/* HOME + white key, HOME let go first: the set-up screens, from the 2nd F (white key 8: F4 on the FM-1), clear of the
 * right hand on the buttons */
#define HOME_OPTIONS 6                          /* OPTIONS (7th white key: E4 on the FM-1), SOUNDS (8th: F4), and LOOP EDIT */
#define HOME_SOUNDS 7                           /* on the 4th black key (C#4 on the FM-1): its role's w HOME_LOOP_EDIT */
#define HOME_LOOP_EDIT 20
#define HOME_SETUP_KEYS (white_mask(HOME_OPTIONS, HOME_SOUNDS + 1) | (1u << BLACK_KEY[3]))

/* the white keys of the FM-1 (F3 .. G5), as key numbers */
static const uint8_t WHITE_KEY[WHITE_KEYS] = { 0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26 };
/* its black keys, the top row from the left (F#3 G#3 A#3 C#4 ...): a target maps its own on these */
#define BLACK_KEYS 11
static const uint8_t BLACK_KEY[BLACK_KEYS] = { 1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25 };
#define KEY_MUTE_ALL 1u                         /* SEL + the first black key (F#3): every track out / back */
#define KEY_SAVE_ALL 13u                        /* SAVE + the sixth black key (between LOAD 8 and SAVE 1): SAVE ALL */
#define KEY_AVOL 9u                             /* SEL + the 6th white key (D4): A VOL, the levels brought together */
#define KEY_SEL_CLEAR 8u                        /* SEL + the 4th black key (C#4): CLEAR (its role's w: 5) */
#define KEY_SEL_UNMUTE 3u                       /* SEL + the 2nd black key (G#3): UNMUTE ON BAR / LOOP, at once */
#define KEY_SEL_LEDIT 5u                        /* SEL + the 3rd black key (A#3): LOOP EDIT, at once (as HOME + C#4) */
#define FX_PAGE_KEYS 8                          /* FX + white keys 1-8: the knob pages at once */
#define FX_RESET 0                              /* FX + the 3rd black key: FX RESET (its role's w), the 1st: the wheel */
#define FX_WHEEL 13
/* HOME + the five white keys on the right: the quick settings (valid on release) */
#define HOME_METRO 3                            /* HOME + white key 4: the metronome on / off (valid on release) */
#define HOME_CLOCK_IN 11
#define HOME_CLOCK_OUT 12
#define HOME_FULL_MIDI 13
#define HOME_DRUMS_ORIGINAL 14                  /* the drum keys: ORIGINAL / GM */
#define HOME_DRUMS_GM 15
#define HOME_FADE_IN 4                          /* HOME + white keys 5 / 6: FADE IN / FADE OUT (8 bars, then STOP) */
#define HOME_FADE_OUT 5
#define HOME_RISER4 8                           /* HOME + white keys 9 / 10: a RISER of 4 / 8 bars (noise up to the "1") */
#define HOME_RISER8 9
#define HOME_SHOW_KEYS (white_mask(HOME_FADE_IN, HOME_FADE_OUT + 1) | white_mask(HOME_RISER4, HOME_RISER8 + 1))

/* the Creative Engine on the white keys (ARP held): operation and argument */
static const struct {
    uint8_t op;
    int8_t arg;
    const char *name;
} CREATIVE_KEY[WHITE_KEYS] = {
    { CREATIVE_MUTATE, 0, "MUTATE" },       { CREATIVE_HUMANIZE, 0, "HUMANIZE" },
    { CREATIVE_FILL, 0, "FILL" },           { CREATIVE_SIMPLIFY, 0, "SIMPLIFY" },
    { CREATIVE_TRANSPOSE, -1, "TRANSP -1" }, { CREATIVE_TRANSPOSE, 1, "TRANSP +1" },
    { CREATIVE_EXPAND, 0, "EXPAND" },       { CREATIVE_CONTRACT, 0, "CONTRACT" },
    { CREATIVE_CHANCE, 0, "CHANCE" },       { CREATIVE_RATCHET, 0, "RATCHET" },
    { CREATIVE_TRANSPOSE, -12, "OCTAVE -" }, { CREATIVE_TRANSPOSE, 12, "OCTAVE +" },
    /* the edits on SEL (white keys 7-9), not on ARP's keys */
    { CREATIVE_ROTATE, -1, "ROTATE <" },    { CREATIVE_ROTATE, 1, "ROTATE >" },
    { CREATIVE_REVERSE, 0, "REVERSE" },     { CREATIVE_COUNT, 0, "" },
};
#define ARP_KEYS 12                             /* ARP's white keys 1-12; ROTATE < > and REVERSE (12-14): SEL's 7-9 */
#define SEL_EDIT_FIRST 6                        /* SEL + white key 7 / 8 / 9: ROTATE <, ROTATE >, REVERSE */
#define SEL_EDIT_CREATIVE 12
#define SEL_EUCLID_FIRST 10                     /* SEL + white keys 11-16: EUCLID 3..8 */

/* The perform effects (FX held + white key). */
enum { FX_LOOP, FX_ROLE, FX_MUTE, FX_ALL_OFF, FX_SLICE };
enum { MUTE_DRUMS, MUTE_SOLO, MUTE_SYNTHS, MUTE_ALL };

static const struct {
    uint8_t type;
    uint16_t arg;           /* loop: ticks; role: OLS_ROLE_*; mute: MUTE_* */
    float value;            /* role: the value held */
    const char *name;
} PERFORM_KEY[FX_ALL] = {
    { FX_LOOP, 384, 0.0f, "LOOP 1 BAR" },
    { FX_LOOP, 192, 0.0f, "LOOP 1/2" },
    { FX_LOOP, 96, 0.0f, "LOOP 1/4" },
    { FX_LOOP, 48, 0.0f, "LOOP 1/8" },
    { FX_LOOP, 24, 0.0f, "LOOP 1/16" },
    { FX_SLICE, 24, 0.0f, "SLICER" },         /* the selected track cut in 1/16s, OCT- / OCT+ longer / shorter (A
                                                 * selected: the whole mix) */
    { FX_ROLE, OLS_ROLE_DELAY_MIX, 0.9f, "DELAY THROW" },   /* (with the loops and the slicer: the time effects) */
    { FX_ROLE, OLS_ROLE_CUTOFF, 0.04f, "FILTER SHUT" },
    { FX_ROLE, OLS_ROLE_CUTOFF, 1.0f, "FILTER OPEN" },
    { FX_ROLE, OLS_ROLE_DRIVE, 1.0f, "DRIVE" },
    { FX_ROLE, OLS_ROLE_CRUSH, 0.7f, "CRUSH" },
    { FX_MUTE, MUTE_DRUMS, 0.0f, "BREAK" },
    { FX_MUTE, MUTE_SOLO, 0.0f, "SOLO" },
    { FX_MUTE, MUTE_SYNTHS, 0.0f, "DRUMS ONLY" },
    { FX_MUTE, MUTE_ALL, 0.0f, "ALL OUT" },
    { FX_ALL_OFF, 0, 0.0f, "ALL FX OFF" },
    { FX_LOOP, 12, 0.0f, "LOOP 1/32" },         /* no key: OCT+ from LOOP 1/16 (OCT- back) */
};
#define LOOP_1_32 16
/* the loops, from the longest: OCT- / OCT+ step along them while one runs */
static const uint8_t LOOP_ORDER[] = { 0, 1, 2, 3, 4, LOOP_1_32 };

static int loop_step(int w, int dir)            /* the loop dir steps from w, -1 none */
{
    for (int i = 0; i < (int)sizeof LOOP_ORDER; i++) {
        if (LOOP_ORDER[i] == w) {
            int j = i + dir;
            return j >= 0 && j < (int)sizeof LOOP_ORDER ? (int)LOOP_ORDER[j] : -1;
        }
    }
    return -1;
}

/* UI mirrors of Live Core settings (the UI sends changes, the audio side applies them) */
static struct {
    uint8_t track;
    float bpm;
    uint8_t quantize, quant_force, clock_in, clock_out;   /* quantize: OLS_QUANT_*, the force 0..100 % */
    int8_t scene_prev, scene_last;               /* the two last recalled scenes: Morph goes between them */
} mirror = { 0, 120.0f, OLS_QUANT_AUTO, OLS_QUANT_FORCE, 0, 0, -1, -1 };

static const char *const QUANT_TEXT[3] = { "OFF", "1/16", "AUTO" };

/* QUANTIZE (OFF, 1/16, AUTO: the 16th, and rolls to the 32nd or the triplet) and its force (how far a take's notes go
 * to the grid): OPTION CONTROL's, kept with the settings, not changed while playing */
static void quant_send(void)
{
    set.quant = (uint8_t)(QUANT_SET | (set.quant & UNMUTE_LOOP_BIT) | (mirror.quantize & 3u)
                          | ((mirror.quant_force / 10u) << 2));
    send_live(LIVE_QUANTIZE, mirror.quantize, mirror.quant_force, 0.0f, 0);
}

static void select_line(int32_t to);           /* (encoders, below) */

static int white_index(uint32_t k)
{
    for (int w = 0; w < WHITE_KEYS; w++) {
        if (WHITE_KEY[w] == k) {
            return w;
        }
    }
    return -1;
}

static int button_held(uint32_t buttons, uint32_t b)
{
    return (buttons >> b) & 1u;
}

/* The engines also change through MIDI, scenes and presets: the UI re-reads
 * them before an encoder turn that follows a pause. */
static const ols_engine_api_t *track_api(int t)
{
    return live.track[t].engine.api;
}

static float track_param(int t, uint16_t id)
{
    return track_api(t)->get_param(live.track[t].engine.ctx, id);
}

static void resync_shadow(void)
{
    for (int t = 0; t < TRACKS; t++) {
        uint16_t count = track_api(t)->param_count;
        for (uint16_t i = 0; i < count && i < OLS_MAX_PARAMS; i++) {
            ui.shadow[t][i] = track_param(t, i);
        }
        ui.level[t] = live.track[t].gain;
    }
    ui.morph = live.morph;
    ui.swing = live.swing;
}

static void mark_dirty(void)
{
    set_dirty = 1;
    autosave_hands = plat_ms();                 /* (a change: the automatic save waits for the next quiet 3 s) */
}

static void say_int(const char *label, int32_t value, const char *unit)
{
    char t[16];
    int_text(value, t);
    text_cat(t, unit);
    app_say(label, t);
}

/* ------------------------------------------------------------ layers on the white keys */

static void creative_gesture(int w, uint32_t velocity)
{
    if (CREATIVE_KEY[w].op >= CREATIVE_COUNT) {
        return;
    }
    float amount = (float)velocity * (1.0f / 127.0f);
    for (uint8_t t = 0; t < TRACKS; t++) {      /* the selected track, or every track with A selected */
        if (ui.on_a || t == mirror.track) {
            send_live(LIVE_CREATIVE, CREATIVE_KEY[w].op, (uint16_t)(int16_t)CREATIVE_KEY[w].arg, amount, t);
        }
    }
    say_int(CREATIVE_KEY[w].name, (int32_t)(amount * 100.0f + 0.5f), "%");
}

/* On a track the keys of ARP and SEQ only show what they do: the key held, ARP / SEQ let go first applies it;
 * the key let go first gives it up. On A they act at once (A is played live). */
/* the name of an armed key's gesture */
static const char *armed_name(uint8_t role, int w)
{
    static char t[20];
    if (role == KEY_ARMED_ARP) {                /* its name and the % it would take: "RANDOM 64%" */
        copy_text(t, CREATIVE_KEY[w].name, sizeof t);
        text_cat(t, " ");
        char p[6];
        int_text((int32_t)((uint32_t)ui.arp_vel * 100u / 127u), p);
        text_cat(t, p);
        text_cat(t, "%");
        return t;
    }
    if (role == KEY_ARMED_SEQ) {
        return PERFORM_KEY[w].name;
    }
    if (role == KEY_ARMED_HOME) {
        static const char *const QUICK[5] = { "CLOCK IN", "CLOCK OUT", "FULL MIDI", "DRUMS ORIGINAL", "DRUMS GM" };
        if (w >= HOME_CLOCK_IN && w <= HOME_DRUMS_GM) {
            return QUICK[w - HOME_CLOCK_IN];
        }
        if (w == HOME_METRO) {
            return "METRONOME";
        }
        if (w == HOME_FADE_IN || w == HOME_FADE_OUT) {
            return w == HOME_FADE_IN ? "FADE IN" : "FADE OUT";
        }
        if (w == HOME_RISER4 || w == HOME_RISER8) {
            return w == HOME_RISER4 ? "RISER 4 BARS" : "RISER 8 BARS";
        }
        return w == 0 ? "PANIC" : (w == 1 ? "RESTART" : (w == 2 ? "STOP ALL" : (w == HOME_SOUNDS ? "SOUNDS"
               : (w == HOME_LOOP_EDIT ? "LOOP EDIT" : "OPTIONS"))));
    }
    if (role == KEY_ARMED_FX && w == FX_WHEEL) {
        return set.wheel_pan ? "WHEEL BEND" : "WHEEL PAN";   /* what letting go switches the wheel to */
    }
    if (role == KEY_ARMED_SEL) {                /* the tracks layer's set-up keys */
        static const char *const SEL_NAME[11] = { "CLEAR TRACK", "ROTATE <", "ROTATE >", "REVERSE", "", "EUCLID 3",
                                                  "EUCLID 4", "EUCLID 5", "EUCLID 6", "EUCLID 7", "EUCLID 8" };
        return w >= 5 && w <= 15 ? SEL_NAME[w - 5] : (w == SEL_AVOL ? "A VOL" : "");
    }
    if (role == KEY_ARMED_REC) {                /* REC + the leftmost white key: the track's loop reset (cleared) */
        copy_text(t, "RESET T1", sizeof t);
        t[7] = (char)('1' + mirror.track);
        return t;
    }
    if (role == KEY_ARMED_SAVE) {               /* SAVE: LOAD USER 1-8, SAVE USER 1-8, SAVE ALL (the live set) */
        if (w == SAVE_ALL) {
            return "SAVE ALL";
        }
        copy_text(t, w >= 8 ? "SAVE USER " : "LOAD USER ", sizeof t);
        int_text(w % 8 + 1, t + 10);
        return t;
    }
    if (role == KEY_ARMED_FX) {
        copy_text(t, ui.on_a ? "FX RESET A" : "FX RESET T1", sizeof t);   /* the line as made: its effects off,
                                                 * unmuted, octave 0, level at unity */
        if (!ui.on_a) {
            t[10] = (char)('1' + mirror.track);
        }
        return t;
    }
    copy_text(t, w >= 8 ? "SAVE " : "LOAD ", sizeof t);       /* GLO: LOAD 1-8 on the left, SAVE 1-8 on the right */
    int_text(w % 8 + 1, t + 5);
    return t;
}

/* a gesture that needs the loops playing, at STOP: "REC (arrow down) PLAY FIRST", in green, 1.6 s */
static void say_not_now(const char *what)
{
    char t[16];
    copy_text(t, BTN_NAME[B_PLAY], sizeof t);
    text_cat(t, " FIRST");
    app_say(what, t);
    ui.msg_style = MSG_PRESS;
    ui.msg_until = plat_ms() + 1600u;
}

/* "CLEAR  ENV: UNDO" (the target's name for ENV) */
static void say_undo(const char *what)
{
    char t[16];
    copy_text(t, BTN_NAME[B_ENV], sizeof t);
    text_cat(t, ": UNDO");
    app_say(what, t);
}

/* The strength of a creative gesture (0..127): the FORCE set with ARP held + K1, or the key's velocity (FORCE VEL) */
static uint32_t creative_strength(uint32_t k)
{
    if (ui.force == FORCE_VEL) {
        return touch_vel(k);
    }
    return ((uint32_t)ui.force * 127u + 50u) / 100u;
}

/* "FORCE 50%" / "FORCE VEL" */
static const char *force_text(void)
{
    static char t[12];
    if (ui.force == FORCE_VEL) {
        return "FORCE VEL";
    }
    copy_text(t, "FORCE ", sizeof t);
    char p[6];
    int_text(ui.force, p);
    text_cat(t, p);
    text_cat(t, "%");
    return t;
}

/* CREATIVE FORCE (OPTION CONTROL): the FORCE of the creative gestures, VEL then 0 % .. 100 % by 10 % (each detent
 * one step). Kept until power-off. 0 % undoes CHANCE and RATCHET (every note plays, one hit each). */
static void force_turn(int32_t turn)
{
    int32_t f = ui.force == FORCE_VEL ? -10 : (int32_t)ui.force;
    f = clamp(f + (turn > 0 ? 10 : -10), -10, 100);
    ui.force = f < 0 ? FORCE_VEL : (uint8_t)f;
    app_say("CREATIVE", force_text());
}

/* ------------------------------------------------------------ the motion lanes (ARP or REC held + K1..K4)
 *
 * The loop playing, ARP (or REC) held and K1..K4 turned: the selected synth track's lane for that knob records. Each
 * 1/16 step the playhead passes takes the knob's value, as long as the button is held, so the movement is drawn into
 * the bar and plays again every bar (core/live/live_motion.c). Each knob has its destination, MOTION K1..K4 in OPTION
 * CONTROL (CUTOFF, RESO, DELAY, PW at first): the lane rides on the sound there, 50 % = none, the sound itself does
 * not change. ARP + the 1st black key clears the track's lanes. Held, ARP shows the four lanes on the knob bars. */
static const uint8_t MOTION_DEFAULT[OLS_MOTION_LANES] = { VA_DST_CUTOFF, VA_DST_RESO, VA_DST_DELAY, VA_DST_PW };

static uint8_t motion_dst_of(uint32_t k)
{
    uint8_t d = (uint8_t)((ui.motion_dst[k >> 1] >> ((k & 1u) * 4u)) & 15u);
    return d == 0u || d >= VA_DST_COUNT ? MOTION_DEFAULT[k] : d;
}

static void motion_dst_set(uint32_t k, uint8_t d)
{
    uint8_t *p = &ui.motion_dst[k >> 1];
    uint32_t sh = (k & 1u) * 4u;
    *p = (uint8_t)((*p & ~(15u << sh)) | ((uint32_t)(d & 15u) << sh));
}

static uint8_t playing_step(void)
{
    return (uint8_t)((live.clock.tick / OLS_TICKS_PER_STEP) % OLS_MOTION_STEPS);
}

/* lane k's value now on track t (its step playing), 0.5 if it is off or aimed elsewhere */
static float motion_now(uint8_t t, uint32_t k)
{
    const ols_track_t *tr = &live.track[t];
    if (!((tr->motion_on >> k) & 1u) || tr->motion_dst[k] != motion_dst_of(k)) {
        return 0.5f;
    }
    return (float)tr->motion[k][playing_step()] * (1.0f / 255.0f);
}

/* ARP or REC held, on a synth track: the knobs are the motion lanes */
static int motion_held(void)
{
    return (button_held(ui.buttons, B_ARP) || (button_held(ui.buttons, B_REC) && !ui.punch)) && !ui.on_a;
}

/* "+20%": a lane's value as the change it makes */
static void motion_value_text(float v, char *t)
{
    int32_t p = (int32_t)((v - 0.5f) * 200.0f + (v >= 0.5f ? 0.5f : -0.5f));
    t[0] = 0;
    if (p > 0) {
        copy_text(t, "+", 2);
    }
    int_text(p, t + (p > 0 ? 1 : 0));
    text_cat(t, "%");
}

static void motion_say(void)
{
    char t[8];
    uint32_t k = (uint32_t)ui.motion_rec - 1u;
    motion_value_text(ui.motion_val, t);
    char h[20] = "MOTION ";
    text_cat(h, VA_MOD_DST_NAMES[motion_dst_of(k)]);
    app_say(h, t);
}

/* ARP or REC held + knob k */
static void motion_turn(uint32_t k, int32_t turn)
{
    uint8_t t = mirror.track;
    if (ui.on_a) {
        app_say("MOTION", "ON THE TRACKS");    /* (A plays, it keeps no loop: nothing to record into) */
        return;
    }
    if (track_api(t) != &ENGINE_VA_API) {
        app_say("MOTION", "SYNTH TRACKS");
        return;
    }
    if (!live.clock.running) {
        app_say("MOTION", "PLAY TO RECORD");
        return;
    }
    if (ui.motion_rec != k + 1u) {
        ui.motion_rec = (uint8_t)(k + 1u);
        ui.motion_val = motion_now(t, k);
    }
    ui.motion_val = fm_clampf(ui.motion_val + (float)turn * ENCODER_STEP, 0.0f, 1.0f);
    ui.motion_sent_step = playing_step();
    send_live(LIVE_MOTION_WRITE, (uint8_t)k, motion_dst_of(k), ui.motion_val, t);
    motion_say();
}

/* every frame: recording, each new step the playhead reaches takes the value; the button let go (or stopped) ends it */
static void motion_tick(uint32_t buttons)
{
    if (!ui.motion_rec) {
        return;
    }
    if (!(button_held(buttons, B_ARP) || button_held(buttons, B_REC)) || !live.clock.running) {
        ui.motion_rec = 0;
        return;
    }
    uint8_t step = playing_step();
    if (step != ui.motion_sent_step) {
        ui.motion_sent_step = step;
        uint32_t k = (uint32_t)ui.motion_rec - 1u;
        send_live(LIVE_MOTION_WRITE, (uint8_t)k, motion_dst_of(k), ui.motion_val, mirror.track);
    }
}

static void motion_clear(void)
{
    if (ui.on_a) {
        return;
    }
    send_live(LIVE_MOTION_CLEAR, 0, 0, 0.0f, mirror.track);
    ui.motion_rec = 0;
    app_say("MOTION", "CLEAR");
}

static void arm_key(uint32_t k, int w, uint8_t role)
{
    ui.key_role[k] = role;
    ui.key_fx[k] = (uint8_t)w;
    ui.key_note[k] = (uint8_t)(role == KEY_ARMED_ARP ? creative_strength(k) : touch_vel(k));   /* (a creative
                                                 * gesture's strength) */
    ui.arp_vel = ui.key_note[k];
    if (role == KEY_ARMED_ARP) {
        ui.arp_pend = 0;                        /* a new tap replaces the one chosen before */
    }
    static const uint8_t LET_GO[] = { B_ARP, B_SEQ, B_GLO, B_HOME, B_FX, B_SEL, B_SAVE, B_REC };   /* drawn after an arrow: let go */
    app_say(armed_name(role, w), BTN_NAME[LET_GO[role - KEY_ARMED_ARP]]);   /* (spoken: the button's name) */
    ui.msg[1][0] = 0;                           /* drawn: an arrow up and a push button */
    ui.msg_btn = 1;
    ui.msg_style = MSG_ARMED;
}

static void creative_key(uint32_t k, int w, int armable)
{
    if (CREATIVE_KEY[w].op >= CREATIVE_COUNT) {
        return;
    }
    if (!ui.on_a && armable) {
        arm_key(k, w, KEY_ARMED_ARP);
        return;
    }
    creative_gesture(w, creative_strength(k));
}

static void avol_key(void);

/* GLO + key: 1 if done (an empty scene to load: its name and EMPTY in red, nothing done) */
static int scene_key(int w)
{
    char t[12] = "SCENE ";
    int slot = w % 8;
    int_text(slot + 1, t + 6);

    if (w >= 8) {
        send_live(LIVE_SCENE_STORE, (uint8_t)slot, 0, 0.0f, 0);
        app_say("SAVED", t);
        return 1;
    }
    if (!live.scene[slot].valid) {
        app_say(t, "EMPTY");
        ui.msg_style = MSG_NOT_TAKEN;
        return 0;
    }
    send_live(LIVE_SCENE_RECALL, (uint8_t)slot, 0, 0.0f, 0);
    if (mirror.scene_last != slot) {
        mirror.scene_prev = mirror.scene_last;
        mirror.scene_last = (int8_t)slot;
    }
    ui.morph = 1.0f;                            /* Morph knob: fully on the scene just recalled */
    app_say(live.clock.running ? "NEXT BAR" : "LOADED", t);
    return 1;
}

/* Which tracks a break-type effect takes out. */
static uint8_t mute_mask_for(uint16_t which)
{
    uint8_t mask = 0;
    for (int t = 0; t < TRACKS; t++) {
        int drums = live.track[t].kind == OLS_KIND_DRUM;
        int out = which == MUTE_ALL
               || (which == MUTE_DRUMS && drums)
               || (which == MUTE_SYNTHS && !drums)
               || (which == MUTE_SOLO && t != mirror.track);
        if (out) {
            mask = (uint8_t)(mask | (1u << t));
        }
    }
    return mask;
}

/* the track the gestures act on: the selected one, or every track with A selected */
static uint8_t gesture_target(void)
{
    return ui.on_a ? OLS_TRACK_ALL : mirror.track;
}

static void fx_engage(int w)
{
    uint8_t target = gesture_target();
    ui.fx_target[w] = target;
    switch (PERFORM_KEY[w].type) {
    case FX_LOOP:
        /* one loop at a time: a new length replaces the running one */
        for (int i = 0; i < FX_ALL; i++) {
            if (PERFORM_KEY[i].type == FX_LOOP) {
                ui.fx_on[i] = 0;
                ui.fx_latched[i] = 0;
            }
        }
        send_live(LIVE_STUTTER, 1, PERFORM_KEY[w].arg, 0.0f, target);
        break;
    case FX_ROLE:
        send_live(LIVE_OVERRIDE, 1, PERFORM_KEY[w].arg, PERFORM_KEY[w].value, target);
        break;
    case FX_MUTE:
        send_live(LIVE_HOLD_MUTE, 1, mute_mask_for(PERFORM_KEY[w].arg), 0.0f, 0);
        break;
    case FX_SLICE:                              /* the selected track only; with A selected, the whole mix (A too) */
        if (target == OLS_TRACK_ALL) {
            slicer_on = 1;
        } else {
            send_live(LIVE_SLICE, 1, slice_len, 0.0f, target);
        }
        break;
    default:
        break;
    }
    ui.fx_on[w] = 1;
}

/* the SLICER key held or latched: its key's index, -1 none */
static int slicer_key(void)
{
    for (int w = 0; w < FX_ALL; w++) {
        if (ui.fx_on[w] && PERFORM_KEY[w].type == FX_SLICE) {
            return w;
        }
    }
    return -1;
}

/* SLICER running, OCT- / OCT+: slices twice as long / half as long (1/4 .. 1/64), as for the loops */
static const uint8_t SLICE_LENS[] = { 96u, 48u, 24u, 12u, 6u };
static int slice_step(int dir)
{
    int i = 0;
    while (i < 4 && SLICE_LENS[i] != slice_len) {
        i++;
    }
    i += dir < 0 ? -1 : 1;
    return i >= 0 && i < 5 ? i : -1;
}

static void slicer_resize(int dir)
{
    int w = slicer_key(), i = slice_step(dir);
    if (w < 0 || i < 0) {
        return;
    }
    slice_len = SLICE_LENS[i];
    if (ui.fx_target[w] != OLS_TRACK_ALL) {
        send_live(LIVE_SLICE, 1, slice_len, 0.0f, ui.fx_target[w]);
    }
    static const char *const NAME[5] = { "1/4", "1/8", "1/16", "1/32", "1/64" };
    app_say("SLICER", NAME[i]);
}

static void fx_release(int w)
{
    if (!ui.fx_on[w]) {
        return;
    }
    ui.fx_on[w] = 0;
    ui.fx_latched[w] = 0;
    switch (PERFORM_KEY[w].type) {
    case FX_LOOP:
        send_live(LIVE_STUTTER, 0, 0, 0.0f, OLS_TRACK_ALL);     /* on the next 1/16, the music where it is in time */
        break;
    case FX_ROLE:
        send_live(LIVE_OVERRIDE, 0, PERFORM_KEY[w].arg, 0.0f, ui.fx_target[w]);
        break;
    case FX_MUTE: {
        /* the tracks come back together, on the next bar: every break key lets go */
        for (int i = 0; i < FX_ALL; i++) {
            if (PERFORM_KEY[i].type == FX_MUTE) {
                ui.fx_on[i] = 0;
                ui.fx_latched[i] = 0;
            }
        }
        send_live(LIVE_HOLD_MUTE, 0, 0, 0.0f, 0);
        break;
    }
    case FX_SLICE:
        if (ui.fx_target[w] == OLS_TRACK_ALL) {
            slicer_on = 0;
        } else {
            send_live(LIVE_SLICE, 0, 0, 0.0f, ui.fx_target[w]);
        }
        break;
    default:
        break;
    }
}

static void fx_all_off(void)
{
    for (int w = 0; w < FX_ALL; w++) {
        fx_release(w);
    }
    send_live(LIVE_STUTTER, 0, 1, 0.0f, OLS_TRACK_ALL);         /* id 1: at once */
}

static void perform_key(uint32_t k, int w, int armable)
{
    if (!ui.on_a && armable && PERFORM_KEY[w].type == FX_LOOP) {   /* a loop: valid on release (SEQ let go first);
                                                 * the effects and breaks act at once (hold: while held, tap: latched) */
        arm_key(k, w, KEY_ARMED_SEQ);
        return;
    }
    if (PERFORM_KEY[w].type == FX_ALL_OFF) {
        fx_all_off();
        app_say("ALL FX", "OFF");
        return;
    }
    if (ui.fx_latched[w]) {
        fx_release(w);                          /* tapped again: stop it */
        app_say(PERFORM_KEY[w].name, "OFF");
        return;
    }
    fx_engage(w);
    ui.key_role[k] = KEY_FX;
    ui.key_fx[k] = (uint8_t)w;
    ui.key_down_at[k] = plat_ms();
    app_say(PERFORM_KEY[w].name, "");
}

/* SEQ let go over an armed key: the effect on, latched (the same gesture again: off) */
static void perform_confirm(int w)
{
    if (PERFORM_KEY[w].type == FX_ALL_OFF) {
        fx_all_off();
        app_say("ALL FX", "OFF");
    } else if (ui.fx_latched[w]) {
        fx_release(w);
        app_say(PERFORM_KEY[w].name, "OFF");
    } else {
        fx_engage(w);
        ui.fx_latched[w] = 1;
        ui.fx_flash_until = plat_ms() + 500u;   /* the bottom line: white on green, 0.5 s */
        app_say(PERFORM_KEY[w].name, "ON");
    }
}

static int8_t *line_octave(void);

/* HOME + white key 1 / 2 / 3: PANIC (every note, effect and loop off; the music goes on), RESTART (every track
 * from its start, now; with a MIDI clock in, the clock keeps them), STOP ALL */
static void home_key(int w)
{
    if (w == HOME_FADE_IN || w == HOME_FADE_OUT) {
        if (fade_state) {                       /* again while one runs: it stops, the level back at once */
            fade_cmd = FADE_ASK_CANCEL;
            app_say("FADE", "OFF");
            return;
        }
        if (w == HOME_FADE_OUT && !live.clock.running) {
            app_say("FADE OUT", "NOT PLAYING");
            ui.msg_style = MSG_NOT_TAKEN;
            return;
        }
        if (w == HOME_FADE_IN && !live.clock.running) {
            send_live(LIVE_PLAY, 0, 0, 0.0f, 0);   /* from stop: the music starts, from silence */
        }
        fade_cmd = w == HOME_FADE_IN ? FADE_ASK_IN : FADE_ASK_OUT;
        app_say(w == HOME_FADE_IN ? "FADE IN" : "FADE OUT", w == HOME_FADE_IN ? "4 BARS" : "8 BARS, THEN STOP");
        return;
    }
    if (w == HOME_RISER4 || w == HOME_RISER8) {
        if (riser_on) {
            fade_cmd = FADE_ASK_CANCEL;
            app_say("RISER", "OFF");
            return;
        }
        if (!live.clock.running) {
            app_say("RISER", "NOT PLAYING");
            ui.msg_style = MSG_NOT_TAKEN;
            return;
        }
        fade_cmd = w == HOME_RISER4 ? FADE_ASK_RISER4 : FADE_ASK_RISER8;
        app_say("RISER", w == HOME_RISER4 ? "4 BARS" : "8 BARS");
        return;
    }
    if (w == HOME_METRO) {
        ui.metronome = (uint8_t)!live.metronome;   /* (from the set: a loaded one may have it on) */  /* the same as SEL + REC (kept with the set; REC from stop counts in) */
        send_live(LIVE_METRONOME, ui.metronome, 0, 0.0f, 0);
        app_say("METRONOME", ui.metronome ? "ON" : "OFF");
        return;
    }
    if (w == HOME_CLOCK_IN) {
        mirror.clock_in = (uint8_t)!mirror.clock_in;
        send_live(LIVE_EXTERNAL_CLOCK, mirror.clock_in, 0, 0.0f, 0);
        set.clock = (uint8_t)(mirror.clock_in ? set.clock | CLOCK_IN_BIT : set.clock & ~CLOCK_IN_BIT);
        mark_dirty();                           /* kept by SAVE, like the MIDI IN channel */
        app_say("CLOCK IN", mirror.clock_in ? "MIDI" : "INTERNAL");
        return;
    }
    if (w == HOME_CLOCK_OUT) {
        mirror.clock_out = (uint8_t)!mirror.clock_out;
        send_live(LIVE_SEND_CLOCK, mirror.clock_out, 0, 0.0f, 0);
        set.clock = (uint8_t)(mirror.clock_out ? set.clock | CLOCK_OUT_BIT : set.clock & ~CLOCK_OUT_BIT);
        mark_dirty();
        app_say("CLOCK OUT", mirror.clock_out ? "ON (ALWAYS)" : "OFF");
        return;
    }
    if (w == HOME_FULL_MIDI) {
        set.controller = (uint8_t)!set.controller;
        mark_dirty();
        app_say("PLAY MODE", set.controller ? "FULL MIDI" : "LIVE");
        return;
    }
    if (w == HOME_DRUMS_ORIGINAL || w == HOME_DRUMS_GM) {
        set.drum_map = w == HOME_DRUMS_GM ? DRUM_MAP_GM : DRUM_MAP_ORIGINAL;
        settings_keep();                        /* kept at once, past a power cycle (no SAVE needed) */
        app_say("DRUM KEYS", w == HOME_DRUMS_GM ? "GM" : "ORIGINAL");
        return;
    }
    if (w == HOME_SOUNDS) {
        fav_open();                             /* SOUNDS: which sounds PRESET offers */
        return;
    }
    if (w == HOME_LOOP_EDIT) {
        ledit_open();                           /* LOOP EDIT: the selected track's notes */
        return;
    }
    if (w == HOME_OPTIONS) {
        map_open_settings();                    /* OPTION CONTROL */
        return;
    }
    if (w == 1) {
        send_live(LIVE_RESTART, 0, 0, 0.0f, 0);
        app_say("RESTART", live.clock.external ? "ON THE CLOCK IN" : "ALL TRACKS");
        return;
    }
    fx_all_off();
    send_all_off();
    if (w == 2) {
        send_live(LIVE_STOP, 0, 0, 0.0f, 0);
        app_say("STOP", "ALL");
    } else {
        app_say("PANIC", "ALL OFF");
    }
}

/* FX + white key 1: the selected line plays as it was made: its effects off, unmuted, octave 0, level at unity */
static void line_reset(void)
{
    uint8_t t = mirror.track;
    for (int w = 0; w < FX_ALL; w++) {
        if (ui.fx_on[w] && (ui.on_a || ui.fx_target[w] == t)) {
            fx_release(w);
        }
    }
    *line_octave() = 0;
    mark_dirty();
    if (ui.on_a) {
        ui.lv_level = 1.0f;
        lv_gain = 1.0f;
        return;
    }
    send_live(LIVE_STUTTER, 0, 1, 0.0f, t);     /* its loop off at once */
    if (live.track[t].mute) {
        send_live(LIVE_MUTE_TOGGLE, t, 0, 0.0f, 0);
    }
    ui.level[t] = 1.0f;
    send_live(LIVE_GAIN, 0, 0, 1.0f, t);
}

/* a gesture taken (valid on release): its name alone in green with a check mark, 0.7 s (another key: gone at once) */
static void say_taken(void)
{
    ui.msg[1][0] = 0;
    ui.msg_style = MSG_TAKEN;
    ui.msg_until = plat_ms() + 700u;
}

/* ARP or SEQ let go: the armed keys still held apply their gesture */
static void save_layer_key(int w);

static void layer_released(uint8_t role)
{
    for (uint32_t k = 0; k < NKEYS; k++) {
        if (ui.key_role[k] != role) {
            continue;
        }
        ui.key_role[k] = KEY_NONE;              /* (the key, still held, then does nothing more) */
        if (role == KEY_ARMED_ARP) {
            creative_gesture(ui.key_fx[k], ui.key_note[k]);
        } else if (role == KEY_ARMED_SEQ) {
            perform_confirm(ui.key_fx[k]);
        } else if (role == KEY_ARMED_GLO) {
            if (!scene_key(ui.key_fx[k])) {
                ui.given_up = 0;                /* (an empty scene: EMPTY in red, not taken) */
                continue;
            }
        } else if (role == KEY_ARMED_HOME) {
            home_key(ui.key_fx[k]);
        } else if (role == KEY_ARMED_REC) {
            track_key(5);                       /* the selected track's loop cleared (as SEL's CLEAR: ENV undoes it) */
        } else if (role == KEY_ARMED_SAVE) {    /* (its own titles: LOADED / SAVED USER n, SAVING) */
            save_layer_key(ui.key_fx[k]);
            ui.given_up = 0;
            continue;
        } else if (role == KEY_ARMED_SEL && ui.key_fx[k] == SEL_AVOL) {
            avol_key();
        } else if (role == KEY_ARMED_SEL && ui.key_fx[k] >= SEL_EDIT_FIRST && ui.key_fx[k] < SEL_EDIT_FIRST + 3) {
            creative_gesture(SEL_EDIT_CREATIVE + ui.key_fx[k] - SEL_EDIT_FIRST, ui.key_note[k]);   /* ROTATE, REVERSE */
        } else if (role == KEY_ARMED_SEL) {
            track_key(ui.key_fx[k]);
        } else if (ui.key_fx[k] == FX_RESET) {
            line_reset();
        } else {
            set.wheel_pan = (uint8_t)!set.wheel_pan;   /* the pitch wheel: bend, or pan the selected track */
            settings_keep();
        }
        say_taken();
        ui.given_up = 0;
        ui.arp_pend = 0;
    }
    if (role == KEY_ARMED_ARP && ui.arp_pend) { /* ARP: the last key tapped, already let go, is taken */
        ui.arp_pend = 0;
        creative_gesture(ui.arp_pend_w, ui.arp_pend_vel);
        say_taken();
        ui.given_up = 0;
    }
    if (ui.given_up == role) {                  /* a key let go first, nothing taken: its name red for 0.7 s */
        app_say(armed_name(role, ui.given_up_w), "");
        ui.msg_style = MSG_NOT_TAKEN;
        ui.msg_until = plat_ms() + 700u;
    }
    ui.given_up = 0;
}

/* the running loop (its perform key), or -1 */
static int running_loop(void)
{
    for (int w = 0; w < FX_ALL; w++) {
        if (ui.fx_on[w] && PERFORM_KEY[w].type == FX_LOOP) {
            return w;
        }
    }
    return -1;
}

/* SEQ tapped (no key, no OCT) while a loop runs: on a track, its loop lets go (none there: every loop); on A, every
 * loop */
static void seq_released(void)
{
    if (ui.seq_used) {
        return;
    }
    int any = 0;
    for (int w = 0; w < FX_ALL; w++) {
        if (ui.fx_on[w] && PERFORM_KEY[w].type == FX_LOOP
            && (ui.on_a || ui.fx_target[w] == mirror.track || ui.fx_target[w] == OLS_TRACK_ALL)) {
            fx_release(w);
            any = 1;
        }
    }
    if (!any) {                                 /* none on this line (a loop left running on another track, then
                                                 * another line selected): SEQ tapped still lets every loop go */
        for (int w = 0; w < FX_ALL; w++) {
            if (ui.fx_on[w] && PERFORM_KEY[w].type == FX_LOOP) {
                fx_release(w);
                any = 2;
            }
        }
    }
    if (any) {
        app_say("LOOP", ui.on_a || any == 2 ? "ALL LET GO" : "LET GO");
    }
}

/* SEQ held while a loop runs: OCT- doubles it (towards 1 BAR), OCT+ halves it (towards 1/32) */
static void loop_resize(int dir)
{
    int w = running_loop();
    int to = w < 0 ? -1 : loop_step(w, dir);
    if (to < 0) {
        return;
    }
    uint8_t latched = ui.fx_latched[w];
    for (uint32_t k = 0; k < NKEYS; k++) {
        if (ui.key_role[k] == KEY_FX && ui.key_fx[k] == w) {
            ui.key_fx[k] = (uint8_t)to;         /* a key holding it now holds the new length */
        }
    }
    fx_engage(to);
    ui.fx_latched[to] = latched;
    app_say(PERFORM_KEY[to].name, "");
}

/* A perform key let go: a short tap latches the effect, a hold ends it. */
static void perform_key_released(uint32_t k)
{
    int w = ui.key_fx[k];
    if (plat_ms() - ui.key_down_at[k] < FX_TAP_MS) {
        ui.fx_latched[w] = 1;
        app_say(PERFORM_KEY[w].name, "LATCHED");
    } else {
        fx_release(w);
    }
}

/* A VOL (average volume): the playing tracks' levels (and A's) go to one level, step by step over the longest loop
 * playing (4 bars: 4 bars), then it stops. The level: with 4 tracks the mean of the 2 middle ones, with 2 or 3 the
 * mean of the 2 loudest (a quiet one comes up, a loud one down; the outliers do not pull it). Again: stopped. */
static struct {
    uint8_t on, n;
    uint8_t t[TRACKS];
    float from[TRACKS], a_from, target;
    uint32_t start, ms, sent;
} avol;

static void avol_key(void)
{
    if (avol.on) {
        avol.on = 0;
        app_say("A VOL", "STOPPED");
        return;
    }
    float lv[TRACKS];
    uint32_t longest = 0, n = 0;
    for (int t = 0; t < TRACKS; t++) {
        if (!live.track[t].mute && live.track[t].pat.count) {
            avol.t[n] = (uint8_t)t;
            avol.from[n] = ui.level[t];
            lv[n++] = ui.level[t];
            longest = live.track[t].pat.length > longest ? live.track[t].pat.length : longest;
        }
    }
    if (n == 0u) {
        app_say("A VOL", "NO LOOP");
        return;
    }
    for (uint32_t i = 1; i < n; i++) {          /* loudest first */
        for (uint32_t j = i; j > 0 && lv[j] > lv[j - 1]; j--) {
            float x = lv[j];
            lv[j] = lv[j - 1];
            lv[j - 1] = x;
        }
    }
    avol.target = n >= 4u ? 0.5f * (lv[1] + lv[2]) : (n >= 2u ? 0.5f * (lv[0] + lv[1]) : lv[0]);
    if (lv[0] - lv[n - 1u] < 0.02f) {
        app_say("A VOL", "LEVELS EVEN");        /* nothing to bring together (it evens the LEVEL knobs, not the sounds) */
        return;
    }
    uint32_t bars = (longest + OLS_TICKS_PER_BAR - 1u) / OLS_TICKS_PER_BAR;
    bars = bars < 1u ? 1u : bars;
    float bpm = clock_bpm(&live.clock);
    bpm = bpm < 20.0f ? 120.0f : bpm;
    avol.n = (uint8_t)n;
    avol.a_from = ui.lv_level;
    avol.ms = (uint32_t)((float)bars * 240000.0f / bpm);   /* 4 beats a bar */
    avol.start = avol.sent = plat_ms();
    avol.on = 1;
    char b[12];
    int_text((int32_t)bars, b);
    text_cat(b, bars > 1u ? " BARS" : " BAR");
    app_say("A VOL", b);
}

/* each frame while A VOL runs: the levels a step nearer (sent every 40 ms), the LIVE page shows them */
static void avol_tick(void)
{
    if (!avol.on) {
        return;
    }
    uint32_t now = plat_ms(), gone = now - avol.start;
    int done = gone >= avol.ms;
    if (!done && now - avol.sent < 40u) {
        return;
    }
    avol.sent = now;
    float p = done ? 1.0f : (float)gone / (float)avol.ms;
    for (uint32_t i = 0; i < avol.n; i++) {
        uint8_t t = avol.t[i];
        ui.level[t] = avol.from[i] + (avol.target - avol.from[i]) * p;
        send_live(LIVE_GAIN, 0, 0, ui.level[t], t);
    }
    ui.lv_level = avol.a_from + (avol.target - avol.a_from) * p;
    lv_gain = ui.lv_level;
    ui.redraw = 1;
    if (done) {
        avol.on = 0;
        mark_dirty();
        app_say("A VOL", "DONE");
    }
}

/* the four tracks muted, or back (A plays on); A is let go, so a key pressed next does not sound by mistake */
static void mute_all_key(void)
{
    int any_playing = 0;
    for (int t = 0; t < TRACKS; t++) {
        any_playing |= !live.track[t].mute;
    }
    for (int t = 0; t < TRACKS; t++) {
        if ((live.track[t].mute != 0) != any_playing) {
            send_live(LIVE_MUTE_TOGGLE, (uint8_t)t, 0, 0.0f, 0);
        }
    }
    if (ui.on_a) {
        ui.on_a = 0;
        ui.redraw = 1;
    }
    app_say(any_playing ? "MUTE" : "UNMUTE", "ALL 4");
}

/* UNMUTE ON (SEL + the 2nd black key): a track unmuted while playing comes back on the next bar (BAR) or at its own
 * loop's start (LOOP: its phrase from its "1"); kept with the settings */
static void unmute_mode_key(void)
{
    set.quant = (uint8_t)((set.quant ^ UNMUTE_LOOP_BIT) | QUANT_SET | (mirror.quantize & 3u)
                          | ((mirror.quant_force / 10u) << 2));
    settings_keep();
    send_live(LIVE_UNMUTE_LOOP, (set.quant & UNMUTE_LOOP_BIT) != 0u, 0, 0.0f, 0);
    app_say("UNMUTE ON", (set.quant & UNMUTE_LOOP_BIT) ? "LOOP START" : "NEXT BAR");
}

/* MUTE OTHERS (SEL + white key 5): the selected track alone, the others muted; again: the mutes as they were */
static uint8_t mo_saved, mo_track;              /* the mutes before, and the track + 1 it was for (0: none) */

static int mute_others_on(void)
{
    if (ui.on_a || live.track[mirror.track].mute) {
        return 0;
    }
    for (int t = 0; t < TRACKS; t++) {
        if (t != mirror.track && !live.track[t].mute) {
            return 0;
        }
    }
    return 1;
}

static void mute_others_key(void)
{
    if (ui.on_a) {
        app_say("MUTE OTHERS", "SELECT A TRACK");
        return;
    }
    int back = mute_others_on();
    uint8_t want = 0;
    if (back) {
        want = mo_track == mirror.track + 1u ? mo_saved : 0u;   /* (muted by hand: all back) */
        mo_track = 0;
    } else {
        for (int t = 0; t < TRACKS; t++) {
            mo_saved = (uint8_t)(t == 0 ? 0u : mo_saved);
            mo_saved = (uint8_t)(mo_saved | (live.track[t].mute ? 1u << t : 0u));
            want = (uint8_t)(want | (t != mirror.track ? 1u << t : 0u));
        }
        mo_track = (uint8_t)(mirror.track + 1u);
    }
    for (int t = 0; t < TRACKS; t++) {
        if ((live.track[t].mute != 0) != (((want >> t) & 1u) != 0)) {
            send_live(LIVE_MUTE_TOGGLE, (uint8_t)t, 0, 0.0f, 0);
        }
    }
    char tr[12] = "T1 ALONE";
    tr[1] = (char)('1' + mirror.track);
    app_say("MUTE OTHERS", back ? "OFF" : tr);
}

/* FX + white keys 1-8: the knob pages, at once, in FX's order (DIST, MOVE: the synth lines and A; EQ: DRUM EQ on a drum
 * track) */
static int drum_line(void);
static int dist_line(void);
static uint32_t fx_page_of(int w)
{
    static const uint8_t PAGE_OF_KEY[FX_PAGE_KEYS] = { PAGE_SOUND, PAGE_MACRO, PAGE_LIVE, PAGE_SETUP, PAGE_USER, PAGE_DIST,
                                                       PAGE_EQ, PAGE_MOVE };
    return w == 6 && drum_line() ? (uint32_t)PAGE_DRUM : PAGE_OF_KEY[w];
}

static void fx_page_key(int w)
{
    uint32_t p = fx_page_of(w);
    if ((p == PAGE_DIST || p == PAGE_MOVE) && !dist_line()) {
        app_say(PAGE_NAME[p], "SYNTH LINES");
        ui.msg_style = MSG_NOT_TAKEN;
        return;
    }
    set.page = (uint8_t)p;
    mark_dirty();
    ui.redraw = 1;
    app_say(PAGE_NAME[p], "");
    say_taken();
    if (ann_on()) {
        ann_say(PAGE_NAME[p], 0, ANN_NOW);
    }
}

static void track_key(int w)
{
    if (w < 4) {
        send_live(LIVE_MUTE_TOGGLE, (uint8_t)w, 0, 0.0f, 0);
        char t[4] = "1";
        t[0] = (char)('1' + w);
        app_say(live.track[w].mute ? "UNMUTE" : "MUTE", t);   /* state before the toggle */
    } else if (w == 4) {
        mute_others_key();
    } else if (w == 5) {
        if (ui.on_a) {
            for (uint8_t t = 0; t < TRACKS; t++) {
                send_live(LIVE_CLEAR, 0, 0, 0.0f, t);
            }
            say_undo("CLEAR ALL");
        } else {
            send_live(LIVE_CLEAR, 0, 0, 0.0f, mirror.track);
            say_undo("CLEAR");
        }
    } else if (w >= SEL_EUCLID_FIRST && ui.on_a) {
        app_say("EUCLID", "SELECT A TRACK");
    } else if (w >= SEL_EUCLID_FIRST && w < 16) {
        uint8_t hits = (uint8_t)(w - SEL_EUCLID_FIRST + 3);   /* 3 .. 8 hits over 16 steps */
        send_live(LIVE_EUCLID, hits, 16, 0.0f, mirror.track);
        say_int("EUCLID", hits, "/16");
    }
}

/* ------------------------------------------------------------ keys */

static int swap_a(int t);

/* the selected track's last gesture was a swap with A, nothing newer since (redo: 1, after an undo of it) */
static int swap_undoable(int redo)
{
    return !ui.on_a && ui.swap_track == mirror.track + 1u && ui.swap_undone == (uint8_t)redo
           && live.undo_top == ui.swap_mark;
}

/* the selected line's octave: track 1..4, or A */
static int8_t *line_octave(void)
{
    return &set.octave[ui.on_a ? TRACKS : mirror.track];
}

/* a D# or G# key of the keyboard (the line's octave taken off: the key itself): its PERC setting, 0 = D#3, 1 = G#3,
 * 2 = D#4 .. 5 = G#5 (the FM-1 has G#3 .. D#5, the SMK-37 all six); lower and higher ones take the nearest */
static uint32_t perc_key(uint32_t note)
{
    int32_t key = (int32_t)note - 12 * *line_octave();
    int32_t j = (key - 51) / 12 * 2 + (key % 12 == 8);
    j = key < 51 ? (key % 12 == 8) : j;
    return (uint32_t)clamp(j, (key % 12 == 8) ? 1 : 0, (key % 12 == 8) ? (int32_t)PERC_KEYS - 1 : (int32_t)PERC_KEYS - 2);
}

/* A key on a drum track: the General MIDI note of its instrument in the chosen map (every octave the same), so the
 * loop, MIDI OUT and a computer all see the right drum. Other tracks: the note itself. */
static uint8_t drum_key_note(uint32_t note)
{
    static const uint8_t ORIGINAL[12] = { 36, 37, 38, 0, 40, 50, 42, 48, 0, 45, 46, 41 };   /* toms high to low */
    uint32_t n = note % 12u;
    if (set.drum_map == DRUM_MAP_GM) {
        return (uint8_t)(36u + n);
    }
    if (n == 3u || n == 8u) {
        return DRUM_PERC[set.perc[perc_key(note)] % DRUM_PERCS].note;
    }
    return ORIGINAL[n];
}

/* a key's velocity on the selected line: on a drum track every D# key 10 % softer and every G# key 20 % (the
 * percussions there stood out of the kit); at least 1 */
static uint32_t app_play_vel(uint32_t key_note, uint32_t velocity)
{
    if (!ui.on_a && live.track[mirror.track].kind == OLS_KIND_DRUM) {
        uint32_t pc = key_note % 12u;
        velocity = pc == 3u ? velocity * 9u / 10u : (pc == 8u ? velocity * 8u / 10u : velocity);
    }
    return velocity < 1u ? 1u : velocity;
}

/* SCALE LOCK: each scale's notes from C, one bit a semitone (bit 0 C .. bit 11 B) */
static const uint16_t SCALE_BITS[SCALES] = {
    0xFFFu,                                     /* OFF: every key */
    0xAB5u,                                     /* MAJOR: C D E F G A B */
    0x5ADu,                                     /* MINOR: C D Eb F G Ab Bb */
    0x295u,                                     /* PENTA: C D E G A (every key sounds right together) */
    0x4A9u,                                     /* PENTA MIN: C Eb F G Bb */
    0x4E9u,                                     /* BLUES: C Eb F F# G Bb */
};
static const char *const SCALE_TEXT[SCALES] = { "OFF", "MAJOR", "MINOR", "PENTA", "PENTA MIN", "BLUES" };

/* a key's note on the scale: itself if it is in it, else the scale's note just below (C always is) */
static uint32_t scale_note(uint32_t note)
{
    uint16_t bits = SCALE_BITS[set.scale % SCALES];
    while (note > 0u && !((bits >> (note % 12u)) & 1u)) {
        note--;
    }
    return note;
}

/* the note a key of the selected line plays (a target whose keys skip key_pressed uses it too: the SMK-37): a drum
 * line its drum, a synth line the key's note, on the scale if SCALE LOCK is on */
static uint8_t app_play_note(uint32_t note)
{
    return !ui.on_a && live.track[mirror.track].kind == OLS_KIND_DRUM ? drum_key_note(note) : (uint8_t)scale_note(note);
}

/* a user sound brings back the octave it was kept with (a factory sound keeps the line's) */
static void sound_octave(int line, uint32_t sound)
{
    if (sound >= OLS_SOUND_FIRST_USER) {
        int8_t o = USER_OCTAVE(&user_sounds[(sound - OLS_SOUND_FIRST_USER) % OLS_USER_SOUNDS]);
        set.octave[line] = (int8_t)(o < -3 ? -3 : (o > 3 ? 3 : o));
    }
}

/* a sound is being chosen: one waits for SEL, or PRESET was turned in the last 2 s */
static int choosing_sound(void)
{
    return (ui.pend_sound >= 0 && !ui.on_a) || (ui.sound_at && plat_ms() - ui.sound_at < 2000u);
}

static int32_t family_step(int32_t sound, int32_t step, int for_a);
static const char *sound_label(int32_t sound);
static const char *sound_name(int32_t sound);
static void preset_turn(int32_t step, int family);

static void load_user_sound(int u);

/* REC held + a note played (any key): a PUNCH, the track's old loop quiet and replaced as the playhead passes, until
 * REC is let go (a target that plays its keys itself calls this before the note, with the buttons held) */
static void punch_from_key(uint32_t buttons)
{
    if (!button_held(buttons, B_REC) || ui.on_a || ui.punch || !live.clock.running || live.recording) {
        return;
    }
    ui.rec_used = 1;                            /* (no record toggle when REC is let go) */
    send_live(LIVE_QUIET, 1, 0, 0.0f, 0);
    send_live(LIVE_PUNCH, 1, 0, 0.0f, 0);
    ui.punch = 1;
    char t[24] = "LET GO ";
    text_cat(t, BTN_NAME[B_REC]);
    text_cat(t, ": STOP");
    app_say("PUNCH", t);
    ui.msg_style = MSG_ARMED;
}

static void key_pressed(uint32_t k, uint32_t buttons)
{
    ui.msg_until = 0;                           /* another key: the title shown goes at once (a new one may follow) */
    ui.msg_right = 0;
    int w = white_index(k);
    uint32_t held = buttons;
    ui.sound_at = 0;                            /* a key played: OCT is the octave again */                    /* the buttons really held (a pad's own layer is not: it acts at once) */
    ui.key_role[k] = KEY_NONE;
#ifdef APP_KEY_LAYER
    {                               /* a target's pads stand for keys with a layer of their own (SMK-37): that layer
                                     * alone, at once, whatever button is held */
        uint32_t own = APP_KEY_LAYER(k);
        if (own) {
            buttons = own;
            held = 0;
        }
    }
#endif

    if (button_held(buttons, B_SAVE)) {         /* SAVE + key 1-8: LOAD USER 1-8, 9-16: SAVE USER 1-8, 6th black: SAVE
                                                 * ALL; each valid on release (SAVE let go first) */
        if (w >= 0 && w < 2 * OLS_USER_SOUNDS) {
            arm_key(k, w, KEY_ARMED_SAVE);
        } else if (k == KEY_SAVE_ALL) {
            arm_key(k, SAVE_ALL, KEY_ARMED_SAVE);
        }
        return;
    }

    if (button_held(buttons, B_ARP)) {
        ui.arp_used = 1;                        /* a gesture, not a tap: A's arpeggio stays */
        if (w >= 0 && w < ARP_KEYS) {
            creative_key(k, w, button_held(held, B_ARP));
        } else if (k == BLACK_KEY[0]) {
            motion_clear();                     /* ARP + the 1st black key (F#3): the motion lane off */
        }
        return;
    }
    if (button_held(buttons, B_GLO)) {
        if (w >= 0) {
            if (button_held(held, B_GLO) && (w >= 8 || live.scene[w].valid)) {
                arm_key(k, w, KEY_ARMED_GLO);   /* GLO let go first takes it */
            } else {
                scene_key(w);
            }
        }
        return;
    }
    if (button_held(buttons, BTN_PERFORM)) {
        ui.seq_used = 1;
        if (w >= 0) {
            perform_key(k, w, button_held(held, BTN_PERFORM));
        }
        return;
    }
    if (button_held(buttons, BTN_TRACKS)) {
        int sw = k == KEY_SEL_CLEAR ? 5 : (k == KEY_AVOL ? -1 : w);   /* (CLEAR on the 4th black key, A VOL in
                                                 * its place on the 6th white key) */
        if (k == KEY_AVOL) {
            if (button_held(held, BTN_TRACKS)) {
                arm_key(k, SEL_AVOL, KEY_ARMED_SEL);   /* A VOL: SEL let go first takes it */
            } else {
                avol_key();
            }
        } else if (k == KEY_SEL_LEDIT) {
            home_key(HOME_LOOP_EDIT);           /* LOOP EDIT at once (a copy of HOME + the 4th black key) */
        } else if (k == KEY_SEL_UNMUTE) {
            unmute_mode_key();
        } else if (sw >= 5 && sw != SEL_EDIT_FIRST + 3 && button_held(held, BTN_TRACKS)) {
            arm_key(k, sw, KEY_ARMED_SEL);      /* CLEAR, ROTATE, REVERSE, EUCLID: SEL let go first takes it (valid on
                                                 * release) */
        } else if (sw >= 0 && sw <= 4) {        /* the mutes, MUTE OTHERS: at once */
            track_key(sw);
        } else if (k == KEY_MUTE_ALL) {
            mute_all_key();
        }
        return;
    }
    if (button_held(held, B_HOME)) {            /* HOME + white key 1 / 2 / 3 / 16, HOME let go first: PANIC / RESTART /
                                                 * STOP / the settings */
        if ((w >= 0 && w <= HOME_FADE_OUT) || w == HOME_SOUNDS || w == HOME_OPTIONS || w == HOME_RISER4
            || w == HOME_RISER8 || w >= HOME_CLOCK_IN) {
            arm_key(k, w, KEY_ARMED_HOME);
        } else if (k == BLACK_KEY[3]) {
            arm_key(k, HOME_LOOP_EDIT, KEY_ARMED_HOME);
        }
        return;
    }
    if (button_held(held, BTN_PAGES)) {         /* FX + white keys 1-7: that knob page at once; the 1st black key,
                                                 * FX let go first: the wheel BEND / PAN (SMK-37), the 3rd: FX RESET */
        ui.pages_used = 1;
        if (w >= 0 && w < FX_PAGE_KEYS) {
            fx_page_key(w);
        } else if (k == BLACK_KEY[2]) {
            arm_key(k, FX_RESET, KEY_ARMED_FX);
        } else if (APP_WHEEL && k == BLACK_KEY[0]) {
            arm_key(k, FX_WHEEL, KEY_ARMED_FX);
        }
        return;
    }

    uint32_t key_note = (uint32_t)clamp(FIRST_KEY_NOTE + (int32_t)k + 12 * *line_octave(), 0, 127);
    int32_t note = app_play_note(key_note);
    uint32_t velocity = app_play_vel(key_note, touch_vel(k));
    uint8_t target = ui.on_a ? T_LIVE : mirror.track;       /* A: its own voice, live, not recorded */
    punch_from_key(buttons);
    ui.key_role[k] = KEY_NOTE;
    ui.key_note[k] = (uint8_t)note;
    ui.key_track[k] = target;
    if (!set.controller) {
        send_note_on(target, (uint8_t)note, (uint8_t)velocity);
    }
    midi_out_note_on(target == T_LIVE ? TRACKS : target, (uint32_t)note, velocity);   /* A: MIDI channel 5 */
}

static void key_released(uint32_t k)
{
    switch (ui.key_role[k]) {
    case KEY_NOTE:
        /* the note it started, on the track it started on */
        send_note_off(ui.key_track[k], ui.key_note[k]);     /* harmless in controller mode */
        midi_out_note_off(ui.key_track[k] == T_LIVE ? TRACKS : ui.key_track[k], ui.key_note[k]);
        break;
    case KEY_FX:
        perform_key_released(k);
        break;
    case KEY_ARMED_ARP:                         /* ARP: a tap chooses; the % stays shown, ARP let go takes it */
        ui.arp_pend = 1;
        ui.arp_pend_w = ui.key_fx[k];
        ui.arp_pend_vel = ui.key_note[k];
        ui.key_role[k] = KEY_NONE;
        if (ui.msg_style == MSG_ARMED) {
            ui.msg_until = plat_ms() + 1200u;
        }
        return;
    case KEY_ARMED_SEQ:
    case KEY_ARMED_GLO:
    case KEY_ARMED_HOME:
    case KEY_ARMED_FX:
    case KEY_ARMED_SEL:
    case KEY_ARMED_SAVE:
    case KEY_ARMED_REC:
        ui.given_up = ui.key_role[k];           /* the key let go first: nothing done (said when the button is let go) */
        ui.given_up_w = ui.key_fx[k];
        break;
    default:
        break;
    }
    ui.key_role[k] = KEY_NONE;
}

static void scan_keys(uint32_t keys, uint32_t buttons)
{
    for (uint32_t k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        int down_now = (keys & bit) != 0;
        int down_before = (ui.keys & bit) != 0;

        if (down_now && !down_before) {
            key_pressed(k, buttons);
        } else if (!down_now && down_before) {
            key_released(k);
        }
    }
}

/* ------------------------------------------------------------ buttons */

/* OCT-/OCT+ move the selected line's octave only (on A: A's own) */
static void change_octave(int32_t delta)
{
    int8_t *o = line_octave();
    int32_t octave = clamp(*o + delta, -3, 3);
    if (octave == *o) {
        return;
    }
    char t[4];
    *o = (int8_t)octave;
    mark_dirty();
    octave_text(octave, t);
    app_say("OCTAVE", t);
}

static void take_end(void);
static void hover_cancel(void);                     /* (below) */

/* a sound taken: the title as it was while it waited ("T1 BLEEP"); taken = SEL took a waiting sound: green and still,
 * a check mark. A sound changed at once (an empty or muted track) shows plainly: nothing was protected */
static int map_align(uint32_t slot, int32_t turn);      /* control_map.c */
static void map_align_reset(void);
static void sound_align(uint32_t k);
static void level_align(void);
static void dist_align(uint32_t k, float ref);
static void move_align(uint32_t k, float ref);

static void say_sound_taken(uint32_t t, int taken)
{
    char line[28] = "T1  ";                     /* two spaces: the track apart from the family, as in the title */
    line[1] = (char)('1' + t);
    text_cat(line, sound_label(set.preset[t]));
    app_say(line, "");
    if (taken) {
        ui.msg_style = MSG_TAKEN;
    }
}

static void button_pressed(uint32_t b, uint32_t buttons)
{
    if (ui.cap_armed && b != B_EDIT && b != B_OCTDN && b != B_OCTUP && b != B_ENV && b != B_LFO) {
        take_end();                             /* a menu button (or PLAY, REC) ends the loop take, then does its job */
    }
    if (b == B_REC) {
        ui.rec_used = 1;                        /* (a combination taking REC: no record toggle on release; the plain
                                                 * REC below clears it) */
    }
    if (button_held(buttons, B_GLO) && b == BTN_VALIDATE) {
        map_open();
        return;
    }
    if (button_held(buttons, B_ARP) && b == BTN_VALIDATE) {
        ui.arp_used = 1;
        sedit_open();
        return;
    }
    if (b == BTN_VALIDATE) {                    /* SEL: takes a waiting sound; held + SELECT: points at a line */
        ui.hover = ui.on_a ? TRACKS : mirror.track;
        ui.hovering = 0;
        if (ui.pend_sound >= 0) {
            set.preset[mirror.track] = (uint8_t)ui.pend_sound;
            sound_octave(mirror.track, (uint32_t)ui.pend_sound);
            ui.pend_sound = -1;
            mark_dirty();
            send_preset(mirror.track, set.preset[mirror.track]);
            ui.turned_at = 0;
            new_sound_page(mirror.track, set.preset[mirror.track]);
            say_sound_taken(mirror.track, 1);
            return;
        }
    }
    if (button_held(buttons, B_GLO) && b == B_PLAY) {
        uint8_t on = (uint8_t)!live.chain_on;
        send_live(LIVE_CHAIN, on, CHAIN_BARS[ui.chain_bars], 0.0f, 0);
        if (on) {
            say_int("SCENE CHAIN", CHAIN_BARS[ui.chain_bars], " BARS");
        } else {
            app_say("SCENE CHAIN", "OFF");
        }
        return;
    }
    if (button_held(buttons, BTN_TRACKS) && b == B_PLAY) {
        send_live(LIVE_TAP, 0, 0, 0.0f, 0);
        app_say("TAP", "TEMPO");
        ui.msg_status = 1;                      /* (the BPM it finds: bright on the right) */
        return;
    }
    if (button_held(buttons, BTN_TRACKS) && b == B_REC) {
        ui.metronome = (uint8_t)!live.metronome;   /* (from the set: a loaded one may have it on) */
        send_live(LIVE_METRONOME, ui.metronome, 0, 0.0f, 0);
        app_say("METRONOME", ui.metronome ? "ON" : "OFF");
        return;
    }
    if (ui.hovering && (b == B_OCTDN || b == B_OCTUP)) {
        hover_cancel();                         /* SEL + SELECT pointing at a line: OCT- / OCT+ give it up */
        return;
    }
    switch (b) {
    case B_OCTDN:
        if (choosing_sound()) {
            preset_turn(-1, 1);                 /* a sound being chosen: the previous family */
        } else if (running_loop() >= 0) {
            loop_resize(-1);                    /* a loop runs: OCT- makes it twice as long */
            ui.seq_used = 1;
        } else if (slicer_key() >= 0) {
            slicer_resize(-1);                  /* the slicer: slices twice as long */
            ui.seq_used = 1;
        } else {
            change_octave(-1);
        }
        break;
    case B_OCTUP:
        if (choosing_sound()) {
            preset_turn(1, 1);                  /* ...the next one */
        } else if (running_loop() >= 0) {
            loop_resize(1);                     /* ...OCT+ half as long */
            ui.seq_used = 1;
        } else if (slicer_key() >= 0) {
            slicer_resize(1);                   /* ...half as long */
            ui.seq_used = 1;
        } else {
            change_octave(1);
        }
        break;
    case B_PLAY:
        send_live(LIVE_PLAY_TOGGLE, 0, 0, 0.0f, 0);
        if (mirror.clock_in) {
            app_say("CLOCK IN", "MIDI");        /* the MIDI clock starts and stops */
        }
        break;
    case B_REC:                                 /* on release: record on / off, unless REC + key 1 (RESET) */
        ui.rec_used = 0;
        break;
    case B_EDIT:                                /* its time kept (the loop's bar line: the nearest); a take running: it
                                                 * ends here; else tapped (on release): a take, held: GRAB */
        ui.edit_down_ms = plat_ms();
        send_live(LIVE_LOOP_MARK, 0, 0, 0.0f, 0);
        ui.edit_used = ui.cap_armed;
        take_end();
        break;
    case B_ENV:
        if (ui.on_a) {
            app_say("A LIVE", "NO UNDO");       /* A is played live: nothing to undo */
            break;
        }
        if (swap_undoable(0)) {                 /* the last thing on this track was a swap with A: swap back */
            swap_a(mirror.track);
            ui.swap_undone = 1;
            app_say("UNDO", "SWAP A");
            break;
        }
        send_live(LIVE_UNDO, 0, 0, 0.0f, gesture_target());
        app_say("UNDO", ols_live_can_undo_track(&live, gesture_target()) ? "" : "NOTHING");
        break;
    case B_LFO:
        if (ui.on_a) {
            app_say("A LIVE", "NO REDO");
            break;
        }
        if (swap_undoable(1)) {
            swap_a(mirror.track);
            ui.swap_undone = 0;
            app_say("REDO", "SWAP A");
            break;
        }
        send_live(LIVE_REDO, 0, 0, 0.0f, gesture_target());
        app_say("REDO", ols_live_can_redo_track(&live, gesture_target()) ? "" : "NOTHING");
        break;
    case BTN_PAGES:                             /* FX: the page turns on release */
        ui.pages_used = 0;
        map_align_reset();
        app_say("PAGES", "TAP: NEXT");          /* (its layer: the title while held, as the others) */
        break;
    case B_HOME:
        app_say("1 PANIC 2 SYNC", "3 STOP");     /* HOME + white key, HOME let go first */
        ui.msg_style = MSG_ARMED;
        break;
    case B_SAVE: {                              /* "T1 SAVE SOUND" (A: "A SAVE SOUND"): the sound LOAD / SAVE goes to */
        char t[16] = "T1 SAVE SOUND";
        t[1] = (char)('1' + mirror.track);
        app_say(ui.on_a ? "A SAVE SOUND" : t, "");   /* (HOLD + KEY: no room beside SAVE ALL) */
        ui.msg_right = "SAVE ALL";              /* the 6th black key: the live set */
        break;
    }
    case B_ARP:
        ui.arp_down_at = plat_ms();
        ui.arp_used = 0;
        ui.arp_pend = 0;
        app_say("CREATIVE", ui.on_a ? "HOLD + KEY, TAP: ARP" : "HOLD + KEY");
        ui.msg_right = ui.on_a ? force_text() : "K: MOTION";   /* the knobs: the motion lanes (FORCE: OPTION CONTROL) */
        break;
    case B_GLO:
        app_say("SCENES", "HOLD + KEY");
        break;
    case BTN_PERFORM:
        ui.seq_used = 0;
        app_say("DIV / FILTER", running_loop() >= 0 ? "TAP: OFF" : "");   /* "∞ DIV / FILTER" */
        ui.msg_inf = 1;
        break;
    case BTN_TRACKS:
        app_say("MUTE", "1 2 3 4 ALL");
        ui.msg_right = "A VOL";
        break;
    default:
        break;
    }
}

static void save_released(void)
{
    layer_released(KEY_ARMED_SAVE);             /* (SAVE alone saves nothing: SAVE ALL is a key) */
}

/* SAVE + a key, SAVE let go first: LOAD USER 1-8 (keys 1-8), SAVE USER 1-8 (9-16), SAVE ALL */
static void save_layer_key(int w)
{
    if (w == SAVE_ALL) {
        settings_save_start();                  /* in steps over a second (app_frame) */
        autosave_off = 0;                       /* (after a SAFE START: kept by itself again) */
        app_say("SAVING", "LIVE SET");
        return;
    }
    if (w < OLS_USER_SOUNDS) {
        load_user_sound(w);
        if (ui.msg_style != MSG_NOT_TAKEN) {
            ui.msg_style = MSG_TAKEN;
            ui.msg_until = plat_ms() + 700u;
        }
        return;
    }
    int u = w - OLS_USER_SOUNDS;
    uint8_t line = ui.on_a ? (uint8_t)TRACKS : mirror.track;   /* on A: A's own sound, not the last track's */
    uint8_t from = ui.on_a ? set.live_sound : set.preset[line];   /* the factory sound it comes from (a USER one:
                                                 * where that one came from) */
    if (from >= OLS_SOUND_FIRST_USER) {
        from = set.user_from[(from - OLS_SOUND_FIRST_USER) % OLS_USER_SOUNDS];
    }
    set.user_from[u] = ols_sound_exists(from) ? from : USER_FROM_NONE;
    push_event(EV_PRESET, ui.on_a ? T_LIVE : line, (uint8_t)u, 1, 0, (float)set.octave[line]);   /* b = 1: keep as
                                                 * user sound u, with the octave */
    if (ui.on_a) {
        set.live_sound = (uint8_t)(OLS_SOUND_FIRST_USER + u);
    } else {
        set.preset[line] = (uint8_t)(OLS_SOUND_FIRST_USER + u);
    }
    mark_dirty();
    char t[8] = "USER ";
    int_text(u + 1, t + 5);
    app_say("SAVED", t);
    ui.msg_style = MSG_TAKEN;
    ui.msg_until = plat_ms() + 700u;
}

/* ARP tapped with A selected (no key, short): A's arpeggio, OFF UP DOWN UP/DOWN RANDOM in turn */
static void arp_released(void)
{
    if (!ui.on_a || ui.arp_used || plat_ms() - ui.arp_down_at > 400u) {
        return;
    }
    set.arp_mode = (uint8_t)((set.arp_mode + 1u) % ARP_MODES);
    arp_mode = set.arp_mode;
    mark_dirty();
    app_say("ARP", ARP_NAME[set.arp_mode]);
}

/* A <-> track t: the sounds (every parameter, effects included) and the octaves change place; the loop stays */
static int swap_a(int t)
{
    if (live.track[t].kind != OLS_KIND_VA) {
        app_say("NO SWAP", "DRUMS");            /* A plays synth sounds only */
        return 0;
    }
    push_event(EV_PRESET, (uint8_t)t, 0, 2, 0, 0.0f);
    uint8_t s = set.preset[t];
    set.preset[t] = set.live_sound;
    set.live_sound = s;
    int8_t o = set.octave[t];
    set.octave[t] = set.octave[TRACKS];
    set.octave[TRACKS] = o;
    ui.pend_sound = -1;
    ui.turned_at = 0;
    mark_dirty();
    return 1;
}

/* the loop take (EDIT tapped) ends: EDIT again, a menu button or another line. It ends on the bar line nearest (still
 * to come: when the clock gets there); what it made is said then (loop_result) */
static void take_end(void)
{
    if (!ui.cap_armed) {
        return;
    }
    send_live(LIVE_LOOP_MARK, 0, 0, 0.0f, 0);
    send_live(LIVE_CAPTURE, 1, 0, 0.0f, 0);
    ui.cap_armed = 0;
    ui.cap_wait = 1;
}

/* EDIT held (0.4 s), no take running: GRAB, the phrase just played becomes the loop (to the bar line nearest the
 * press) */
static void grab(void)
{
    ui.edit_used = 1;
    if (ui.on_a || live.recording || ui.punch) {
        say_not_now("GRAB");                    /* on a track, not while recording */
        return;
    }
    ui.cap_track = mirror.track;
    ui.cap_seq = live.el_seq;
    send_live(LIVE_CAPTURE, 2, 0, 0.0f, 0);
    ui.cap_wait = live.clock.running;           /* (stopped: the last phrase, the transport starts with it) */
    app_say("GRAB", live.clock.running ? "TO THE BAR" : "");
    ui.msg_style = MSG_ARMED;
    ui.msg_until = plat_ms() + 1500u;
}

/* a take ended (EDIT, GRAB, or 12 bars by itself): said once, "LOOP CAPTURED T1 5 BARS" or "NO NOTE" */
static void loop_result(void)
{
    if ((!ui.cap_armed && !ui.cap_wait) || live.el_seq == ui.cap_seq || live.el_armed) {
        return;
    }
    ui.cap_armed = 0;
    ui.cap_wait = 0;
    ui.cap_seq = live.el_seq;
    if (live.el_done == 1u) {
        char m[16] = "T1 ";
        m[1] = (char)('1' + live.el_track);
        int_text((int32_t)(live.track[live.el_track].pat.length / OLS_TICKS_PER_BAR), m + 3);
        text_cat(m, " BARS");
        app_say("LOOP CAPTURED", m);
        ui.msg_style = MSG_TAKEN;
        ui.msg_until = plat_ms() + 1500u;
    } else {
        app_say("LOOP", "NO NOTE");
        ui.msg_style = MSG_NOT_TAKEN;
        ui.msg_until = plat_ms() + 800u;
    }
}

/* REC let go: the end of a punch, else record on / off (a take is made while the loops play: PLAY first) */
static void rec_released(void)
{
    if (ui.punch) {
        ui.punch = 0;
        ui.rec_used = 0;
        send_live(LIVE_PUNCH, 0, 0, 0.0f, 0);   /* (the old loop back: what was not replaced plays again) */
        app_say("PUNCH", "DONE");
        ui.msg_style = MSG_TAKEN;
        ui.msg_until = plat_ms() + 500u;
        return;
    }
    if (ui.rec_used) {
        return;
    }
    if (!live.clock.running && !live.recording) {
        srec_open();                            /* at STOP: STEP REC (a note a step; a drum track: the beat grid) */
        return;
    }
    send_live(LIVE_RECORD_TOGGLE, 0, 0, 0.0f, 0);
}

/* EDIT let go: a LOOP REC armed (the track's old loop quiet until it ends) */
static void edit_released(void)
{
    if (ui.edit_used) {                         /* (this press ended a take) */
        ui.edit_used = 0;
        return;
    }
    if (!live.clock.running || ui.on_a) {
        say_not_now("LOOP REC");                /* a loop is made while playing (PLAY first), on a track */
        return;
    }
    if (!live.recording && !ui.punch) {
        send_live(LIVE_QUIET, 1, 0, 0.0f, 0);   /* the track is taken again: its old loop goes quiet, only the keys
                                                 * sound (until the take ends) */
    }
    ui.cap_seq = live.el_seq;
    send_live(LIVE_CAPTURE_ARM, 0, 0, 0.0f, 0); /* tapped: the take starts on the bar line nearest the press, until
                                                 * EDIT again */
    ui.cap_armed = 1;
    ui.cap_wait = 0;
    ui.cap_track = mirror.track;
    char t[24] = "PLAY: ";
    text_cat(t, BTN_NAME[B_EDIT]);
    text_cat(t, " ENDS");
    app_say("LOOP REC", t);
    ui.msg_style = MSG_ARMED;
    ui.msg_until = plat_ms() + 1500u;
}

/* the page after `p`: DRUM EQ only when the selected line is a drum track */
static int drum_line(void)
{
    return !ui.on_a && live.track[mirror.track].kind == OLS_KIND_DRUM;
}

/* DIST only on a synth line (the VA) or A */
static int dist_line(void)
{
    return ui.on_a ? !live_sound_is_kit(set.live_sound) : track_api(mirror.track) == &ENGINE_VA_API;
}


/* FX let go: the next knob page (DRUM EQ only on a drum line) */
static void pages_released(void)
{
    if (ui.pages_used) {
        return;
    }
    set.page = (uint8_t)page_after(set.page);
    mark_dirty();
    ui.redraw = 1;                              /* no header message: the colours and the name bottom right show it */
    if (ann_on()) {
        ann_say(PAGE_NAME[set.page], 0, ANN_NOW);
    }
}

/* SEL let go: the line pointed at is selected (from A: A swaps with it) */
static void validate_released(void)
{
    if (ui.hovering) {
        ui.hovering = 0;
        if (ui.on_a && ui.hover < TRACKS) {
            if (swap_a(ui.hover)) {
                ui.swap_track = (uint8_t)(ui.hover + 1u);
                ui.swap_undone = 0;
                ui.swap_mark = live.undo_top;
                char t[4] = "T";
                int_text(ui.hover + 1, t + 1);
                app_say("SWAP A", t);
            }
            return;
        }
        select_line(ui.hover);
    }
}

static void scan_buttons(uint32_t buttons)
{
    if (button_held(buttons, B_EDIT) && button_held(ui.buttons, B_EDIT) && !ui.edit_used
        && plat_ms() - ui.edit_down_ms >= 400u) {
        grab();                                 /* EDIT held: GRAB (the press's time kept: its bar line) */
    }
    loop_result();
    for (uint32_t b = 0; b < NB; b++) {
        uint32_t bit = 1u << b;
        if ((buttons & bit) && !(ui.buttons & bit)) {
            button_pressed(b, buttons);
        } else if (!(buttons & bit) && (ui.buttons & bit) && b == B_SAVE) {
            save_released();
        } else if (!(buttons & bit) && (ui.buttons & bit) && b == B_ARP) {
            layer_released(KEY_ARMED_ARP);
            arp_released();
        } else if (!(buttons & bit) && (ui.buttons & bit) && b == BTN_PERFORM) {
            layer_released(KEY_ARMED_SEQ);
            seq_released();
        } else if (!(buttons & bit) && (ui.buttons & bit) && b == B_GLO) {
            layer_released(KEY_ARMED_GLO);
        } else if (!(buttons & bit) && (ui.buttons & bit) && b == B_REC) {
            layer_released(KEY_ARMED_REC);
            rec_released();
        } else if (!(buttons & bit) && (ui.buttons & bit) && b == B_EDIT) {
            edit_released();
        } else if (!(buttons & bit) && (ui.buttons & bit) && b == BTN_VALIDATE) {
            layer_released(KEY_ARMED_SEL);
            validate_released();
        } else if (!(buttons & bit) && (ui.buttons & bit) && b == BTN_PAGES) {
            layer_released(KEY_ARMED_FX);
            pages_released();
        } else if (!(buttons & bit) && (ui.buttons & bit) && b == B_HOME) {
            layer_released(KEY_ARMED_HOME);
        }
    }
}

/* ------------------------------------------------------------ encoders */

static int32_t detents(int role)
{
    int32_t d = plat_enc(role);
    if (d != 0) {
        ui.activity = 1;
        ui.help = 0;                            /* a knob closes the help pages */
    }
    return d;
}

/* the line selected: a track, or A (TRACKS) */
static void select_line(int32_t to)
{
    if (ui.cap_armed && (to == TRACKS || to != (int32_t)mirror.track)) {
        take_end();                             /* another line: the loop take ends on its own track (ENV undoes it) */
    }
    ui.pend_sound = -1;                         /* a sound waiting for SEL is given up */
    ui.turned_at = 0;
    ui.redraw = 1;
    if (to == TRACKS) {
        ui.on_a = 1;
        app_say("A LIVE", sound_name(set.live_sound));
        return;
    }
    ui.on_a = 0;
    int32_t track = to;
    if (track == mirror.track) {
        return;
    }
    mirror.track = (uint8_t)track;
    send_live(LIVE_SELECT, (uint8_t)track, 0, 0.0f, 0);
    ui.turned_at = 0;
    char t[4] = "T";                            /* T1..T4, as in the header: the line does not jump */
    int_text(track + 1, t + 1);
    app_say(t, sound_name(set.preset[track]));
}

/* SEL held + SELECT: the title says what letting SEL go will do (on A: swap A with the track pointed at; else go
 * to that line); OCT- / OCT+ give it up, and SELECT starts again while SEL is held */
static void hover_title(void)
{
    char t[12] = "A <> T";
    if (ui.on_a && ui.hover < TRACKS) {
        int_text(ui.hover + 1, t + 6);
        app_say("SWAP TRACK", t);
    } else {
        copy_text(t, ui.hover < TRACKS ? "T" : "A", sizeof t);
        if (ui.hover < TRACKS) {
            int_text(ui.hover + 1, t + 1);
        }
        app_say("SELECT LINE", t);
    }
    ui.msg_style = MSG_ARMED;
}

static void hover_cancel(void)
{
    ui.hovering = 0;
    ui.hover = ui.on_a ? TRACKS : mirror.track;
    app_say(ui.on_a ? "SWAP TRACK" : "SELECT LINE", "CANCELLED");
    ui.msg_style = MSG_NOT_TAKEN;
    ui.msg_until = plat_ms() + 700u;
    ui.redraw = 1;
}

static void scan_track_encoder(uint32_t buttons)
{
    int32_t turn = detents(EN_SELECT);
    if (turn == 0) {
        return;
    }
    ui.sound_at = 0;                            /* (another track: OCT is the octave again) */
    /* 1 2 3 4 A: A is the line past track 4. SEL held: point at a line (violet), SEL let go selects it */
    int32_t at = button_held(buttons, BTN_VALIDATE) ? ui.hover : (ui.on_a ? TRACKS : (int32_t)mirror.track);
    int32_t to = clamp(at + (turn > 0 ? 1 : -1), 0, TRACKS);
    if (to == at) {
        return;
    }
    if (button_held(buttons, BTN_VALIDATE)) {
        ui.hover = (uint8_t)to;
        ui.hovering = 1;
        ui.redraw = 1;
        hover_title();
        return;
    }
    select_line(to);
}

static void scan_tempo_encoder(uint32_t buttons)
{
    int32_t turn = detents(EN_ALGO);
    if (turn == 0) {
        return;
    }
    if (button_held(buttons, B_GLO)) {
        /* bars per scene of the chain */
        ui.chain_bars = (uint8_t)clamp((int32_t)ui.chain_bars + (turn > 0 ? 1 : -1), 0, 2);
        send_live(LIVE_CHAIN, live.chain_on, CHAIN_BARS[ui.chain_bars], 0.0f, 0);
        say_int("CHAIN", CHAIN_BARS[ui.chain_bars], " BARS");
        return;
    }
    mirror.bpm = fm_clampf(live.clock.bpm + (float)turn, 20.0f, 300.0f);   /* from the real tempo (tap tempo) */
    send_live(LIVE_TEMPO, 0, 0, mirror.bpm, 0);
    mark_dirty();
    say_int("TEMPO", (int32_t)mirror.bpm, " BPM");   /* (spoken whole; shown: TEMPO, the BPM bright on the right) */
    ui.msg[1][0] = 0;
    ui.msg_status = 1;
}

static void midi_channel_turn(int32_t turn)
{
    /* ALL, 1..16, CLOCK, around and around */
    int32_t count = (int32_t)MIDI_CH_CLOCK + 1;
    int32_t ch = ((int32_t)set.midi_ch + (turn > 0 ? 1 : -1) + count) % count;
    set.midi_ch = (uint8_t)ch;
    apply_midi_channel();
    mark_dirty();
    if (ch == 0) {
        app_say("MIDI IN", "ALL CH");
    } else if (ch == (int32_t)MIDI_CH_CLOCK) {
        app_say("MIDI IN", "CLOCK ONLY");
    } else {
        say_int("MIDI IN", ch, " CH");
    }
}

/* a sound's family, 1..FAMILIES (its place in PRESET's order) */
static int sound_family(int32_t sound)
{
    if (sound >= OLS_SOUND_FIRST_USER) {
        return FAMILIES;
    }
    return sound >= 0 && SOUND_FAMILY[sound] ? SOUND_FAMILY[sound] : 1;
}

/* ---- the sounds PRESET offers: in its order, the hidden ones (SOUNDS screen) and the empty USER slots left out */

static int sound_hidden(int32_t sound)
{
    return sound >= 0 && sound < OLS_SOUND_TOTAL && ((set.hidden[sound >> 3] >> (sound & 7)) & 1u);
}

#define SOUND_POSITIONS ((int32_t)SOUND_ORDER_N + OLS_USER_SOUNDS)   /* PRESET's places: SOUND_ORDER, then USER 1..8 */

static int32_t sound_at(int32_t pos)
{
    return pos < (int32_t)SOUND_ORDER_N ? SOUND_ORDER[pos] : OLS_SOUND_FIRST_USER + (pos - (int32_t)SOUND_ORDER_N);
}

/* a sound's place in PRESET's order (0 for a sound not built) */
static int32_t sound_pos(int32_t sound)
{
    if (sound >= OLS_SOUND_FIRST_USER) {
        return (int32_t)SOUND_ORDER_N + (sound - OLS_SOUND_FIRST_USER) % OLS_USER_SOUNDS;
    }
    for (int32_t p = 0; p < (int32_t)SOUND_ORDER_N; p++) {
        if (SOUND_ORDER[p] == sound) {
            return p;
        }
    }
    return 0;
}

/* a sound PRESET may land on: for A, the synth sounds and the user sounds holding a synth sound; for a track, every
 * factory sound and the user sounds holding something; `shown`: not hidden too */
static int sound_offered(int32_t sound, int for_a, int shown)
{
    if (shown && sound_hidden(sound)) {
        return 0;
    }
    if (sound >= OLS_SOUND_FIRST_USER) {
        const ols_user_sound_t *u = &user_sounds[sound - OLS_SOUND_FIRST_USER];
        return u->valid && (!for_a || u->kind == OLS_KIND_VA);
    }
    return !for_a || live_sound_ok((uint32_t)sound);
}

/* the next sound offered `step` (+1 / -1) away; with everything hidden, the hidden ones are offered again */
static int32_t offered_step(int32_t sound, int32_t step, int for_a)
{
    for (int shown = 1; shown >= 0; shown--) {
        int32_t pos = sound_pos(sound);
        for (int32_t i = 0; i < SOUND_POSITIONS; i++) {
            pos = (pos + SOUND_POSITIONS + step) % SOUND_POSITIONS;
            if (sound_offered(sound_at(pos), for_a, shown)) {
                return sound_at(pos);
            }
        }
    }
    return sound;
}

/* the first sound offered of family f (or -1) */
static int32_t family_first(int f, int for_a, int shown)
{
    for (int32_t pos = 0; pos < SOUND_POSITIONS; pos++) {
        int32_t s = sound_at(pos);
        if (sound_family(s) == f && sound_offered(s, for_a, shown)) {
            return s;
        }
    }
    return -1;
}

/* OCT+: the first sound of the next family that offers one; OCT-: back to this family's first, or from there the
 * previous family's first. A family with nothing offered is skipped. */
static int32_t family_step(int32_t sound, int32_t step, int for_a)
{
    for (int shown = 1; shown >= 0; shown--) {
        int f = sound_family(sound);
        int32_t here = family_first(f, for_a, shown);
        if (step < 0 && here >= 0 && here != sound && sound_pos(here) < sound_pos(sound)) {
            return here;
        }
        for (int i = 1; i <= FAMILIES; i++) {
            int g = (int)((f - 1 + (step > 0 ? i : FAMILIES - i)) % FAMILIES) + 1;
            int32_t first = family_first(g, for_a, shown);
            if (first >= 0) {
                return first;
            }
        }
    }
    return sound;
}

/* the sound's name with its family: "F1 ACID 303" */
/* a sound's name: a USER sound with the factory sound it came from, "U3 ACID 303" ("U3 -- NA --" when not known) */
static const char *sound_name(int32_t sound)
{
    if (sound < OLS_SOUND_FIRST_USER) {
        return ols_sound_name((uint32_t)sound);
    }
    static char t[2][24];
    static int which;
    which ^= 1;                                 /* (two at once in one title) */
    uint32_t u = (uint32_t)(sound - OLS_SOUND_FIRST_USER) % OLS_USER_SOUNDS;
    t[which][0] = 'U';
    t[which][1] = (char)('1' + u);
    t[which][2] = ' ';
    copy_text(t[which] + 3, ols_sound_exists(set.user_from[u]) ? ols_sound_name(set.user_from[u]) : "-- NA --", 21);
    return t[which];
}

static const char *sound_label(int32_t sound)
{
    static char t[24];
    if (sound >= OLS_SOUND_FIRST_USER) {
        return sound_name(sound);               /* "U3 ACID 303": the U says USER */
    }
    t[0] = 'F';
    t[1] = (char)('0' + sound_family(sound));
    t[2] = ' ';
    copy_text(t + 3, ols_sound_name((uint32_t)sound), sizeof t - 3u);
    return t;
}

static void preset_turn(int32_t step, int family);

static void scan_preset_encoder(uint32_t buttons)
{
    int32_t turn = detents(EN_PRESET);
    if (turn == 0) {
        return;
    }
    if (button_held(buttons, BTN_TRACKS)) {
        midi_channel_turn(turn);
        return;
    }
    preset_turn(turn > 0 ? 1 : -1, 0);
}

/* SAVE + key 1-8: USER sound u on the selected line (A: a synth one only), at once, a loop playing or not (a key
 * pressed on purpose: unlike PRESET turned, it does not wait for SEL) */
static void load_user_sound(int u)
{
    char t[8] = "USER ";
    int_text(u + 1, t + 5);
    int32_t sound = OLS_SOUND_FIRST_USER + u;
    if (!user_sounds[u].valid || (ui.on_a && user_sounds[u].kind != OLS_KIND_VA)) {
        app_say(t, user_sounds[u].valid ? "NOT ON A" : "EMPTY");
        ui.msg_style = MSG_NOT_TAKEN;
        ui.msg_until = plat_ms() + 700u;
        return;
    }
    if (ui.on_a) {
        set.live_sound = (uint8_t)sound;
        sound_octave(TRACKS, (uint32_t)sound);
        mark_dirty();
        send_preset(T_LIVE, set.live_sound);
        app_say("LOADED", t);
        return;
    }
    uint8_t tr = mirror.track;
    ui.pend_sound = -1;                         /* (a sound turned on PRESET and waiting for SEL: replaced) */
    ui.turned_at = 0;
    set.preset[tr] = (uint8_t)sound;
    sound_octave(tr, (uint32_t)sound);
    mark_dirty();
    send_preset(tr, set.preset[tr]);
    app_say("LOADED", t);
}

/* a new sound taken on a line (0..3, TRACKS = A): the page OPTION CONTROL chose for it (KEEP: none), so the same
 * routine follows each new sound (DRUM EQ only for a drum sound) */
static void new_sound_page(uint32_t line, int32_t sound)
{
    uint8_t p = set.new_page[line];
    if (!p) {
        return;
    }
    int kind = sound >= OLS_SOUND_FIRST_USER ? user_sounds[(sound - OLS_SOUND_FIRST_USER) % OLS_USER_SOUNDS].kind
                                              : ols_sound_kind(sound);
    if (p - 1u == PAGE_DRUM && (kind != OLS_KIND_DRUM || line == TRACKS)) {
        return;
    }
    set.page = (uint8_t)(p - 1u);
    ui.redraw = 1;
}

/* PRESET turned (family 0), or OCT- / OCT+ while a sound is chosen (family 1: the next family's first sound) */
static void preset_turn(int32_t step, int family)
{
    ui.sound_at = plat_ms();
    if (ui.on_a) {                              /* A's sound: the synth sounds, then the user sounds holding one */
        int32_t sound = family ? family_step(set.live_sound, step, 1) : offered_step(set.live_sound, step, 1);
        set.live_sound = (uint8_t)sound;
        sound_octave(TRACKS, (uint32_t)sound);
        mark_dirty();
        send_preset(T_LIVE, set.live_sound);
        ui.turned_at = 0;
        new_sound_page(TRACKS, sound);
        char line[28] = "A  ";                  /* as a track's: "A  LEAD" (no "SOUND") */
        text_cat(line, sound_label(set.live_sound));
        app_say(line, "");
        return;
    }
    uint8_t t = mirror.track;
    /* factory sounds, then the user sounds that hold something */
    int32_t sound = ui.pend_sound >= 0 ? ui.pend_sound : set.preset[t];
    sound = family ? family_step(sound, step, 0) : offered_step(sound, step, 0);
    if (live.track[t].pat.count > 0u && !(live.track[t].mute && !live.track[t].unmute_bar)) {
        /* the loop plays: the sound waits, red in the header, until SEL (another track gives it up). An empty track
         * or a muted one (not one coming back on the next bar): the sound changes at once, no check mark */
        ui.pend_sound = (int16_t)(sound == set.preset[t] ? -1 : sound);
        ui.redraw = 1;
        return;
    }
    ui.pend_sound = -1;                         /* (one waiting from before the mute: no longer) */
    set.preset[t] = (uint8_t)sound;
    sound_octave(t, (uint32_t)sound);
    mark_dirty();
    send_preset(t, set.preset[t]);
    ui.turned_at = 0;                           /* next knob turn re-reads the new sound */
    new_sound_page(t, sound);
    say_sound_taken(t, 0);
}

static void live_sound_knob(uint32_t k, int32_t turn)
{
    uint16_t id = ENGINE_VA_API.macros[k];
    float value = knob_step(engine_va_get_param(&lv, id), turn, param_step(id, &ENGINE_VA_API), 1.0f);
    send_param(T_LIVE, id, value);
    say_int(ENGINE_VA_API.macro_names[k], (int32_t)(value * 100.0f + 0.5f), "");
}

static void sound_knob(uint32_t k, int32_t turn)
{
    if (ui.on_a) {
        live_sound_knob(k, turn);
        return;
    }
    uint8_t t = mirror.track;
    const ols_engine_api_t *api = track_api(t);
    uint16_t id = api->macros[k];
    float value = knob_step(ui.shadow[t][id], turn, param_step(id, api), 1.0f);
    ui.shadow[t][id] = value;
    send_param(t, id, value);
    say_int(api->macro_names[k], (int32_t)(value * 100.0f + 0.5f), "");
}

/* Controller mode: the knob sends a CC on the track's channel, the sound inside does not move. */
static void controller_knob(uint32_t k, int32_t turn)
{
    int32_t value = clamp((int32_t)ui.cc_value[k] + turn * 2, 0, 127);
    ui.cc_value[k] = (uint8_t)value;
    midi_out_cc(mirror.track, CONTROLLER_CC[k], (uint32_t)value);
    char label[8] = "CC ";
    int_text(CONTROLLER_CC[k], label + 3);
    say_int(label, value, "");
}

/* LEVEL of the selected line (LIVE's K4 and DIST's K4: the same level, two places to reach it) */
static void level_knob(int32_t turn)
{
    uint8_t t = mirror.track;
    if (ui.on_a) {                              /* A's level */
        ui.lv_level = level_step(ui.lv_level, turn);
        lv_gain = ui.lv_level;
        say_int("A LEVEL", (int32_t)(ui.lv_level * (100.0f / LEVEL_TOP) + 0.5f), "%");     /* 100 % = the top (x1.5) */
        return;
    }
    avol.on = 0;                                /* a level turned by hand: A VOL lets go */
    ui.level[t] = level_step(ui.level[t], turn);
    send_live(LIVE_GAIN, 0, 0, ui.level[t], t);
    say_int("LEVEL", (int32_t)(ui.level[t] * (100.0f / LEVEL_TOP) + 0.5f), "%");
}

static void live_knob(uint32_t k, int32_t turn)
{
    switch (k) {
    case 0:                                     /* MORPH between the two last recalled scenes */
        if (mirror.scene_prev < 0) {
            app_say("MORPH", "RECALL 2 SCENES");
            return;
        }
        ui.morph = knob_step(ui.morph, turn, STEP_COARSE, 1.0f);
        send_live(LIVE_MORPH, (uint8_t)mirror.scene_prev, (uint16_t)mirror.scene_last, ui.morph, 0);
        say_int("MORPH", (int32_t)(ui.morph * 100.0f + 0.5f), "%");
        break;
    case 1:
        ui.swing = knob_step(ui.swing, turn, STEP_COARSE, 1.0f);
        send_live(LIVE_SWING, 0, 0, ui.swing, 0);
        say_int("SWING", (int32_t)(ui.swing * 100.0f + 0.5f), "%");
        break;
    case 2:                                     /* PUMP: the drums duck the other tracks */
        ui.pump = knob_step(ui.pump, turn, STEP_COARSE, 1.0f);
        send_live(LIVE_PUMP, 0, 0, ui.pump, 0);
        say_int("PUMP", (int32_t)(ui.pump * 100.0f + 0.5f), "%");
        break;
    default:
        level_knob(turn);
        break;
    }
    mark_dirty();
}

/* SETUP page: one detent = one choice */
static void setup_knob(uint32_t k, int32_t turn)
{
    int32_t step = turn > 0 ? 1 : -1;
    switch (k) {
    case 0:
        midi_channel_turn(turn);
        break;
    case 1: {
        ui.xfade = (uint8_t)clamp((int32_t)ui.xfade + step, 0, 3);
        send_live(LIVE_XFADE, XFADE_BARS[ui.xfade], 0, 0.0f, 0);
        if (ui.xfade == 0u) {
            app_say("SCENES", "CUT ON THE BAR");
        } else {
            say_int("XFADE BARS", XFADE_BARS[ui.xfade], "");
        }
        break;
    }
    case 2:                                     /* free: QUANTIZE is in OPTION CONTROL now */
        break;
    default: {                                  /* loop length of the selected track, in bars (A has no loop) */
        if (ui.on_a) {
            app_say("BARS", "A HAS NO LOOP");
            break;
        }
        uint8_t t = mirror.track;
        int32_t bars = (int32_t)(live.track[t].pat.length / OLS_TICKS_PER_BAR);
        bars = clamp(bars + step, 1, (int32_t)OLS_MAX_BARS);
        send_live(LIVE_LENGTH, 0, (uint16_t)(bars * (int32_t)OLS_TICKS_PER_BAR), 0.0f, t);
        say_int("BARS", bars, "");
        break;
    }
    }
}

/* DRUM EQ page (a drum line): BASS, TREBLE, the kick's and the hats' levels */
static const uint16_t DRUM_EQ_ID[KNOB_COUNT] = { DR_P_BASS, DR_P_TREBLE, DR_P_LEVEL_KICK, DR_P_LEVEL_HAT };
static const char *const DRUM_EQ_NAME[KNOB_COUNT] = { "BASS", "TREBLE", "KICK", "HATS" };

static void drum_eq_knob(uint32_t k, int32_t turn)
{
    uint8_t t = mirror.track;
    uint16_t id = DRUM_EQ_ID[k];
    float v = knob_step(ui.shadow[t][id], turn, param_step(id, track_api(t)), 1.0f);
    ui.shadow[t][id] = v;
    send_param(t, id, v);
    say_int(DRUM_EQ_NAME[k], (int32_t)(v * 100.0f + 0.5f), "%");
}

/* DIST page (a synth line or A, each its own): the drive's MODE (TUBE / HARD / FOLD), DRIVE, CRUSH, and the line's
 * LEVEL (the same as LIVE's K4: one level, reached from both pages; the sound's own VOLUME stays in SOUND EDIT) */
#define DIST_LEVEL 3u
static const uint16_t DIST_ID[KNOB_COUNT] = { VA_P_DRIVE_MODE, VA_P_DRIVE, VA_P_CRUSH, 0 };
static const char *const DIST_NAME[KNOB_COUNT] = { "MODE", "DRIVE", "CRUSH", "LEVEL" };

/* the DIST value of the selected line (A: its own sound) */
static float dist_value(uint32_t k)
{
    return ui.on_a ? engine_va_get_param(&lv, DIST_ID[k]) : ui.shadow[mirror.track][DIST_ID[k]];
}

/* returns the value it set (the engine takes it a block later) */
static float dist_knob(uint32_t k, int32_t turn)
{
    float v;
    if (k == DIST_LEVEL) {
        level_knob(turn);
        return 0.0f;
    }
    if (DIST_ID[k] == VA_P_DRIVE_MODE) {        /* one detent, the next mode (the middle of its range) */
        int32_t mode = clamp((int32_t)(dist_value(k) * (float)VA_DRIVE_MODES) + (turn > 0 ? 1 : -1),
                             0, VA_DRIVE_MODES - 1);
        v = ((float)mode + 0.5f) / (float)VA_DRIVE_MODES;
    } else {
        v = knob_step(dist_value(k), turn, STEP_COARSE, 1.0f);
    }
    if (ui.on_a) {
        send_param(T_LIVE, DIST_ID[k], v);
    } else {
        ui.shadow[mirror.track][DIST_ID[k]] = v;
        send_param(mirror.track, DIST_ID[k], v);
    }
    if (DIST_ID[k] == VA_P_DRIVE_MODE) {
        app_say("DIST MODE", VA_DRIVE_MODE_NAMES[(int32_t)(v * (float)VA_DRIVE_MODES)]);
    } else {
        say_int(DIST_NAME[k], (int32_t)(v * 100.0f + 0.5f), "%");
    }
    return v;
}

/* MOVE page (a synth line or A, each its own): a movement on the tempo after the voices: TYPE (TREMOLO / GATE / PSY
 * SWEEP / PHASER / FLANGER), RATE (1/2 .. 1/32), DEPTH (GATE: how long it stays open), MIX (0: off) */
static const uint16_t MOVE_ID[KNOB_COUNT] = { VA_P_MOVE_TYPE, VA_P_MOVE_RATE, VA_P_MOVE_DEPTH, VA_P_MOVE_MIX };
static const char *const MOVE_NAME[KNOB_COUNT] = { "TYPE", "RATE", "DEPTH", "MIX" };

static float move_value(uint32_t k)
{
    return ui.on_a ? engine_va_get_param(&lv, MOVE_ID[k]) : ui.shadow[mirror.track][MOVE_ID[k]];
}

/* TYPE and RATE: one detent, the next choice (the middle of its range); their names */
static uint32_t move_choices(uint32_t k)
{
    return k == 0u ? (uint32_t)VA_MOVES : (k == 1u ? (uint32_t)VA_MOVE_RATES : 0u);
}

static const char *move_choice_name(uint32_t k, float v)
{
    uint32_t n = move_choices(k), i = (uint32_t)(v * (float)n);
    i = i >= n ? n - 1u : i;
    return k == 0u ? VA_MOVE_NAMES[i] : VA_MOVE_RATE_NAMES[i];
}

static float move_knob(uint32_t k, int32_t turn)
{
    float v;
    uint32_t n = move_choices(k);
    if (n) {
        int32_t i = clamp((int32_t)(move_value(k) * (float)n) + (turn > 0 ? 1 : -1), 0, (int32_t)n - 1);
        v = ((float)i + 0.5f) / (float)n;
    } else {
        v = knob_step(move_value(k), turn, STEP_COARSE, 1.0f);
    }
    if (ui.on_a) {
        send_param(T_LIVE, MOVE_ID[k], v);
    } else {
        ui.shadow[mirror.track][MOVE_ID[k]] = v;
        send_param(mirror.track, MOVE_ID[k], v);
    }
    if (n) {
        app_say(k == 0u ? "MOVE" : "MOVE RATE", move_choice_name(k, v));
    } else {
        say_int(k == 2u ? "MOVE DEPTH" : "MOVE MIX", (int32_t)(v * 100.0f + 0.5f), "%");
    }
    return v;
}

/* MACRO page: ENERGY, SPACE, TENSION, DENSITY on every track at once. */
static void macro_knob(uint32_t k, int32_t turn)
{
    float *m = &ui.macro[mirror.track][k];      /* MOOD: the selected track's own */
    *m = knob_step(*m, turn, STEP_COARSE, 1.0f);
    send_live(LIVE_MACRO, (uint8_t)k, 0, *m, mirror.track);
    say_int(MACRO_NAME[k], (int32_t)(*m * 100.0f + 0.5f), "%");
}

static void scan_knobs(void)
{
    for (uint32_t k = 0; k < KNOB_COUNT; k++) {
        int32_t turn = detents((int)(EN_K1 + k));
        if (turn == 0) {
            continue;
        }
        if (button_held(ui.buttons, B_ARP) || (button_held(ui.buttons, B_REC) && !ui.punch)) {
            motion_turn(k, turn);               /* ARP or REC held + K1..K4: that knob's motion lane records */
            mark_dirty();
            ui.arp_used |= button_held(ui.buttons, B_ARP);   /* (A's arpeggio stays as it is) */
            ui.rec_used |= button_held(ui.buttons, B_REC);   /* (REC let go: no record toggle) */
            continue;
        }
        if (ui.turned_at == 0 || plat_ms() - ui.turned_at > 400u) {
            resync_shadow();
        }
        ui.turned_at = plat_ms();
        mark_dirty();

        if (button_held(ui.buttons, BTN_PAGES) && set.page != PAGE_SETUP) {
            ui.pages_used = 1;                  /* FX held: no page turn on release */
            if (set.page == PAGE_SOUND && !set.controller) {
                sound_knob(k, turn);            /* the other tracks follow this one */
                sound_align(k);
                continue;
            }
            if ((set.page == PAGE_DIST && k == DIST_LEVEL)
                || (set.page == PAGE_LIVE && k == 3u && slot_is_default((uint32_t)page_slot(PAGE_LIVE, 3u)))) {
                level_knob(turn);               /* LEVEL: every line, A included, follows */
                level_align();
                continue;
            }
            if (set.page == PAGE_DIST && dist_line()) {
                dist_align(k, dist_knob(k, turn));   /* DIST: every synth line and A follow */
                continue;
            }
            if (set.page == PAGE_MOVE && dist_line()) {
                move_align(k, move_knob(k, turn));   /* MOVE: every synth line and A follow */
                continue;
            }
            if (page_slot(set.page, k) >= 0 && map_align((uint32_t)page_slot(set.page, k), turn)) {
                continue;
            }
        }
        if (set.page == PAGE_SOUND && set.controller) {
            controller_knob(k, turn);
        } else if (set.page == PAGE_SOUND) {
            sound_knob(k, turn);
        } else if (set.page == PAGE_SETUP) {
            setup_knob(k, turn);
        } else if (page_slot(set.page, k) >= 0 && (set.page == PAGE_USER || set.page == PAGE_EQ
                                                   || !slot_is_default((uint32_t)page_slot(set.page, k)))) {
            map_turn((uint32_t)page_slot(set.page, k), turn);   /* a knob MAP CONTROL changed (EQ, USER: always) */
        } else if (set.page == PAGE_MACRO) {
            macro_knob(k, turn);
        } else if (set.page == PAGE_DRUM) {
            drum_eq_knob(k, turn);
        } else if (set.page == PAGE_DIST) {
            dist_knob(k, turn);
        } else if (set.page == PAGE_MOVE) {
            move_knob(k, turn);
        } else {
            live_knob(k, turn);
        }
    }
}

/* ------------------------------------------------------------ key pressure */

/* The hardest-pressed held note key is the aftertouch of the selected track
 * (and goes out as MIDI channel pressure). Sent only when it moves. */
static void scan_pressure(uint32_t keys)
{
    uint32_t most = 0;
    for (uint32_t k = 0; k < NKEYS; k++) {
        if ((keys >> k) & 1u && ui.key_role[k] == KEY_NOTE) {
            uint32_t p = touch_pressure(k);
            most = p > most ? p : most;
        }
    }
    int32_t moved = (int32_t)most - (int32_t)ui.pressure_sent;
    if (moved > 2 || moved < -2 || (most == 0u && ui.pressure_sent != 0u)) {
        ui.pressure_sent = (uint8_t)most;
        if (!set.controller) {
            push_event(EV_PRESSURE, ui.on_a ? T_LIVE : mirror.track, 0, 0, 0, (float)most * (1.0f / 127.0f));
        }
        midi_out_pressure(mirror.track, most);
    }
}

/* ------------------------------------------------------------ lights */

/* Two levels: dim = this key or button does something now, lit = it is on (selected, running). While a layer button is
 * held, the white keys show what the layer offers. A latched perform effect blinks (it runs without a hand on it). */

static uint32_t white_mask(int from, int to)
{
    uint32_t m = 0;
    for (int w = from; w < to; w++) {
        m |= 1u << WHITE_KEY[w];
    }
    return m;
}

/* the keys that, under the layer held, are valid on release (the button let go first takes them): pink on a screen
 * keyboard */
static uint32_t keys_armable(uint32_t buttons)
{
    if (button_held(buttons, B_GLO)) {
        return white_mask(0, 16);
    }
    if (button_held(buttons, B_SAVE)) {         /* (the LOAD keys show what they hold instead: violet or grey) */
        return white_mask(OLS_USER_SOUNDS, 2 * OLS_USER_SOUNDS) | (1u << KEY_SAVE_ALL);
    }
    if (button_held(buttons, B_ARP)) {
        return ui.on_a ? 0u : white_mask(0, ARP_KEYS);
    }
    if (button_held(buttons, BTN_PERFORM)) {
        return ui.on_a ? 0u : white_mask(0, 5);   /* the loops (the effects act at once) */
    }
    if (button_held(buttons, BTN_TRACKS)) {
        return white_mask(SEL_EDIT_FIRST, SEL_EDIT_FIRST + 3) | white_mask(SEL_EUCLID_FIRST, 16) | 1u << KEY_AVOL
               | 1u << KEY_SEL_CLEAR;
    }
    if (button_held(buttons, B_HOME)) {
        return white_mask(0, HOME_METRO + 1) | HOME_SETUP_KEYS | HOME_SHOW_KEYS | white_mask(HOME_CLOCK_IN, 16);
    }
    if (button_held(buttons, BTN_PAGES)) {
        return 1u << BLACK_KEY[2] | (APP_WHEEL ? 1u << BLACK_KEY[0] : 0u);   /* (the pages: at once) */
    }
    return 0;
}

/* the buttons that hold a layer on the keys */
#define LAYER_BUTTONS_ALL ((1u << B_ARP) | (1u << B_GLO) | (1u << BTN_PERFORM) | (1u << BTN_TRACKS) | (1u << B_SAVE) \
                           | (1u << B_HOME) | (1u << BTN_PAGES))

/* the keys' lights: lit, dim (it does something now), and which of them blink (*blink, may be 0) */
static void key_lights(uint32_t keys, uint32_t buttons, uint32_t *lit, uint32_t *dim, uint32_t *blink_mask)
{
    uint32_t no_blink;
    uint32_t *bl = blink_mask ? blink_mask : &no_blink;
    *bl = 0;
    ui.keys_conf = 0;
    *lit = keys;
    *dim = 0;
    if (button_held(buttons, B_GLO)) {
        *dim = white_mask(0, 16);
        for (int s = 0; s < 8; s++) {
            if (live.scene[s].valid) {
                *lit |= 1u << WHITE_KEY[s];
            }
        }
    } else if (button_held(buttons, BTN_TRACKS)) {
        int all_out = 1, fast = (plat_ms() / 125u) & 1u;
        *dim = (white_mask(0, 16) & ~(1u << WHITE_KEY[SEL_EDIT_FIRST + 3])) | (1u << KEY_MUTE_ALL) | (1u << KEY_AVOL)
               | (1u << KEY_SEL_CLEAR);
        for (int t = 0; t < TRACKS; t++) {      /* a track playing: lit; muted: off; unmuted, waiting for the next
                                                 * bar: fast blink */
            if (!live.track[t].mute) {
                *lit |= 1u << WHITE_KEY[t];
                all_out = 0;
            } else if (live.track[t].unmute_bar) {
                *lit |= (uint32_t)fast << WHITE_KEY[t];
                *bl |= 1u << WHITE_KEY[t];
                all_out = 0;
            }
        }
        if (all_out) {                          /* MUTE ALL: lit, fast blink while every track is out */
            *lit |= (uint32_t)fast << KEY_MUTE_ALL;
            *bl |= 1u << KEY_MUTE_ALL;
        } else {
            *lit |= 1u << KEY_MUTE_ALL;
        }
        if (avol.on) {                          /* A VOL running: lit */
            *lit |= 1u << KEY_AVOL;
        }
        if (!ui.on_a) {
            *lit |= 1u << KEY_SEL_LEDIT;        /* LOOP EDIT: acts at once (violet) */
        }
        if (mute_others_on()) {
            *lit |= 1u << WHITE_KEY[4];         /* MUTE OTHERS: the selected track plays alone */
        }
        *dim |= 1u << KEY_SEL_UNMUTE;
        *lit |= (set.quant & UNMUTE_LOOP_BIT) ? 1u << KEY_SEL_UNMUTE : 0u;   /* UNMUTE ON LOOP: lit */
    } else if (button_held(buttons, BTN_PERFORM)) {
        int blink = (plat_ms() / 125u) & 1u;
        *dim = white_mask(0, FX_KEYS);
        for (int w = 0; w < FX_ALL; w++) {
            uint32_t key = 1u << WHITE_KEY[w < FX_KEYS ? w : 4];   /* (LOOP 1/32: on LOOP 1/16's key) */
            if (ui.fx_on[w] && (!ui.fx_latched[w] || blink)) {
                *lit |= key;
            }
            if (ui.fx_on[w] && ui.fx_latched[w]) {
                *bl |= key;
            }
        }
    } else if (button_held(buttons, B_HOME)) {
        /* PANIC, RESTART, STOP and the three set-up screens (SOUNDS, LOOP EDIT, OPTIONS: blue on a screen keyboard)
         * offered (dim) */
        ui.keys_conf = HOME_SETUP_KEYS;
        *dim = white_mask(0, HOME_METRO + 1) | ui.keys_conf | HOME_SHOW_KEYS | white_mask(HOME_CLOCK_IN, 16);   /* (the quick settings and
                                                 * the metronome: lit on) */
        *lit |= fade_state ? white_mask(HOME_FADE_IN, HOME_FADE_OUT + 1) : 0u;     /* a fade, a riser running: lit */
        *lit |= riser_on ? white_mask(HOME_RISER4, HOME_RISER8 + 1) : 0u;
        *lit |= live.metronome ? 1u << WHITE_KEY[HOME_METRO] : 0u;
        *lit |= (live.clock.external ? 1u << WHITE_KEY[HOME_CLOCK_IN] : 0u)
                | (live.send_clock ? 1u << WHITE_KEY[HOME_CLOCK_OUT] : 0u)
                | (set.controller ? 1u << WHITE_KEY[HOME_FULL_MIDI] : 0u)
                | 1u << WHITE_KEY[set.drum_map == DRUM_MAP_GM ? HOME_DRUMS_GM : HOME_DRUMS_ORIGINAL];
    } else if (button_held(buttons, B_REC) && !ui.on_a) {   /* REC held: the leftmost white key RESETs the track */
        *dim = white_mask(0, 1);
    } else if (button_held(buttons, BTN_PAGES)) {
        *dim = white_mask(0, FX_PAGE_KEYS) | 1u << BLACK_KEY[2] | (APP_WHEEL ? 1u << BLACK_KEY[0] : 0u);
                                                 /* the pages (the one shown: lit), FX RESET, the wheel */
        for (int w = 0; w < FX_PAGE_KEYS; w++) {
            *lit |= fx_page_of(w) == set.page ? 1u << WHITE_KEY[w] : 0u;
        }
        if (APP_WHEEL && set.wheel_pan) {
            *lit |= 1u << BLACK_KEY[0];         /* the wheel pans */
        }
    } else if (button_held(buttons, B_SAVE)) {  /* SAVE + key 1-8 LOAD USER 1-8 (lit: one to load), 9-16 SAVE (lit:
                                                 * one there already), 6th black SAVE ALL (blinking: something to save) */
        *dim = white_mask(OLS_USER_SOUNDS, 2 * OLS_USER_SOUNDS) | (1u << KEY_SAVE_ALL);
        for (int u = 0; u < OLS_USER_SOUNDS; u++) {
            if (user_sounds[u].valid) {
                *lit |= 1u << WHITE_KEY[u] | 1u << WHITE_KEY[OLS_USER_SOUNDS + u];
            }
        }
        if (set_dirty || live.changes != saved_changes) {
            *lit |= (uint32_t)((plat_ms() / 125u) & 1u) << KEY_SAVE_ALL;
            *bl |= 1u << KEY_SAVE_ALL;
        }
    } else if (button_held(buttons, B_ARP)) {
        *dim = white_mask(0, ARP_KEYS);
        if (!ui.on_a) {                         /* MOTION CLEAR (the 1st black key): acts at once; lit (violet) while
                                                 * the track's motion lane plays */
            *dim |= 1u << BLACK_KEY[0];
            *lit |= live.track[mirror.track].motion_on ? 1u << BLACK_KEY[0] : 0u;
        }
    } else if (!ui.on_a && live.track[mirror.track].kind == OLS_KIND_DRUM) {
        /* a drum track: kicks (C) and open hats (A#) blink every half second, snares (D, E) and the closed hat
         * (F#) lit */
        int blink = (plat_ms() / 500u) & 1u;
        for (uint32_t k = 0; k < NKEYS; k++) {
            uint32_t n = drum_key_note((uint32_t)(FIRST_KEY_NOTE + (int32_t)k + 12 * *line_octave()));
            if (n == 36u || n == 46u) {
                *bl |= 1u << k;
            }
            if (((n == 36u || n == 46u) && blink) || n == 38u || n == 40u || n == 42u) {
                *lit |= 1u << k;
            }
        }
    }
}

static uint32_t button_lit(uint32_t buttons)
{
    uint32_t lit = buttons | (1u << BTN_PAGES) | (1u << BTN_TRACKS) | (1u << BTN_PERFORM);   /* FX, SEL and SEQ
                                                 * always lit (SAVE no longer lit for something to save: SAVE + the
                                                 * SAVE ALL key blinks then) */
    if (settings_saving()) {
        lit = (plat_ms() / 125u) & 1u ? lit | (1u << B_SAVE) : lit & ~(1u << B_SAVE);   /* saving: SAVE blinks */
    }
    if (live.clock.running) {
        lit |= 1u << B_PLAY;
        lit |= 1u << B_EDIT;                    /* playing: EDIT (CAPTURE) offered */
    }
    if (ui.cap_armed) {                         /* a loop take armed or running: EDIT blinks fast */
        lit = (plat_ms() / 125u) & 1u ? lit | (1u << B_EDIT) : lit & ~(1u << B_EDIT);
    }
    if (live.recording) {
        lit |= 1u << B_REC;
        lit = (plat_ms() / 200u) & 1u ? lit | (1u << B_EDIT) : lit & ~(1u << B_EDIT);   /* recording: EDIT blinks
                                                 * (slow enough for every target's LEDs: the SMK-37's GLOBE) */
    }
    if (ui.on_a) {
        lit |= 1u << BTN_VALIDATE;              /* on A, SEL held + SELECT then let go swaps A with a track */
    }
    if (ui.pend_sound >= 0) {                   /* a sound waits for SEL: SEL blinks fast (taken: back to normal) */
        lit = (plat_ms() / 125u) & 1u ? lit | (1u << BTN_VALIDATE) : lit & ~(1u << BTN_VALIDATE);
    }
    if (!ui.on_a && (ols_live_can_undo_track(&live, mirror.track) || swap_undoable(0))) {
        lit |= 1u << B_ENV;                     /* something to undo: ENV lit; to redo: LFO lit */
    }
    if (!ui.on_a && (ols_live_can_redo_track(&live, mirror.track) || swap_undoable(1))) {
        lit |= 1u << B_LFO;
    }
    if (ui.on_a && set.arp_mode != ARP_OFF) {
        lit |= 1u << B_ARP;                     /* A arpeggiates */
    }
    for (int w = 0; w < FX_ALL; w++) {
        if (ui.fx_on[w] && PERFORM_KEY[w].type == FX_LOOP) {
            lit = (plat_ms() / 60u) & 1u ? lit | (1u << BTN_PERFORM) : lit & ~(1u << BTN_PERFORM);
            break;                                /* a loop runs: SEQ flickers fast */
        }
        if (ui.fx_latched[w]) {                 /* something latched: SEQ (perform) blinks */
            lit = (plat_ms() / 125u) & 1u ? lit | (1u << BTN_PERFORM) : lit & ~(1u << BTN_PERFORM);
            break;
        }
    }
    return lit;
}

static uint32_t button_dim(void)
{
    uint32_t dim = (1u << B_ARP) | (1u << B_GLO) | (1u << BTN_PERFORM) | (1u << BTN_TRACKS) | (1u << BTN_PAGES) | (1u << B_PLAY)
                   | (1u << B_REC) | (1u << B_EDIT) | (1u << B_OCTDN) | (1u << B_OCTUP) | (1u << B_HOME) | (1u << B_SAVE);
    return dim;
}

static void show_lights(uint32_t keys, uint32_t buttons)
{
    uint32_t lit_k, dim_k, lit_b = button_lit(buttons), dim_b = button_dim() & ~lit_b;
    int loop = running_loop();
    if (loop >= 0) {                            /* a loop runs: OCT- / OCT+ = longer / shorter, lit when they can */
        uint32_t oct = (1u << B_OCTDN) | (1u << B_OCTUP);
        lit_b &= ~oct;
        dim_b &= ~oct;
        lit_b |= (loop_step(loop, -1) >= 0 ? 1u << B_OCTDN : 0u) | (loop_step(loop, 1) >= 0 ? 1u << B_OCTUP : 0u);
    } else if (slicer_key() >= 0) {             /* the slicer: OCT- / OCT+ = longer / shorter slices, lit when they can */
        uint32_t oct = (1u << B_OCTDN) | (1u << B_OCTUP);
        lit_b &= ~oct;
        dim_b &= ~oct;
        lit_b |= (slice_step(-1) >= 0 ? 1u << B_OCTDN : 0u) | (slice_step(1) >= 0 ? 1u << B_OCTUP : 0u);
    }
    uint32_t play = 1u << B_PLAY;
    key_lights(keys, buttons, &lit_k, &dim_k, 0);
    if (!live.recording) {                      /* PLAY green; red while recording */
        lit_b = (lit_b & ~play) | (lit_b & play ? LED_PLAY_GREEN : 0u);
        dim_b = (dim_b & ~play) | (dim_b & play ? LED_PLAY_GREEN : 0u);
    }
    plat_play_red(live.recording);
    plat_lights(lit_b, lit_k, dim_b, dim_k & ~lit_k, 1);
#ifdef APP_DIM_LEVELS
    plat_dim_ns(4000u);                         /* offered, not on: the dim level, steady (no breathing); on: lit;
                                                 * a few blink fast (MUTE ALL...) */
    plat_lights_mid(0, 0);
#endif
}

/* ------------------------------------------------------------ all inputs */

static void input(void)
{
    if (map_is_open()) {                    /* MAP / OPTION CONTROL take the buttons and encoders */
        map_input();
        return;
    }
    if (sedit_is_open()) {                  /* SOUND EDIT too */
        sedit_input();
        return;
    }
    if (ledit_is_open()) {                  /* and LOOP EDIT */
        ledit_input();
        return;
    }
    if (srec_is_open()) {                   /* and STEP REC */
        srec_input();
        return;
    }
    if (fav_is_open()) {                    /* and SOUNDS */
        fav_input();
        return;
    }
    uint32_t buttons = plat_buttons();

    touch_poll();                           /* key velocity sensing (lib/touch.h) */
    uint32_t keys = touch_keys();

    if (ui.help && (buttons & ~ui.buttons & (1u << B_SEL))) {
        ui.help = 0;                            /* SEL on the help pages: no help at start from now on (OPTION CONTROL:
                                                 * HELP AT START brings it back) */
        set.no_help = 1;
        settings_keep();
        ui.help_sel = 1;
        app_say("HELP AT START", "OFF");
        ui.msg_until = plat_ms() + 1500u;
    } else if (ui.help && (buttons & ~ui.buttons)) {
        ui.help = 0;                            /* another button closes the help pages, and does its job */
    }
    if (ui.help_sel) {                          /* (that SEL press: no tracks layer, nothing on release) */
        if (buttons & (1u << B_SEL)) {
            buttons &= ~(1u << B_SEL);
        } else {
            ui.help_sel = 0;
        }
    }
    scan_buttons(buttons);
    avol_tick();
    scan_keys(keys, buttons);
    scan_pressure(keys);
    scan_track_encoder(buttons);
    scan_tempo_encoder(buttons);
    scan_preset_encoder(buttons);
    motion_tick(buttons);
    if ((set.page == PAGE_DRUM && !drum_line()) || ((set.page == PAGE_DIST || set.page == PAGE_MOVE) && !dist_line())) {
        set.page = PAGE_SOUND;                  /* DRUM EQ on a synth line or A, DIST / MOVE on a drum line: back to SOUND */
        ui.redraw = 1;
    }
    scan_knobs();

    /* a layer button held: what its keys last said stays on top until the button is let go or another comes */
    if (ui.msg_until && plat_ms() < ui.msg_until && ui.msg_style != MSG_TAKEN && ui.msg_style != MSG_NOT_TAKEN
        && (buttons & ((1u << B_ARP) | (1u << BTN_PERFORM) | (1u << B_GLO) | (1u << B_HOME) | (1u << BTN_PAGES)
                       | (1u << BTN_TRACKS) | (1u << B_SAVE)))
        && ui.msg_until - plat_ms() < 400u) {
        ui.msg_until = plat_ms() + 400u;
    }

    if (keys != ui.keys || buttons != ui.buttons) {
        ui.redraw = 1;
        ui.activity = 1;
    }
    ui.keys = keys;
    ui.buttons = buttons;

    show_lights(keys, buttons);
}
