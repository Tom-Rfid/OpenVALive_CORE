/*
 * OpenVALive app, entry points (the platform contract: openvalive_app.h and fm1-base's plat.h).
 *
 * The app is built as ONE unit ("unity build"): the platform (fm1-base's device/unity.c, its simulator, or a
 * target's own, like the SMK-37's) includes the target's app.c, which includes this file, after the platform.
 * This file in turn includes the app's parts below, in order.
 *
 *   src/app_state.c     shared state (4 engines, Live Core, event queue, settings, UI)
 *   src/app_audio.c     audio interrupt: events, MIDI in, Live Core rendering, output
 *   src/app_events.c    UI -> audio events, USB-MIDI out
 *   src/app_settings.c  load / save in flash (settings + the live set)
 *   src/app_version.c   the version as text (V_0.0.03)
 *   src/ui_text.c       text helpers, on-screen messages
 *   src/ui_input.c      keys, buttons, encoders
 *   src/control_map.c   MAP CONTROL (pages, knobs of MACRO LIVE EQ USER, faders, wheels), OPTION CONTROL
 *   src/sound_edit.c    SOUND EDIT: every parameter of the selected track's sound (the modulation matrix too)
 *   src/ui_draw.c       screen
 *   src/splash.c        the boot screen (logo and version), for a target that defines APP_SPLASH
 *   src/dev_sounds.c    the browser emulator's dev sounds from the sound lab (PLAT_WEB with OLS_DEV_SOUNDS only)
 *
 * The DSP and the Live Core (core/) are compiled separately at -O2: see ols_dsp.c.
 */
#include "ols_config.h"
#include "fastmath.h"
#include "../core/engines/va/engine_va.h"
#include "../core/engines/drum/engine_drum.h"
#include "../core/engines/bank.h"
#include "../core/live/midi_in.h"
#include "../core/live/event_queue.h"
#include "../core/live/live.h"
#include "../core/live/project.h"
#include "../core/dsp/eq3.h"

#include "src/app_state.c"
#ifdef APP_CLIPS
#include "src/clips.c"
#endif
#include "src/app_audio.c"
#include "src/app_events.c"
#include "src/app_settings.c"
#include "src/app_version.c"
#include "src/ui_text.c"
#include "src/ui_input.c"
#include "src/control_map.c"
#include "src/sound_edit.c"
#include "src/loop_edit.c"
#include "src/step_rec.c"
#include "src/sound_fav.c"
#include "src/ui_draw.c"
#include "src/splash.c"
#if defined(PLAT_WEB) && defined(OLS_DEV_SOUNDS)
#include "src/dev_sounds.c"             /* the browser emulator's dev sounds (the sound lab) */
#endif

