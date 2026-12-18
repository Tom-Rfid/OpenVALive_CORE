/*
 * OpenVALive - FM-1 app: audio side (runs in the audio interrupt).
 *
 * Every 5.8 ms fm1-base asks for 256 stereo frames:
 *   1. apply the events pushed by the UI,
 *   2. read incoming MIDI (USB, TRS): notes go to the selected track, clock to the Live Core,
 *   3. render the Live Core (it cuts the block at every sequencer tick),
 *   4. convert to the codec format (Q23 in int32) and feed the oscilloscope.
 * Nothing here may block: no storage, no screen.
 */

/* ------------------------------------------------------------ A: the live voice and its arpeggiator */

/* A's sound: a synth preset, or a user sound that holds a synth (audio side, or at boot) */
static void live_voice_sound(uint32_t sound)
{
    engine_va_all_notes_off(&lv);
    ENGINE_DRUM_API.all_notes_off(&lv_drum);
    lv_is_drum = (uint8_t)live_sound_is_kit(sound);
    if (lv_is_drum) {                           /* a kit: A's drum engine, the VA silent */
        engine_drum_load_kit(&lv_drum, (dr_kit_t)(sound - OLS_SOUND_FIRST_DRUM));
        return;
    }
    if (sound >= OLS_SOUND_FIRST_USER) {
        const ols_user_sound_t *u = &user_sounds[(sound - OLS_SOUND_FIRST_USER) % OLS_USER_SOUNDS];
        if (!u->valid || u->kind != OLS_KIND_VA) {
            return;
        }
        for (uint16_t id = 0; id < ENGINE_VA_API.param_count && id < OLS_MAX_PARAMS; id++) {
            engine_va_set_param(&lv, id, (float)u->v[id] * (1.0f / 65535.0f));
        }
        engine_va_snap(&lv);
    } else if (sound < OLS_SOUND_FIRST_DRUM) {
        engine_va_load_preset(&lv, (va_preset_t)sound);
    }
    engine_va_set_voice_limit(&lv, LIVE_VOICES);
}

/* A's notes: to its kit or its synth voice */
static void a_note_on(uint8_t note, uint8_t vel)
{
    if (lv_is_drum) {
        ENGINE_DRUM_API.note_on(&lv_drum, note, vel);
    } else {
        engine_va_note_on(&lv, note, vel);
    }
}

static void a_note_off(uint8_t note)
{
    if (lv_is_drum) {
        ENGINE_DRUM_API.note_off(&lv_drum, note);
    } else {
        engine_va_note_off(&lv, note);
    }
}

static void arp_silence(void)
{
    if (arp.sounding) {
        a_note_off(arp.sounding);
        arp.sounding = 0;
    }
    arp.gate_open = 0;
}

static void arp_key_down(uint8_t note, uint8_t vel)
{
    for (uint32_t i = 0; i < arp.count; i++) {
        if (arp.note[i] == note) {
            return;
        }
    }
    if (arp.count < ARP_HELD) {
        arp.note[arp.count] = note;
        arp.vel[arp.count] = vel;
        arp.count++;
    }
    if (arp.count == 1u) {
        arp.phase = 1.0f;                       /* the first key plays at once */
        arp.pos = 0xFFu;
        arp.dir = 1;
    }
}

static void arp_key_up(uint8_t note)
{
    for (uint32_t i = 0; i < arp.count; i++) {
        if (arp.note[i] == note) {
            for (uint32_t j = i + 1u; j < arp.count; j++) {
                arp.note[j - 1u] = arp.note[j];
                arp.vel[j - 1u] = arp.vel[j];
            }
            arp.count--;
            break;
        }
    }
    if (arp.count == 0u) {
        arp_silence();
    }
}