/* Boot: four engines, the Live Core, MIDI mapping, the saved live set. Audio is not running yet. */
void app_init(void)
{
    ols_engine_t engines[TRACKS];

    evq_init(&evq);
    for (int t = 0; t < TRACKS; t++) {
        engine_va_init(&va[t], delay_buf[t], DELAY_LEN);
        engine_va_set_voice_limit(&va[t], VOICE_LIMIT[t]);
        engine_drum_init(&drum[t]);
        slots[t].va = &va[t];
        slots[t].drum = &drum[t];
        engines[t] = ols_slot_engine(&slots[t], OLS_KIND_VA);
    }
    ols_live_init(&live, engines, TRACKS, DSP_SR_F);
    live.project_tag = app_build_tag();          /* (saved in the live set: a set of another build reloads its sounds) */
    ols_bank_attach(&live, slots);
    live.duck_kind = OLS_KIND_DRUM;               /* PUMP: the drum track ducks the others */
    for (int t = 0; t < TRACKS; t++) {
        ols_bank_select(&live, slots, t, DEFAULT_SOUND[t]);   /* the band: keys, bass, lead, drums */
        engine_va_set_voice_limit(&va[t], VOICE_LIMIT[t]);
    }
    ols_live_set_midi_out(&live, usb_midi_out, 0);
    engine_va_init(&lv, 0, 0);                    /* A's voice: no delay */
    engine_drum_init(&lv_drum);                   /* A's drum kit, when it plays one */
    arp.rng = 0x1234567u;

    /* MIDI in plays the selected track (recorded and captured like the keys); clock follows */
    static ols_engine_t live_input;
    live_input = ols_live_input(&live);
    midi_in_init(&midi, &live_input, MIDI_OMNI);
    midi_in_on_realtime(&midi, ols_live_midi_realtime, &live);
    midi_in_on_program(&midi, ols_live_midi_program, &live);  /* program change n = scene n + 1 */
#if APP_SPEAKER
    svf_set(&speaker_cut[0], 130.0f, 0.0f);
    svf_set(&speaker_cut[1], 130.0f, 0.0f);
    svf_set(&bass_lows, 150.0f, 0.0f);            /* SPEAKER BASS: the lows it takes */
    svf_set(&bass_harm, 160.0f, 0.0f);            /* and the harmonics it gives, above the speaker's cut */
#endif
    midi_in_map_cc(&midi, 74, VA_P_CUTOFF);       /* standard "brightness" */
    midi_in_map_cc(&midi, 71, VA_P_RESO);         /* standard "timbre/harmonic" */
    midi_in_map_cc(&midi, 73, VA_P_A_ATTACK);
    midi_in_map_cc(&midi, 72, VA_P_A_RELEASE);
    midi_in_map_cc(&midi, 5, VA_P_GLIDE);
    midi_in_map_cc(&midi, 1, VA_P_LFO1_PITCH);    /* mod wheel = vibrato */
    midi_in_map_cc(&midi, 93, VA_P_CHORUS_MIX);
    midi_in_map_cc(&midi, 94, VA_P_DELAY_MIX);

    ui_started = 0;
    settings_load();
    apply_midi_channel();
    apply_clock_settings();
    set_master_cap(set.max_vol);                  /* MAX VOLUME, before the audio starts */
    set_output();                                 /* LIMITER, SPEAKER BASS (the targets that have them) */
    live.quantize = quant_mode();                 /* (OPTION CONTROL's, kept with the settings) */
    live.quant_force = quant_force();
    live.unmute_loop = (uint8_t)((set.quant & UNMUTE_LOOP_BIT) != 0u);   /* (SEL + the 2nd black key, kept with them) */
    live_voice_sound(set.live_sound);             /* audio not running yet: straight in */
#ifdef APP_CLIPS
    engine_drum_init(&pad_drum);                  /* the pads' drum kit */
    engine_drum_load_kit(&pad_drum, (dr_kit_t)set.pad_kit);
#endif
    ui.pend_sound = -1;
    ui.force = FORCE_DEFAULT;                     /* the creative gestures at 50 %, whatever the touch */
    arp_mode = set.arp_mode;
    ui.lv_level = 1.0f;
}

/* The UI's copies of the Live Core's settings, from the Live Core itself. */
static void sync_mirror(void)
{
    mirror.track = live.current;
    mirror.bpm = live.clock.bpm;
    mirror.quantize = live.quantize;
    mirror.quant_force = live.quant_force;
    mirror.clock_in = live.clock.external;
    mirror.clock_out = live.send_clock;
    ui.metronome = live.metronome;
    for (int t = 0; t < TRACKS; t++) {
        for (int m = 0; m < KNOB_COUNT; m++) {
            ui.macro[t][m] = live.macro[t][m];
        }
    }
    ui.pump = live.pump;
    ui.xfade = 0;
    for (uint8_t i = 0; i < 4u; i++) {
        if (XFADE_BARS[i] == live.xfade_bars) {
            ui.xfade = i;
        }
    }
    resync_shadow();
}