/* the next note of the arpeggio: the held keys from low to high, in the mode's order */
static uint32_t arp_next(uint8_t *vel)
{
    uint8_t order[ARP_HELD], n = arp.count;
    for (uint32_t i = 0; i < n; i++) {              /* the held keys sorted (8 at most) */
        order[i] = (uint8_t)i;
        for (uint32_t j = i; j > 0u && arp.note[order[j]] < arp.note[order[j - 1u]]; j--) {
            uint8_t s = order[j];
            order[j] = order[j - 1u];
            order[j - 1u] = s;
        }
    }
    uint32_t p = arp.pos;
    switch (arp_mode) {
    case ARP_DOWN:
        p = p >= n ? n - 1u : (p + n - 1u) % n;
        break;
    case ARP_UPDOWN:
        if (p >= n) {
            p = 0;
            arp.dir = 1;
        } else if (n > 1u) {
            if ((arp.dir > 0 && p + 1u >= n) || (arp.dir < 0 && p == 0u)) {
                arp.dir = (int8_t)-arp.dir;
            }
            p = arp.dir > 0 ? p + 1u : p - 1u;
        }
        break;
    case ARP_RANDOM:
        arp.rng = arp.rng * 1664525u + 1013904223u;
        p = (arp.rng >> 24) % n;
        break;
    default:                                    /* UP */
        p = p >= n ? 0u : (p + 1u) % n;
        break;
    }
    arp.pos = (uint8_t)p;
    *vel = arp.vel[order[p]];
    return arp.note[order[p]];
}

/* the arpeggio over the next n samples: a note on every 16th of the tempo, held half of it */
static void arp_advance(uint32_t n)
{
    if (arp_mode == ARP_OFF || arp.count == 0u) {
        if (arp.sounding) {
            arp_silence();
        }
        return;
    }
    float step = clock_bpm(&live.clock) * (4.0f / 60.0f) / DSP_SR_F;   /* 16ths per sample */
    arp.phase += step * (float)n;
    if (arp.gate_open && arp.phase >= 0.5f && arp.phase < 1.0f) {
        arp_silence();
    }
    if (arp.phase >= 1.0f) {
        arp.phase -= arp.phase >= 2.0f ? arp.phase : 1.0f;
        arp_silence();
        uint8_t vel;
        arp.sounding = (uint8_t)arp_next(&vel);
        a_note_on(arp.sounding, vel);
        arp.gate_open = 1;
    }
}

static void live_voice_event(const ols_event_t *e)
{
    switch (e->type) {
    case EV_NOTE_ON:
        if (arp_mode != ARP_OFF) {
            arp_key_down(e->a, e->b);
        } else {
            a_note_on(e->a, e->b);
        }
        break;
    case EV_NOTE_OFF:
        arp_key_up(e->a);                       /* (harmless when the key was not arpeggiated) */
        if (arp_mode == ARP_OFF) {
            a_note_off(e->a);
        }
        break;
    case EV_PARAM:
        if (e->id < ENGINE_VA_API.param_count) {
            engine_va_set_param(&lv, e->id, e->v);
        }
        break;
    case EV_PRESSURE:
        ENGINE_VA_API.pressure(&lv, e->v);
        break;
    case EV_BEND:                               /* the pitch wheel on A (it was only for the tracks) */
        ENGINE_VA_API.pitch_bend(&lv, e->v);
        break;
    case EV_PRESET:
        if (e->b == 1u) {                       /* b = 1: keep A's sound as user sound a, with A's octave */
            if (e->a < OLS_USER_SOUNDS && !lv_is_drum) {
                ols_user_sound_t *u = &user_sounds[e->a];
                for (uint16_t id = 0; id < OLS_MAX_PARAMS; id++) {
                    float v = id < ENGINE_VA_API.param_count ? engine_va_get_param(&lv, id) : 0.0f;
                    u->v[id] = (uint16_t)(v <= 0.0f ? 0.0f : (v >= 1.0f ? 65535.0f : v * 65535.0f + 0.5f));
                }
                u->kind = OLS_KIND_VA;
                u->valid = USER_VALID((int8_t)e->v);
            }
            break;
        }
        arp.count = 0;
        arp_silence();
        live_voice_sound(e->a);
        break;
    default:
        break;
    }
}

/* A's voice into the mix, by chunks (the arpeggio's steps land within 1.5 ms) */
static void live_voice_render(uint32_t n)
{
    float g = lv_gain;
    for (uint32_t done = 0; done < n;) {
        uint32_t c = n - done < (uint32_t)OLS_RENDER_CHUNK ? n - done : (uint32_t)OLS_RENDER_CHUNK;
        arp_advance(c);
        if (lv_is_drum) {
            ENGINE_DRUM_API.render(&lv_drum, live.tmp_l, live.tmp_r, (int)c);
        } else {
            ENGINE_VA_API.render(&lv, live.tmp_l, live.tmp_r, (int)c);
        }
        for (uint32_t i = 0; i < c; i++) {
            buf_l[done + i] += live.tmp_l[i] * g;
            buf_r[done + i] += live.tmp_r[i] * g;
#if defined(APP_HOST_EXPECT) && defined(PLAT_HOST) && !defined(PLAT_WEB)
            float x = live.tmp_l[i] < 0.0f ? -live.tmp_l[i] : live.tmp_l[i];
            app_peak_a = x > app_peak_a ? x : app_peak_a;
#endif
        }
        done += c;
    }
}

/* PERFORM SLICER with A selected: the whole mix opened and shut on the clock (slice_len: 1/16 at first) (the beat when playing, the tempo when
 * stopped), each edge smoothed over ~2 ms (no click); let go, it opens back smoothly */
static void slicer_render(uint32_t n)
{
    static float g = 1.0f;
    if (!slicer_on && g > 0.999f) {
        g = 1.0f;
        return;
    }
    uint32_t tick = live.clock.running ? live.clock.tick : live.clock.free_tick;
    uint32_t len = slice_len;
    float target = (!slicer_on || (tick % len) < len / 2u) ? 1.0f : 0.05f;
    for (uint32_t i = 0; i < n; i++) {
        g += (target - g) * 0.01f;
        buf_l[i] *= g;
        buf_r[i] *= g;
    }
}

/* HOME FADE IN / FADE OUT and RISER (fade_cmd from the UI). FADE OUT: the whole mix down to silence over 8 bars
 * (a curve the ear hears as even), then STOP and the level back; FADE IN: from silence up over 4 bars. RISER: white
 * noise through a band-pass sweeping up and getting louder, to the bar line 4 or 8 bars on (from the bar it was
 * asked in): cut there, on the "1". Again while one runs: off. Times from the tempo when asked. */
static float fade_pos, fade_step;               /* 0..1 along the fade */
static uint32_t riser_left, riser_len;          /* samples */
static dsp_svf_t riser_svf;
static uint32_t riser_rng = 0x1234567u;

static uint32_t bars_samples(float bars)
{
    float bpm = live.clock.bpm > 20.0f ? live.clock.bpm : 120.0f;
    return (uint32_t)(bars * 4.0f * 60.0f / bpm * DSP_SR);
}

static void fade_take_command(void)
{
    uint8_t c = fade_cmd;
    if (c == FADE_NONE) {
        return;
    }
    fade_cmd = FADE_NONE;
    if (c == FADE_ASK_CANCEL) {
        fade_state = 0;
        riser_on = 0;
        riser_left = 0;
    } else if (c == FADE_ASK_OUT || c == FADE_ASK_IN) {
        fade_state = c == FADE_ASK_OUT ? 1u : 2u;
        fade_pos = 0.0f;
        fade_step = 1.0f / (float)bars_samples(c == FADE_ASK_OUT ? 8.0f : 4.0f);
    } else {
        uint32_t bar = 4u * OLS_PPQN, tick = live.clock.tick % bar;
        float bars = (c == FADE_ASK_RISER4 ? 4.0f : 8.0f) - (float)tick / (float)bar;
        riser_len = bars_samples(bars);
        riser_left = riser_len;
        riser_on = 1;
        svf_reset(&riser_svf);
    }
}