/* The first screen, after the splash. */
void app_ui_init(void)
{
    touch_on(1);                                  /* key velocity sensing on */
    if (!ui_started) {
        ui.splash_until = plat_ms() + 3000u;      /* the boot screen stays 3 s more, unless a hand moves */
        ui.help = !set.no_help;                   /* then the help pages, until a button (not SEL) or a knob */
    } else {
        lcd_fill(0, 0, 240, 240, C_BLACK);
    }
    /* the saved set: applied now, or skipped if HOME is held (safe start) */
    if (!ui_started) {
        ui_started = 1;
        if (project_pending == 2u && (plat_buttons() & (1u << B_HOME))) {
            project_pending = 0;
            app_say("SAFE START", "SET NOT LOADED");
            autosave_off = 1;                     /* (the set in the flash stays until SAVE ALL) */
        } else if (project_pending == 2u) {
            project_pending = 1;                  /* the audio side loads it at its next block */
            ui.sync_after_load = 1;               /* app_frame catches the UI up once it is in */
        }
    }
    sync_mirror();
    ui.redraw = 1;
}

/* Main loop, about 60 times a second. */
void app_frame(void)
{
    uint32_t now = plat_ms();

#if APP_SPEAKER
    on_speaker = plat_headphones() == 0;          /* 1: nothing in the jack, the speaker plays */
#endif
    if (ui.sync_after_load && project_pending == 0u) {
        ui.sync_after_load = 0;
        int other = live.project_tag_read != live.project_tag;   /* the set came from another firmware: its tracks
                                                 * kept that one's sounds; each takes its sound as this one has it (the
                                                 * loops and scenes stay). A track whose engine is not its sound's
                                                 * ("ACID" playing drums): the same */
        static uint8_t checked;                 /* (once: the second pass only catches the UI up) */
        int reload = 0;
        for (int t = 0; t < TRACKS && !checked; t++) {
            int s = set.preset[t];
            int kind = s >= OLS_SOUND_FIRST_USER ? (int)user_sounds[s - OLS_SOUND_FIRST_USER].kind : ols_sound_kind(s);
            if (other || live.track[t].kind != (uint8_t)kind) {
                send_preset((uint8_t)t, set.preset[t]);
                reload = 1;
            }
        }
        checked = 1;
        live.project_tag_read = live.project_tag;
        if (reload) {
            ui.turned_at = 0;
            ui.sync_after_load = 1;             /* (caught up again once the sounds are in: next frame) */
        } else {
            sync_mirror();
        }
        ui.redraw = 1;
    }
    ui.activity = 0;
    input();
    keep_tick();                                  /* (a setting kept at once whose write was refused: again) */
    if (settings_save_tick() && !(saving.quiet && saving.ok)) {   /* SAVE ended (it goes in steps; by itself:
                                                 * said only if it failed) */
        app_say(saving.ok ? "SAVED" : "SAVE", saving.ok ? "LIVE SET" : "FAILED");
        if (saving.ok) {
            ui.msg_style = MSG_TAKEN;
        }
    }
    autosave_tick(now, ui.activity);
    if (ui.splash_until) {                        /* the boot screen: until its time, or the first touch */
        ui.touched |= ui.activity;
        if (now < ui.splash_until && (!ui.touched || ui.splash_until - now > 2500u)) {   /* (the first 0.5 s: noise;
                                                 * a touch then still ends it right after) */
            return;
        }
        if (ui.touched) {
            ui.help = 0;                          /* the boot screen cut short: no help either (it is for a quiet start) */
        }
        ui.splash_until = 0;
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui.redraw = 1;
        ui.help_since = now;
        ui.help_shown = 0;
    }
    if (ui.help && now - ui.help_since >= 6u * 3000u) {
        ui.help = 0;                              /* three times round (six pages): they go by themselves */
    }
    if (ui.help) {                                /* the help pages: one every 3 s, until a button or a knob */
        help_draw(now);
        return;
    }
    if (ui.help_shown) {                          /* (just closed) */
        ui.help_shown = 0;
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui.redraw = 1;
    }

    if (ann_on() && ann_where()) {                /* a screen reader asks where we are */
        ann_say(APP_NAME, 0, ANN_NOW);
    }
    ann_tick(now);

    if (ui.msg_until && now >= ui.msg_until) {    /* the message has expired */
        ui.msg_until = 0;
        ui.redraw = 1;
    }

    if (map_is_open()) {                          /* MAP / OPTION CONTROL have the screen */
        map_draw();
        return;
    }
    if (sedit_is_open()) {                        /* so does SOUND EDIT */
        sedit_draw();
        return;
    }
    if (ledit_is_open()) {                        /* and LOOP EDIT */
        ledit_draw();
        return;
    }
    if (srec_is_open()) {                         /* and STEP REC */
        srec_draw();
        return;
    }
    if (fav_is_open()) {                          /* and SOUNDS */
        fav_draw();
        return;
    }
    /* redraw on change, and at least 20 times a second for the oscilloscope */
    if (ui.redraw || now - ui.last_draw >= 50u) {
        ui.redraw = 0;
        ui.last_draw = now;
        draw();
    }
}