static void fade_render(uint32_t n)
{
    fade_take_command();
    if (riser_on) {
        if (!live.clock.running) {
            riser_on = 0;
            riser_left = 0;
        }
        for (uint32_t i = 0; i < n && riser_left; i += 32u) {   /* the filter moved every 32 samples */
            float done = 1.0f - (float)riser_left / (float)riser_len;
            svf_set(&riser_svf, 300.0f * dsp_exp2(5.0f * done), 0.6f);
            float g = 0.32f * done * done;
            for (uint32_t j = i; j < i + 32u && j < n && riser_left; j++, riser_left--) {
                float x = svf_process(&riser_svf, dsp_noise(&riser_rng), SVF_BP) * g;
                buf_l[j] += x;
                buf_r[j] += x;
            }
        }
        if (!riser_left) {
            riser_on = 0;                       /* cut on the bar line */
        }
    }
    if (!fade_state) {
        return;
    }
    for (uint32_t i = 0; i < n; i++) {
        fade_pos = fade_pos + fade_step < 1.0f ? fade_pos + fade_step : 1.0f;
        float lin = fade_state == 1u ? 1.0f - fade_pos : fade_pos;
        float g = lin * lin;                    /* (squared: an even fade to the ear) */
        buf_l[i] *= g;
        buf_r[i] *= g;
    }
    if (fade_pos >= 1.0f) {
        if (fade_state == 1u) {
            ols_live_command(&live, LIVE_STOP, 0, 0, 0.0f, 0);   /* silent: STOP now (then the level is back) */
            for (uint32_t i = 0; i < n; i++) {
                buf_l[i] = 0.0f;
                buf_r[i] = 0.0f;
            }
        }
        fade_state = 0;
    }
}

/* The master reverb (REVERB / REVERB SIZE in OPTION CONTROL): Schroeder / Freeverb style, the tracks' sum in mono
 * through four damped combs, then two all-passes each side (a little apart: the stereo), run at half the rate (the
 * buffers hold twice the time; ~7 KB of 16-bit lines) and blended back in. 0: off, no CPU (its lines cleared). */
#define REV_COMBS 4u
static const uint16_t REV_COMB_LEN[REV_COMBS] = { 558, 594, 638, 678 };   /* Freeverb's, at half rate */
static const uint16_t REV_AP_LEN[4] = { 278, 220, 290, 232 };              /* left 2, right 2 */
#define REV_TOTAL (558u + 594u + 638u + 678u + 278u + 220u + 290u + 232u)
static int16_t rev_line[REV_TOTAL] PLAT_POOL;
static struct {
    uint16_t pos[8];
    float damp_state[REV_COMBS];
    float last_l, last_r, half;
    uint8_t on, odd;
} rev;

static inline float rev_tap(uint32_t at)
{
    return (float)rev_line[at] * (1.0f / 16384.0f);
}

static inline void rev_put(uint32_t at, float v)
{
    v = v > 1.99f ? 1.99f : (v < -1.99f ? -1.99f : v);
    rev_line[at] = (int16_t)(v * 16384.0f);
}

static void reverb_render(uint32_t n)
{
    uint32_t level = (uint32_t)set.clock >> REVERB_SHIFT;
    if (level == 0u) {
        if (rev.on) {
            for (uint32_t i = 0; i < REV_TOTAL; i++) {
                rev_line[i] = 0;                /* (off: silent lines for the next time) */
            }
            for (uint32_t c = 0; c < REV_COMBS; c++) {
                rev.damp_state[c] = 0.0f;
            }
            rev.last_l = rev.last_r = 0.0f;
            rev.on = 0;
        }
        return;
    }
    rev.on = 1;
    int hall = (set.clock & REVERB_HALL_BIT) != 0u;
    float feedback = hall ? 0.93f : 0.84f, damp = hall ? 0.25f : 0.4f;
    float wet = (float)level * (1.0f / (float)REVERB_LEVELS) * 0.9f;
    for (uint32_t i = 0; i < n; i++) {
        float in = (buf_l[i] + buf_r[i]) * 0.5f;
        if (!rev.odd) {                         /* the first of a pair: kept, the network runs on the second */
            rev.half = in;
            rev.odd = 1;
            buf_l[i] += rev.last_l * wet;
            buf_r[i] += rev.last_r * wet;
            continue;
        }
        rev.odd = 0;
        float x = (rev.half + in) * 0.5f * 0.06f, sum = 0.0f;
        uint32_t base = 0;
        for (uint32_t c = 0; c < REV_COMBS; c++) {
            uint32_t at = base + rev.pos[c];
            float y = rev_tap(at);
            rev.damp_state[c] = y * (1.0f - damp) + rev.damp_state[c] * damp;
            rev_put(at, x + rev.damp_state[c] * feedback);
            sum += y;
            rev.pos[c] = (uint16_t)(rev.pos[c] + 1u >= REV_COMB_LEN[c] ? 0u : rev.pos[c] + 1u);
            base += REV_COMB_LEN[c];
        }
        float side[2] = { sum, sum };
        for (uint32_t a = 0; a < 4u; a++) {
            uint32_t at = base + rev.pos[REV_COMBS + a];
            float b = rev_tap(at), v = side[a >> 1];
            side[a >> 1] = b - v;
            rev_put(at, v + b * 0.5f);
            rev.pos[REV_COMBS + a] = (uint16_t)(rev.pos[REV_COMBS + a] + 1u >= REV_AP_LEN[a] ? 0u
                                                : rev.pos[REV_COMBS + a] + 1u);
            base += REV_AP_LEN[a];
        }
        float l = (rev.last_l + side[0]) * 0.5f, r = (rev.last_r + side[1]) * 0.5f;   /* (between the two: smooth) */
        buf_l[i] += l * wet;
        buf_r[i] += r * wet;
        rev.last_l = side[0];
        rev.last_r = side[1];
    }
}

/* The master EQ (EQ page): the knobs are bytes of the settings the UI writes (one store each, no tearing); the
 * filters follow when one moves (control rate), and cost nothing while all is flat. */
static eq3_t master_eq = { .flat = 1 };
static uint8_t eq_applied[EQ_BANDS] = { 128, 128, 128, 128 };

static void master_eq_render(uint32_t n)
{
    int moved = 0;
    for (uint32_t b = 0; b < EQ_BANDS; b++) {
        moved |= set.eq[b] != eq_applied[b];
        eq_applied[b] = set.eq[b];
    }
    if (moved) {
        eq3_set(&master_eq, (float)eq_applied[0] * (1.0f / 255.0f), (float)eq_applied[1] * (1.0f / 255.0f),
                (float)eq_applied[2] * (1.0f / 255.0f), (float)eq_applied[3] * (1.0f / 255.0f), (float)DSP_SAMPLE_RATE);
    }
    eq3_process(&master_eq, buf_l, buf_r, n);
}

/* A <-> a synth track: every parameter of the two sounds (filter, envelopes, delay, chorus...) changes place */
static void swap_with_a(int t)
{
    if (t < 0 || t >= TRACKS || live.track[t].kind != OLS_KIND_VA || lv_is_drum) {
        return;
    }
    arp_silence();
    engine_va_all_notes_off(&lv);
    engine_va_all_notes_off(&va[t]);
    for (uint16_t id = 0; id < ENGINE_VA_API.param_count && id < OLS_MAX_PARAMS; id++) {
        float a = engine_va_get_param(&lv, id);
        engine_va_set_param(&lv, id, engine_va_get_param(&va[t], id));
        engine_va_set_param(&va[t], id, a);
    }
    engine_va_snap(&lv);
    engine_va_snap(&va[t]);
    engine_va_set_voice_limit(&lv, LIVE_VOICES);
    engine_va_set_voice_limit(&va[t], VOICE_LIMIT[t]);
}