/* Between frames: input only. */
void app_input_only(void)
{
    input();
    ui.touched |= ui.activity;                    /* (a key played between frames ends the boot screen too) */
}

#ifdef PLAT_HOST
/* Values the simulator scripts can check with "expect NAME VALUE". */
int app_expect(const char *what, int *got)
{
    const ols_track_t *tr = &live.track[live.current];
    if (!strcmp(what, "voices")) {
        *got = voices_sounding();
    } else if (!strcmp(what, "voice_limit")) {
        *got = 0;
        for (int t = 0; t < TRACKS; t++) {
            *got += va[t].voice_limit;              /* the voice budget (no longer on screen) */
        }
    } else if (!strcmp(what, "slicer")) {
        *got = slicer_on ? 2 : (live.slice_mask != 0);   /* PERFORM SLICER: 1 on a track, 2 on the whole mix (A) */
    } else if (!strcmp(what, "help")) {
        *got = ui.help;                           /* the help pages up (after the boot screen) */
    } else if (!strcmp(what, "no_help")) {
        *got = set.no_help;                       /* HELP AT START off */
    } else if (!strcmp(what, "help_page")) {
        *got = ui.help_shown;                     /* the help page drawn, 1 or 2 (0: none) */
    } else if (!strcmp(what, "cap")) {
        *got = (ui.cap_armed || ui.cap_wait) && live.el_armed && live.clock.tick >= live.el_t0;   /* the take's
                                                    * green line shown */
    } else if (!strcmp(what, "cap_armed")) {
        *got = ui.cap_armed;                      /* a LOOP REC take runs (EDIT tapped) */
    } else if (!strcmp(what, "loop_bars")) {
        *got = (int)(live.track[mirror.track].pat.length / OLS_TICKS_PER_BAR);   /* the track's loop, in bars */
    } else if (!strcmp(what, "preset")) {
        *got = set.preset[mirror.track];
    } else if (!strcmp(what, "octave")) {
        *got = set.octave[ui.on_a ? TRACKS : mirror.track];
    } else if (!strcmp(what, "unmute_loop")) {
        *got = live.unmute_loop;                /* UNMUTE ON LOOP (SEL + the 2nd black key) */
    } else if (!strcmp(what, "msg_red")) {
        *got = ui.msg_style == MSG_NOT_TAKEN && plat_ms() < ui.msg_until;   /* a gesture not taken: its name red */
    } else if (!strcmp(what, "dirty")) {
        *got = set_dirty || live.changes != saved_changes;
    } else if (!strcmp(what, "dropped")) {
        *got = (int)evq.dropped;
    } else if (!strcmp(what, "track")) {
        *got = live.current;
    } else if (!strcmp(what, "playing")) {
        *got = live.clock.running;
    } else if (!strcmp(what, "recording")) {
        *got = live.recording;
    } else if (!strcmp(what, "notes")) {
        *got = tr->pat.count;               /* notes in the selected track's loop */
    } else if (!strcmp(what, "srec")) {
        *got = srec.open ? 1 + srec.grid : 0;     /* STEP REC open (2: the beat grid) */
    } else if (!strcmp(what, "srec_cursor")) {
        *got = srec.cursor;
    } else if (!strcmp(what, "notes_t0")) {
        *got = 0;                               /* the notes starting on the loop's first step (a chord's) */
        for (uint32_t i = 0; i < tr->pat.count; i++) {
            *got += tr->pat.n[i].tick < OLS_TICKS_PER_STEP;
        }
    } else if (!strcmp(what, "len_t0")) {
        *got = tr->pat.count ? tr->pat.n[0].len : -1;   /* the first note's length, ticks */
    } else if (!strcmp(what, "bars")) {
        *got = (int)(tr->pat.length / OLS_TICKS_PER_BAR);
    } else if (!strcmp(what, "steps")) {
        *got = (int)(tr->pat.length / OLS_TICKS_PER_STEP);
    } else if (!strcmp(what, "muted")) {
        *got = (live.track[0].mute) | (live.track[1].mute << 1) | (live.track[2].mute << 2) | (live.track[3].mute << 3);
    } else if (!strcmp(what, "level")) {
        *got = (int)(ui.level[mirror.track] * 100.0f + 0.5f);   /* the selected track's level, % of unity */
    } else if (!strcmp(what, "a_level")) {
        *got = (int)(ui.lv_level * 100.0f + 0.5f);
    } else if (!strcmp(what, "avol")) {
        *got = avol.on;                         /* A VOL running */
    } else if (!strcmp(what, "scenes")) {
        int n = 0;
        for (int s = 0; s < OLS_SCENES; s++) {
            n += live.scene[s].valid;
        }
        *got = n;
    } else if (!strcmp(what, "undo")) {
        *got = ols_live_can_undo(&live);
    } else if (!strcmp(what, "undo_track")) {
        *got = ols_live_can_undo_track(&live, mirror.track);   /* the selected track's own history */
    } else if (!strcmp(what, "pending")) {
        *got = ui.pend_sound;                   /* a sound waiting for SEL, -1 none */
    } else if (!strcmp(what, "motion_on")) {
        *got = live.track[mirror.track].motion_on;   /* the selected track's motion lane plays */
    } else if (!strcmp(what, "reverb")) {
        *got = (int)((uint32_t)set.clock >> REVERB_SHIFT);   /* REVERB (OPTION CONTROL): 0 off .. 7 */
    } else if (!strcmp(what, "motion_k1")) {
        *got = motion_dst_of(0);                /* MOTION K1 (OPTION CONTROL): K1's lane destination (VA_DST_*) */
    } else if (!strcmp(what, "motion_dst")) {
        const ols_track_t *tr = &live.track[mirror.track];   /* the first lane playing: its destination (VA_DST_*) */
        uint32_t k = 0;
        while (k < OLS_MOTION_LANES - 1u && !((tr->motion_on >> k) & 1u)) {
            k++;
        }
        *got = tr->motion_dst[k];
    } else if (!strcmp(what, "motion_varied")) {   /* 1: the first lane's steps differ (more than 20 of 255 apart) */
        const ols_track_t *tr = &live.track[mirror.track];
        uint32_t k = 0;
        while (k < OLS_MOTION_LANES - 1u && !((tr->motion_on >> k) & 1u)) {
            k++;
        }
        int lo = 255, hi = 0;
        for (uint32_t s = 0; s < OLS_MOTION_STEPS; s++) {
            int v = tr->motion[k][s];
            lo = v < lo ? v : lo;
            hi = v > hi ? v : hi;
        }
        *got = hi - lo > 20;
    } else if (!strcmp(what, "force")) {
        *got = ui.force;                        /* the creative gestures' FORCE (ARP + K1): 0..100, 255 = VEL */
    } else if (!strcmp(what, "clock_in")) {
        *got = live.clock.external;             /* CLOCK IN (SEL + white key 7): 1 follows the MIDI clock */
    } else if (!strcmp(what, "clock_out")) {
        *got = live.send_clock;                 /* CLOCK OUT (SEL + white key 8) */
    } else if (!strcmp(what, "drum_map")) {
        *got = set.drum_map;                    /* DRUM_MAP_ORIGINAL 0, DRUM_MAP_GM 1 */
    } else if (!strcmp(what, "drum_key_d#")) {
        *got = drum_key_note(63);               /* D#4: the original map's chosen sound, GM's clap (39) */
    } else if (!strcmp(what, "loop")) {
        *got = running_loop();                  /* the perform key of the loop running (0 = 1 BAR .. 4 = 1/16, 16 = 1/32), -1 none */
    } else if (!strcmp(what, "swap")) {
        *got = ui.swap_undone ? -(int)ui.swap_track : (int)ui.swap_track;   /* last A swap: track + 1, < 0 undone */
    } else if (!strcmp(what, "drive_a")) {
        *got = (int)(engine_va_get_param(&lv, VA_P_DRIVE) * 100.0f + 0.5f);   /* A's DIST DRIVE, % */
    } else if (!strcmp(what, "drive_t1")) {
        *got = (int)(ui.shadow[1][VA_P_DRIVE] * 100.0f + 0.5f);               /* track 2's (a synth line) */
    } else if (!strcmp(what, "on_a")) {
        *got = ui.on_a;
    } else if (!strcmp(what, "arp_mode")) {
        *got = arp_mode;
    } else if (!strcmp(what, "note0_pitch") || !strcmp(what, "note0_step")) {
        const ols_pattern_t *p0 = &live.track[mirror.track].pat;   /* the selected track's first note */
        *got = !p0->count ? -1 : (what[6] == 'p' ? p0->n[0].note : p0->n[0].tick / 24);
    } else if (!strcmp(what, "lv_drum")) {
        *got = lv_is_drum;                      /* A plays a drum kit */
#if defined(APP_HOST_EXPECT) && !defined(PLAT_WEB)
    } else if (!strcmp(what, "lv_peak")) {
        *got = (int)(app_peak_a * 1000.0f);     /* A's loudest sample since the last look, x1000 */
        app_peak_a = 0.0f;
#endif
    } else if (!strcmp(what, "live_sound")) {
        *got = set.live_sound;
    } else if (!strcmp(what, "lv_voices")) {
        int n = 0;                              /* A's voice: notes sounding */
        for (int i = 0; i < VA_VOICES; i++) {
            n += lv.voice[i].amp.stage != ENV_IDLE;
        }
        *got = n;
    } else if (!strcmp(what, "bpm")) {
        *got = (int)(live.clock.bpm + 0.5f);
    } else if (!strcmp(what, "kind")) {
        *got = tr->kind;                    /* 0 synth, 1 drums */
    } else if (!strcmp(what, "controller")) {
        *got = set.controller;
    } else if (!strcmp(what, "held_out")) {
        *got = live.hold_mute;              /* tracks taken out by a break */
    } else if (!strcmp(what, "looping")) {
        *got = live.stutter;
    } else if (!strcmp(what, "page")) {
        *got = set.page;                        /* PAGE_*: SOUND 0 MACRO 1 LIVE 2 SETUP 3 USER 4 DRUM EQ 5 EQ 6 DIST 7 */
    } else if (!strcmp(what, "eq_bass")) {
        *got = set.eq[0];                       /* 0..255, 128 flat */
    } else if (!strcmp(what, "max_vol")) {
        *got = set.max_vol;                     /* MAX VOLUME, % (0: none) */
    } else if (!strcmp(what, "held_note")) {
        *got = -1;                              /* the note the first held key plays (SCALE LOCK, drum keys...) */
        for (uint32_t k = 0; k < NKEYS; k++) {
            if (((ui.keys >> k) & 1u) && ui.key_role[k] == KEY_NOTE) {
                *got = ui.key_note[k];
                break;
            }
        }
    } else if (!strcmp(what, "move_mix") || !strcmp(what, "move_type")) {
        uint16_t id = what[5] == 'm' ? VA_P_MOVE_MIX : VA_P_MOVE_TYPE;   /* the selected track's MOVE, % / the type */
        float v = ui.shadow[mirror.track][id];
        *got = id == VA_P_MOVE_MIX ? (int)(v * 100.0f + 0.5f) : (int)(v * (float)VA_MOVES);
    } else if (!strcmp(what, "fade")) {
        *got = fade_state;                      /* 0 none, 1 fading out, 2 fading in */
    } else if (!strcmp(what, "riser")) {
        *got = riser_on;
    } else if (!strcmp(what, "ledit_open")) {
        *got = ledit.open;
    } else if (!strcmp(what, "ledit_mode")) {
        *got = ledit.mode;                      /* 0 NOTE, 1 FINE, 2 BAR */
    } else if (!strcmp(what, "limiter")) {
        *got = (int)limiter_shown();            /* LIMITER as shown: 0 OFF, 1 0 DB .. 4 +9 DB */
    } else if (!strcmp(what, "spk_bass")) {
        *got = (int)spk_bass_shown();           /* SPEAKER BASS as shown: 0 OFF .. 3 HIGH */
    } else if (!strcmp(what, "level_min") || !strcmp(what, "level_max")) {
        float lo = ui.level[0], hi = ui.level[0];   /* the four tracks' levels, % of unity */
        for (int t = 1; t < TRACKS; t++) {
            lo = ui.level[t] < lo ? ui.level[t] : lo;
            hi = ui.level[t] > hi ? ui.level[t] : hi;
        }
        *got = (int)((what[7] == 'i' ? lo : hi) * 100.0f + 0.5f);
    } else if (!strcmp(what, "on_a")) {
        *got = ui.on_a;
    } else if (!strcmp(what, "scale")) {
        *got = set.scale;                       /* SCALE LOCK: SCALE_* (0 off) */
    } else if (!strcmp(what, "master_cap")) {
        *got = master_cap_q12;                  /* the MASTER's ceiling, Q12 (4096: none) */
    } else if (!strcmp(what, "perc_g#4")) {
        *got = drum_key_note(68);               /* G#4: PERC 3 on the FM-1 */
    } else if (!strcmp(what, "perc_g#3")) {
        *got = drum_key_note(56);
    } else if (!strcmp(what, "map_menu")) {
        *got = mapui.open ? mapui.screen : 0;   /* 1 MAP CONTROL, 2 OPTION CONTROL */
    } else if (!strcmp(what, "fav_open")) {
        *got = fav.open;
    } else if (!strcmp(what, "energy")) {
        *got = (int)(live.macro[mirror.track][OLS_MACRO_ENERGY] * 100.0f + 0.5f);
    } else if (!strcmp(what, "pump")) {
        *got = (int)(live.pump * 100.0f + 0.5f);
    } else if (!strcmp(what, "chain")) {
        *got = live.chain_on;
    } else if (!strcmp(what, "edit_open")) {
        *got = sedit_is_open();
    } else if (!strcmp(what, "edit_row")) {
        *got = sedit.row;
    } else if (!strcmp(what, "map_open")) {
        *got = map_is_open();
    } else if (!strcmp(what, "map_k1")) {
        *got = cmap.target[MAP_K1];
    } else if (!strcmp(what, "overrides")) {
        int n = 0;
        for (int i = 0; i < OLS_OVERRIDES; i++) {
            n += live.ovr[i].active;
        }
        *got = n;
    } else if (!strcmp(what, "xfade")) {
        *got = live.xfade_bars;
    } else if (!strcmp(what, "metronome")) {
        *got = live.metronome;
    } else if (!strcmp(what, "user")) {
        int n = 0;
        for (int u = 0; u < OLS_USER_SOUNDS; u++) {
            n += user_sounds[u].valid != 0u;
        }
        *got = n;                           /* user sounds kept */
    } else if (!strcmp(what, "midi_ch")) {
        *got = set.midi_ch;
    } else if (!strcmp(what, "pressure")) {
        *got = (int)(va[live.current].d.pressure * 100.0f + 0.5f);
    } else if (what[0] == 'p' && what[1] >= '0' && what[1] <= '9') {
        /* pN: parameter N of the selected track's engine x 100 */
        *got = (int)(tr->engine.api->get_param(tr->engine.ctx, (uint16_t)atoi(what + 1)) * 100.0f + 0.5f);
    } else {
        return 0;
    }
    return 1;
}
#endif