static void apply_event(const ols_event_t *e)
{
#ifdef APP_CLIPS
    if (e->type == EV_CLIP) {
        clip_event(e);
        return;
    }
    if (e->type == EV_NOTE_ON || e->type == EV_NOTE_OFF) {    /* a take listens to its line */
        clip_note_seen(e->target, e->a, e->type == EV_NOTE_ON ? e->b : 0u);
    }
#endif
    if (e->target == T_LIVE) {
        live_voice_event(e);
        return;
    }
#ifdef APP_CLIPS
    if (e->target == T_PADS) {
        pad_drum_event(e);
        return;
    }
    if (e->type == EV_ALL_OFF) {
        ENGINE_DRUM_API.all_notes_off(&pad_drum);
    }
#endif
    if (e->type == EV_ALL_OFF) {                /* panic: A too */
        arp.count = 0;
        arp_silence();
        engine_va_all_notes_off(&lv);
        ENGINE_DRUM_API.all_notes_off(&lv_drum);
    }
    if (e->type == EV_PRESET) {
        /* sounds belong to the bank (synth presets, drum kits, user sounds), not to the Live Core.
         * b = 1: keep the track's sound as user sound a */
        int t = e->target < TRACKS ? e->target : live.current;
        if (e->b == 2u) {                       /* b = 2: swap the track's sound with A's */
            swap_with_a(t);
            return;
        }
        if (e->b == 1u) {
            if (e->a < OLS_USER_SOUNDS) {
                ols_bank_store_user(&live, t, &user_sounds[e->a]);
                user_sounds[e->a].valid = USER_VALID((int8_t)e->v);     /* the track's octave goes with it */
            }
        } else if (e->a >= OLS_SOUND_FIRST_USER) {
            ols_bank_select_user(&live, slots, t, &user_sounds[(e->a - OLS_SOUND_FIRST_USER) % OLS_USER_SOUNDS]);
        } else {
            ols_bank_select(&live, slots, t, e->a);
        }
        engine_va_set_voice_limit(&va[t], VOICE_LIMIT[t]);
        return;
    }
    ols_live_apply_event(&live, e);
}

static void apply_pending_events(void)
{
    ols_event_t e;
    while (evq_pop(&evq, &e)) {
        apply_event(&e);
    }
}

/* fm1-base delivers USB-MIDI packets as one 32-bit word: CIN, status, data1, data2. */
static void read_midi_input(void)
{
    uint32_t packet;
    int port;
    uint32_t now24 = plat_ticks24();

    while (plat_midi_in(&packet, &port)) {
        /* how long ago it landed (fm1.toml midi_stamp): one sample is 544 ticks of 24 MHz.
         * The clock follower measures the tempo between real arrivals: no block jitter. */
        uint32_t ago = (now24 - plat_midi_in_t24()) / 544u;
        live.midi_late = ago < (uint32_t)APP_BLOCK * 4u ? ago : 0u;
        uint8_t bytes[4];
        bytes[0] = (uint8_t)packet;
        bytes[1] = (uint8_t)(packet >> 8);
        bytes[2] = (uint8_t)(packet >> 16);
        bytes[3] = (uint8_t)(packet >> 24);
        midi_in_usb_packet(&midi, bytes);
    }
    live.midi_late = 0;
}

/* The Live Core's MIDI out (sequenced notes, clock): over USB, the FM-1 has no MIDI OUT jack. */
static void usb_midi_out(void *ctx, uint8_t status, uint8_t d1, uint8_t d2)
{
    (void)ctx;
    uint32_t cin = status >= 0xF8u ? 0x0Fu : (uint32_t)(status >> 4);
    plat_midi_send(cin | (uint32_t)status << 8 | (uint32_t)d1 << 16 | (uint32_t)d2 << 24, TO_USB);
}

/* MAX VOLUME: the MASTER's ceiling (Q12, 4096 = none), set by the UI in one store, read here */
static volatile uint32_t master_cap_q12 = 4096u;

static void set_master_cap(uint32_t max_vol_pct)
{
    master_cap_q12 = max_vol_pct ? (max_vol_pct * 4096u + 50u) / 100u : 4096u;
}

/* The output's settings (OPTION CONTROL), as shown: LIMITER OFF, 0 DB, +3 DB, +6 DB, +9 DB (the drive into the
 * limiter: louder, the peaks held) and SPEAKER BASS OFF, LOW, MID, HIGH. Stored so that 0 is the default (0 DB, MID):
 * settings saved before them start there. */
#define LIMITER_CHOICES 5u
#define SPK_BASS_CHOICES 4u
static const char *const LIMITER_TEXT[LIMITER_CHOICES] = { "OFF", "0 DB", "+3 DB", "+6 DB", "+9 DB" };
static const char *const SPK_BASS_TEXT[SPK_BASS_CHOICES] = { "OFF", "LOW", "MID", "HIGH" };
static uint32_t limiter_shown(void) { return (set.out[OUT_LIMITER] + 1u) % LIMITER_CHOICES; }
static uint32_t spk_bass_shown(void) { return (set.out[OUT_SPK_BASS] + 2u) % SPK_BASS_CHOICES; }
static void limiter_show(uint32_t i) { set.out[OUT_LIMITER] = (uint8_t)((i + LIMITER_CHOICES - 1u) % LIMITER_CHOICES); }
static void spk_bass_show(uint32_t i) { set.out[OUT_SPK_BASS] = (uint8_t)((i + SPK_BASS_CHOICES - 2u) % SPK_BASS_CHOICES); }

/* the output's settings to the audio side (one store each) */
static void set_output(void)
{
#if APP_OUT_LIMITER
    static const float DRIVE[LIMITER_CHOICES] = { 0.0f, 1.0f, 1.4125f, 1.9953f, 2.8184f };
    lim_drive = DRIVE[limiter_shown()];
#endif
#if APP_SPEAKER
    static const float AMOUNT[SPK_BASS_CHOICES] = { 0.0f, 0.6f, 1.2f, 2.0f };
    bass_amount = AMOUNT[spk_bass_shown()];
#endif
}

#if APP_SPEAKER
/* SPEAKER BASS ("virtual bass"): the lows under ~150 Hz, in mono, rectified (their octave and the octaves above),
 * then only what lies above the speaker's cut: the ear hears the missing fundamental from its harmonics. The two
 * filters run at control rate settings (set once at init), two SVFs a sample. */
static float speaker_bass(float l, float r)
{
    float lows = svf_process(&bass_lows, 0.5f * (l + r), SVF_LP);
    float harm = lows < 0.0f ? -lows : lows;
    return svf_process(&bass_harm, harm, SVF_HP) * bass_amount;
}
#endif

#if APP_OUT_LIMITER
/* the limiter: stereo-linked, the gain falls at once on a peak (no overshoot, no delay line: no RAM) and comes back
 * in ~80 ms. MASTER comes after it: turning MASTER down never changes how it sounds, only how loud. */
#define LIM_CEILING 0.98f
#define LIM_RELEASE (1.0f / (0.080f * (float)DSP_SAMPLE_RATE))
static float lim_gain = 1.0f;
#endif

/* float [-1, 1] -> Q23 stereo, with the MASTER gain smoothed per sample (no clicks). */
static void write_output(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t cap = master_cap_q12;
#if OLS_PROFILE_MAX_VOL
    master_q12 = (master_q12 * cap + 2048u) >> 12;   /* MAX VOLUME (a theme with one: kids): the MASTER's whole travel
                                                       * up to the ceiling, 100 % = the ceiling */
#else
    if (master_q12 > cap) {
        master_q12 = cap;                       /* MAX VOLUME: past it the MASTER turns up nothing */
    }
#endif
    /* full scale of a Q23 sample is 8388607 */
    float gain_target = out_hold ? 0.0f : (float)master_q12 * (1.0f / 4096.0f) * 8388000.0f;
    uint32_t w = scope_write;

#if APP_SPEAKER
    const int speaker = on_speaker;
    const int bass = speaker && bass_amount > 0.0f;
#endif
#if APP_OUT_LIMITER
    const float drive = lim_drive;
    float least = 1.0f;
#endif

    for (uint32_t i = 0; i < n; i++) {
        gain_now += (gain_target - gain_now) * 0.004f;

        float l = buf_l[i];
        float r = buf_r[i];
#if APP_SPEAKER
        if (speaker) {
            float b = bass ? speaker_bass(l, r) : 0.0f;
            l = svf_process(&speaker_cut[0], l, SVF_HP) + b;
            r = svf_process(&speaker_cut[1], r, SVF_HP) + b;
        }
#endif
#if APP_OUT_LIMITER
        if (drive > 0.0f) {
            l *= drive;
            r *= drive;
            float a = l < 0.0f ? -l : l, c = r < 0.0f ? -r : r;
            float peak = (a > c ? a : c) * lim_gain;
            if (peak > LIM_CEILING) {
                lim_gain = LIM_CEILING / (a > c ? a : c);   /* at once: never over the ceiling */
            } else {
                lim_gain += (1.0f - lim_gain) * LIM_RELEASE;
            }
            least = lim_gain < least ? lim_gain : least;
            l *= lim_gain;
            r *= lim_gain;
        }
#endif
        l = fm_clampf(l, -1.0f, 1.0f) * gain_now;   /* (with the limiter: NaN and the like only) */
        r = fm_clampf(r, -1.0f, 1.0f) * gain_now;
        lr[2 * i] = (int32_t)l;
        lr[2 * i + 1] = (int32_t)r;

        scope_phase++;
        if (scope_phase >= SCOPE_DECIMATE) {
            scope_phase = 0;
            scope[w & (SCOPE_N - 1u)] = (int16_t)(buf_l[i] * 32767.0f);
            w++;
        }
    }
    scope_write = w;
#if APP_OUT_LIMITER
    app_limiting = least < 0.891f;              /* more than 1 dB off in this block */
#endif
}

/* The saved live set, once the UI said go (see app_ui_init). */
static void load_pending_project(void)
{
    if (project_pending != 1u) {
        return;
    }
    if (ols_project_load(&live, project_buf + 2, project_size)) {
        for (int t = 0; t < TRACKS; t++) {
            engine_va_snap(&va[t]);
            engine_va_set_voice_limit(&va[t], VOICE_LIMIT[t]);
        }
    }
    saved_changes = live.changes;
    project_pending = 0;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    load_pending_project();
    apply_pending_events();
    read_midi_input();
#ifdef APP_CLIPS
    clips_advance();
#endif

    if (n > APP_BLOCK) {
        n = APP_BLOCK;
    }
    ols_live_render(&live, buf_l, buf_r, (int)n);
    live_voice_render(n);
#ifdef APP_CLIPS
    for (uint32_t done = 0; done < n;) {        /* the pads' drum kit */
        uint32_t c = n - done < (uint32_t)OLS_RENDER_CHUNK ? n - done : (uint32_t)OLS_RENDER_CHUNK;
        ENGINE_DRUM_API.render(&pad_drum, live.tmp_l, live.tmp_r, (int)c);
        for (uint32_t i = 0; i < c; i++) {
            buf_l[done + i] += live.tmp_l[i];
            buf_r[done + i] += live.tmp_r[i];
        }
        done += c;
    }
#endif
    slicer_render(n);
    fade_render(n);
    reverb_render(n);
    master_eq_render(n);
    write_output(lr, n, master_q12);

    audio_clock += n;
}

/* Called by fm1-base before an update rewrites the flash: silence now. */
void app_panic(void)
{
    ols_live_stop(&live);
    ols_live_all_notes_off(&live);
    arp.count = 0;
    arp_silence();
    engine_va_all_notes_off(&lv);
}

/* Called by fm1-base when rendering takes over 90 % of the time: the busiest track drops a voice. */
void app_overload(void)
{
    int busiest = 0;
    for (int t = 1; t < TRACKS; t++) {
        if (va[t].voice_limit > va[busiest].voice_limit) {
            busiest = t;
        }
    }
    if (va[busiest].voice_limit > 1) {
        engine_va_set_voice_limit(&va[busiest], va[busiest].voice_limit - 1);
    }
}
