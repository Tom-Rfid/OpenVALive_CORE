/* SPDX-License-Identifier: MIT
 * OpenVALive - LOOP EDIT: the notes of the selected track's loop, one at a time (HOME + key 9).
 *   SELECT       the note before / after (it sounds)        a key   its pitch becomes that key's note
 *   K1 position (1/16)   K2 length   K3 velocity   K4 pitch (a semitone)
 *   REC          take the note out                          EDIT    a note one 1/16 after it
 *   EDIT held + a key: a note of that pitch at the same place (a chord), as many as wanted
 *   a menu button or SEL: back (one UNDO step)   PLAY    play / stop, still editing (from stop: this loop alone)
 * The Live Core does the change (LIVE_NOTE_EDIT): it may be playing. */

static int ledit_is_open(void) { return ledit.open; }

static uint32_t text_len(const char *s)
{
    uint32_t n = 0;
    while (s[n]) {
        n++;
    }
    return n;
}

static const ols_pattern_t *ledit_pat(void) { return &live.track[mirror.track].pat; }

enum { LEDIT_NOTE, LEDIT_FINE, LEDIT_BAR, LEDIT_MODES };
static const char *const LEDIT_MODE_NAME[LEDIT_MODES] = { "NOTE", "FINE", "BAR" };

static uint8_t ledit_mutes(void)
{
    uint8_t m = 0;
    for (int t = 0; t < TRACKS; t++) {
        m = (uint8_t)(m | (live.track[t].mute ? 1u << t : 0u));
    }
    return m;
}

/* PLAY's solo: the tracks held quiet (the others than this one, but the ones SEL + key added) */
static uint16_t ledit_hold_mask(void)
{
    return (uint16_t)(0xFFu & ~(1u << mirror.track) & ~ledit.joined);
}

static void ledit_open(void)
{
    if (ui.on_a || !ledit_pat()->length) {
        app_say("LOOP EDIT", ui.on_a ? "PICK A TRACK" : "NO LOOP");
        return;
    }
    ledit.open = 1;
    ledit.drawn = 0;
    ledit.cursor = 0;
    ledit.want = 0;
    ledit.heard = 0;
    ledit.solo = 0;
    ledit.mode = 0;
    ledit.bar = 0;
    ledit.sel_used = (uint8_t)((plat_buttons() >> BTN_VALIDATE) & 1u);   /* opened by SEL + black key: letting go of
                                                 * that SEL is not "SEL tapped", it stays in LOOP EDIT */
    ledit.joined = 0;
    ledit.mo = 0;
    ledit.mutes_in = ledit_mutes();
    touch_poll();
    ledit.keys = touch_keys();
    ledit.buttons = plat_buttons();
    send_live(LIVE_NOTE_EDIT, NOTE_EDIT_BEGIN, 0, 0.0f, mirror.track);   /* one undo step for it all */
    lcd_fill(0, 0, 240, 240, C_BLACK);
}

/* PLAY from stop: this loop alone, the other tracks held quiet (not muted: their mutes stay as they were); STOP or
 * leaving LOOP EDIT stops and gives them back. Playing already: PLAY stops, as anywhere. */
static void ledit_play(void)
{
    if (!live.clock.running && !ledit.solo) {          /* (solo 1: asked, 2: playing) */
        ledit.solo = 1;
        send_live(LIVE_HOLD_MUTE, 1, ledit_hold_mask(), 0.0f, 0);
        send_live(LIVE_PLAY, 0, 0, 0.0f, 0);
        app_say("LOOP EDIT", "SOLO PLAY");
        return;
    }
    send_live(LIVE_PLAY_TOGGLE, 0, 0, 0.0f, 0);
    if (ledit.solo) {
        ledit.solo = 0;
        send_live(LIVE_HOLD_MUTE, 0, 0, 0.0f, 0);   /* (after the stop: they are back at once) */
    }
}

static void ledit_close(void)
{
    if (ledit.solo) {
        ledit.solo = 0;
        send_live(LIVE_STOP, 0, 0, 0.0f, 0);
        send_live(LIVE_HOLD_MUTE, 0, 0, 0.0f, 0);
    } else if (ledit.mo) {
        send_live(LIVE_HOLD_MUTE, 0, 0, 0.0f, 0);
    }
    ledit.mo = 0;
    uint8_t now = ledit_mutes();                         /* the mutes as they were when it opened */
    for (int t = 0; t < TRACKS; t++) {
        if (((now ^ ledit.mutes_in) >> t) & 1u) {
            send_live(LIVE_MUTE_TOGGLE, (uint8_t)t, 0, 0.0f, 0);
        }
    }
    ledit.open = 0;
    ui.buttons = plat_buttons();
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = 1;
    app_say("LOOP EDIT", "UNDO: ENV");
}

static void ledit_send(uint8_t op, float v)
{
    const ols_pattern_t *p = ledit_pat();
    if (op != NOTE_EDIT_ADD && ledit.cursor >= p->count) {
        return;
    }
    if (op == NOTE_EDIT_TICK || op == NOTE_EDIT_ADD) {   /* the note moves in the list: found again by start and pitch */
        ledit.want = 1;
        ledit.want_tick = (uint16_t)(((int32_t)v % (int32_t)p->length + (int32_t)p->length) % (int32_t)p->length);
        ledit.want_note = op == NOTE_EDIT_ADD ? ledit.add_note : p->n[ledit.cursor].note;
    }
    send_live(LIVE_NOTE_EDIT, op, op == NOTE_EDIT_ADD ? ledit.add_note : ledit.cursor, v, mirror.track);
    ledit.drawn = 0;
}

static void ledit_hear(void)
{
    const ols_pattern_t *p = ledit_pat();
    if (ledit.cursor >= p->count) {
        return;
    }
    if (ledit.sounding) {
        send_note_off(mirror.track, ledit.sound_note);
    }
    ledit.quiet = 1;                                     /* (not a key: no pitch change) */
    ledit.sound_note = p->n[ledit.cursor].note;
    send_note_on(mirror.track, ledit.sound_note, p->n[ledit.cursor].vel);
    ledit.quiet = 0;
    ledit.sounding = 1;
    ledit.sound_off = plat_ms() + 180u;
}

/* SEL held in LOOP EDIT: white keys 1-4 mute / bring back T1..T4 (stopped, or in PLAY's solo: they join the solo),
 * 5 MO (the others held quiet; again: back); SELECT: the loop of another track. Its release leaves only if none of
 * this was done. */
static void ledit_sel_layer(void)
{
    touch_poll();
    uint32_t keys = touch_keys();
    uint32_t down = keys & ~ledit.keys;
    ledit.keys = keys;
    ui.keys = keys;
    for (int w = 0; w < 5; w++) {
        if (!((down >> WHITE_KEY[w]) & 1u)) {
            continue;
        }
        ledit.sel_used = 1;
        ledit.drawn = 0;
        if (w == 4) {
            ledit.mo = (uint8_t)!ledit.mo;
            send_live(LIVE_HOLD_MUTE, ledit.mo, ledit.mo ? (uint16_t)(0xFFu & ~(1u << mirror.track)) : 0u, 0.0f, 0);
            app_say("MUTE OTHERS", ledit.mo ? "ON" : "OFF");
            continue;
        }
        char tr[4] = "T1";
        tr[1] = (char)('1' + w);
        if (!live.clock.running || ledit.solo) {
            ledit.joined = (uint8_t)(ledit.joined ^ (1u << w));
            if (ledit.solo) {
                send_live(LIVE_HOLD_MUTE, 1, ledit_hold_mask(), 0.0f, 0);
            }
            app_say(tr, ((ledit.joined >> w) & 1u) || w == mirror.track ? "PLAYS" : "QUIET");
        } else {
            send_live(LIVE_MUTE_TOGGLE, (uint8_t)w, 0, 0.0f, 0);
            app_say(tr, live.track[w].mute ? "ON" : "MUTED");
        }
    }
    int32_t turn = plat_enc(EN_SELECT);
    if (turn) {                                          /* another track's loop (one that has one) */
        ledit.sel_used = 1;
        for (int i = 1; i <= TRACKS; i++) {
            int t = ((int)mirror.track + (turn > 0 ? i : -i) + TRACKS) % TRACKS;
            if (live.track[t].pat.length) {
                mirror.track = (uint8_t)t;
                send_live(LIVE_SELECT, (uint8_t)t, 0, 0.0f, 0);
                send_live(LIVE_NOTE_EDIT, NOTE_EDIT_BEGIN, 0, 0.0f, (uint8_t)t);
                ledit.cursor = 0;
                ledit.bar = 0;
                break;
            }
        }
        ledit.drawn = 0;
    }
    for (uint32_t k = 0; k < KNOB_COUNT; k++) {
        (void)plat_enc((int)(EN_K1 + k));
    }
}

/* BAR mode: SELECT the bar, EDIT copies it onto the next, REC puts the whole loop on the grid */
static void ledit_bar_input(uint32_t pressed, uint32_t released)
{
    const ols_pattern_t *p = ledit_pat();
    uint32_t bars = (p->length + 383u) / 384u;
    int32_t turn = plat_enc(EN_SELECT);
    if (turn && bars) {
        ledit.bar = (uint8_t)clamp((int32_t)ledit.bar + (turn > 0 ? 1 : -1), 0, (int32_t)bars - 1);
        ledit.drawn = 0;
    }
    if (released & (1u << B_EDIT)) {
        send_live(LIVE_NOTE_EDIT, NOTE_EDIT_COPY_BAR, ledit.bar, 0.0f, mirror.track);
        app_say("COPY BAR", ledit.bar + 1u < bars ? "ONTO THE NEXT" : "ONTO A NEW BAR");
        ledit.drawn = 0;
    }
    if (pressed & (1u << B_REC)) {
        send_live(LIVE_NOTE_EDIT, NOTE_EDIT_QUANTIZE, 0, 0.0f, mirror.track);
        app_say("QUANTIZE", "THIS LOOP");
        ledit.drawn = 0;
    }
    for (uint32_t k = 0; k < KNOB_COUNT; k++) {
        (void)plat_enc((int)(EN_K1 + k));
    }
    (void)plat_enc(EN_ALGO);
    (void)plat_enc(EN_PRESET);
    if (live.clock.running) {
        ledit.drawn = 0;
    }
}

static void ledit_input(void)
{
    const ols_pattern_t *p = ledit_pat();
    uint32_t buttons = plat_buttons();
    uint32_t pressed = buttons & ~ledit.buttons;
    uint32_t released = ledit.buttons & ~buttons;
    ledit.buttons = buttons;
    if (ledit.sounding && (int32_t)(plat_ms() - ledit.sound_off) >= 0) {
        send_note_off(mirror.track, ledit.sound_note);
        ledit.sounding = 0;
    }
    /* lit, they act here: FX (the mode), SEL (held: the mutes; tapped: back), ENV / LFO (UNDO / REDO), PLAY, EDIT,
     * REC; the unlit menu buttons leave */
    const uint32_t here = (1u << BTN_PAGES) | (1u << BTN_VALIDATE) | (1u << B_ENV) | (1u << B_LFO) | (1u << B_REC)
                          | (1u << B_EDIT);
    if (pressed & MENU_BUTTONS & ~here) {
        ledit_close();
        return;
    }
    if ((released & (1u << BTN_VALIDATE)) && !ledit.sel_used) {   /* SEL tapped alone: back */
        ledit_close();
        return;
    }
    if (pressed & (1u << BTN_VALIDATE)) {
        ledit.sel_used = 0;
        touch_poll();
        ledit.keys = touch_keys();
    }
    menu_lights(here);
    if (pressed & (1u << BTN_PAGES)) {
        ledit.mode = (uint8_t)((ledit.mode + 1u) % LEDIT_MODES);
        ledit.drawn = 0;
        app_say("LOOP EDIT", LEDIT_MODE_NAME[ledit.mode]);
    }
    if (pressed & ((1u << B_ENV) | (1u << B_LFO))) {     /* UNDO / REDO, still editing */
        send_live((pressed >> B_ENV) & 1u ? LIVE_UNDO : LIVE_REDO, 0, 0, 0.0f, mirror.track);
        app_say((pressed >> B_ENV) & 1u ? "UNDO" : "REDO", "");
        ledit.drawn = 0;
    }
    if ((buttons >> BTN_VALIDATE) & 1u) {
        ledit_sel_layer();                               /* SEL held: the mutes, the other tracks' loops */
        return;
    }
    if (pressed & (1u << B_PLAY)) {
        ledit_play();
    }
    if (ledit.solo == 1u && live.clock.running) {
        ledit.solo = 2;                                  /* (it plays now) */
    } else if (ledit.solo == 2u && !live.clock.running) {
        ledit.solo = 0;                                  /* stopped elsewhere (a MIDI stop): the others back */
        send_live(LIVE_HOLD_MUTE, 0, 0, 0.0f, 0);
    }
    if (ledit.want) {                                    /* the note moved: where it is now */
        for (uint32_t i = 0; i < p->count; i++) {
            if (p->n[i].tick == ledit.want_tick && p->n[i].note == ledit.want_note) {
                ledit.cursor = (uint8_t)i;
                ledit.want = 0;
                ledit.drawn = 0;
                break;
            }
        }
    }
    if (p->count && ledit.cursor >= p->count) {
        ledit.cursor = (uint8_t)(p->count - 1u);
        ledit.drawn = 0;
    }
    menu_keys();                                         /* keys play (and give the note its pitch) */
    const ols_note_t *n = ledit.cursor < p->count ? &p->n[ledit.cursor] : 0;
    if (pressed & (1u << B_EDIT)) {
        ledit.chord = 0;
    }
    if (ledit.heard) {
        ledit.heard = 0;
        if ((buttons >> B_EDIT) & 1u) {                 /* EDIT held: the key adds a note where this one starts */
            ledit.add_note = ledit.key;
            ledit_send(NOTE_EDIT_ADD, n ? (float)n->tick : 0.0f);
            ledit.chord = 1;
        } else if (ledit.cursor < p->count) {
            ledit_send(NOTE_EDIT_PITCH, (float)ledit.key);
        }
    }
    if (ledit.mode == LEDIT_BAR) {
        ledit_bar_input(pressed, released);
        return;
    }
    if (pressed & (1u << B_REC)) {
        ledit_send(NOTE_EDIT_DELETE, 0.0f);
    }
    if ((released & (1u << B_EDIT)) && !ledit.chord) {  /* EDIT tapped: a note one 1/16 after */
        ledit.add_note = n ? n->note : (live.track[mirror.track].kind == OLS_KIND_DRUM ? 36u : 60u);
        ledit_send(NOTE_EDIT_ADD, n ? (float)(n->tick / 24u * 24u + 24u) : 0.0f);
    }
    int32_t turn = plat_enc(EN_SELECT);
    if (turn && p->count) {
        ledit.cursor = (uint8_t)clamp((int32_t)ledit.cursor + (turn > 0 ? 1 : -1), 0, (int32_t)p->count - 1);
        ledit.drawn = 0;
        ledit_hear();
    }
    for (uint32_t k = 0; k < KNOB_COUNT; k++) {
        turn = plat_enc((int)(EN_K1 + k));
        if (!turn || !n) {
            continue;
        }
        int d = turn > 0 ? 1 : -1;
        if (k == 0 && ledit.mode == LEDIT_FINE) {        /* FINE: by the 32nd, from where it is */
            ledit_send(NOTE_EDIT_TICK, (float)((int32_t)n->tick + d * 12));
        } else if (k == 0) {
            ledit_send(NOTE_EDIT_TICK, (float)((int32_t)(n->tick / 24u) * 24 + d * 24));
        } else if (k == 1) {
            int32_t l = n->len;
            l = d > 0 ? (l < 24 ? l * 2 : (l / 24 + 1) * 24) : (l <= 24 ? l / 2 : ((l - 1) / 24) * 24);
            ledit_send(NOTE_EDIT_LEN, (float)(l < 6 ? 6 : l));
        } else if (k == 2) {
            ledit_send(NOTE_EDIT_VEL, (float)(n->vel + d * 5));
        } else {
            ledit_send(NOTE_EDIT_PITCH, (float)(n->note + d));
        }
    }
    (void)plat_enc(EN_ALGO);
    (void)plat_enc(EN_PRESET);
    if (live.clock.running) {
        ledit.drawn = 0;                                 /* (the playhead) */
    }
}

#define LEDIT_TOP 34
#define LEDIT_ROLL 144                                   /* three bands of 48 */

static void ledit_draw(void)
{
    if (ledit.drawn) {
        return;
    }
    ledit.drawn = 1;
    const ols_pattern_t *p = ledit_pat();
    char t[32] = "LOOP EDIT  T";
    int_text(mirror.track + 1, t + 12);
    text_cat(t, "  ");
    text_cat(t, LEDIT_MODE_NAME[ledit.mode]);
    cv_begin(240, LEDIT_TOP, C_BLACK);
    cv_text(8, 6, &FONT_B, t, C_HI);
    char c[12];
    int_text(p->count, c);
    copy_text(c + text_len(c), " NOTES", 8);
    cv_text(232 - text_w(&FONT_XS, c), 12, &FONT_XS, c, C_GRAY);
    cv_rect(0, LEDIT_TOP - 2, 240, 1, C_LINE);
    cv_blit(0, 0);

    int lo = 127, hi = 0;
    for (uint32_t i = 0; i < p->count; i++) {
        lo = p->n[i].note < lo ? p->n[i].note : lo;
        hi = p->n[i].note > hi ? p->n[i].note : hi;
    }
    if (hi - lo < 11) {
        lo = (lo + hi) / 2 - 6 < 0 ? 0 : (lo + hi) / 2 - 6;
        hi = lo + 11;
    }
    int32_t rows = hi - lo + 1, rh = LEDIT_ROLL / rows < 2 ? 2 : LEDIT_ROLL / rows;
    uint32_t len = p->length ? p->length : 1u;
    const int32_t RX = 28, RW = 208;                     /* the roll right of the note names */
    static const char *const NN[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int32_t band = 0; band < LEDIT_ROLL; band += 48) {
        cv_begin(240, 48, C_BLACK);
        cv_oy -= band;
        for (int32_t nt = lo; nt <= hi; nt++) {          /* the notes on the left (each when there is room, else
                                                          * the Cs), a light band on the black keys' rows */
            int32_t y = (hi - nt) * LEDIT_ROLL / rows;
            int black = (0x54Au >> (nt % 12)) & 1;
            if (black) {
                cv_rect(RX, y, RW, rh, RGB(22, 22, 28));
            }
            if (rh >= 9 || nt % 12 == 0) {
                char nm[6];
                copy_text(nm, NN[nt % 12], sizeof nm);
                int_text(nt / 12 - 1, nm + text_len(nm));
                cv_text(1, y + rh / 2 - 6, &FONT_XS, nm, nt % 12 == 0 ? C_HI : C_GRAY);
            }
        }
        if (ledit.mode == LEDIT_BAR) {                   /* BAR: the bar chosen, a dark band */
            cv_rect(RX + (int32_t)(ledit.bar * 384u * (uint32_t)RW / len), 0, (int32_t)(384u * (uint32_t)RW / len),
                    LEDIT_ROLL, C_VIO_BG);
        }
        for (uint32_t b = 0; b * 384u < len; b++) {      /* the bars */
            cv_rect(RX + (int32_t)(b * 384u * (uint32_t)RW / len), 0, 1, LEDIT_ROLL, C_LINE);
        }
        if (live.clock.running) {                        /* the playhead (from the loop's "1"): red, 2 px */
            cv_rect(RX - 1 + (int32_t)(((live.clock.tick % len + len - p->phase % len) % len) * (uint32_t)RW / len), 0,
                    2, LEDIT_ROLL, C_RED);
        }
        for (uint32_t i = 0; i < p->count; i++) {
            const ols_note_t *n = &p->n[i];
            int32_t x = RX + (int32_t)(n->tick * (uint32_t)RW / len), w = (int32_t)(n->len * (uint32_t)RW / len);
            int32_t y = (hi - n->note) * LEDIT_ROLL / rows;
            cv_rect(x, y, w < 2 ? 2 : w, rh - 1, i == ledit.cursor ? C_YELLOW : C_MINT);
        }
        cv_oy += band;
        cv_blit(0, LEDIT_TOP + band);
    }

    cv_begin(240, 240 - LEDIT_TOP - LEDIT_ROLL, C_BLACK);
    cv_rect(0, 0, 240, 1, C_LINE);
    if (ledit.cursor < p->count) {
        const ols_note_t *n = &p->n[ledit.cursor];
        char v[40];
        uint32_t k = 0;
        int_text((int32_t)(n->tick / 384u + 1u), v);
        k = text_len(v);
        v[k++] = '.';
        int_text((int32_t)(n->tick % 384u / 96u + 1u), v + k);
        k = text_len(v);
        v[k++] = '.';
        int_text((int32_t)(n->tick % 96u / 24u + 1u), v + k);
        cv_text(8, 8, &FONT_XS, ledit.mode == LEDIT_FINE ? "K1 POS 1/32" : "K1 POS", C_GRAY);
        cv_text(8, 22, &FONT_B, v, C_HI);
        cv_text(80, 8, &FONT_XS, "K2 LEN", C_GRAY);
        if (n->len >= 24u) {
            int_text((int32_t)(n->len / 24u), v);
            copy_text(v + text_len(v), n->len % 24u ? "+" : "", 2);
        } else {
            copy_text(v, n->len >= 12u ? "1/32" : "1/64", 6);
        }
        cv_text(80, 22, &FONT_B, v, C_HI);
        cv_text(132, 8, &FONT_XS, "K3 VEL", C_GRAY);
        int_text(n->vel, v);
        cv_text(132, 22, &FONT_B, v, C_HI);
        cv_text(184, 8, &FONT_XS, "K4 NOTE", C_GRAY);
        copy_text(v, NN[n->note % 12], 6);
        int_text(n->note / 12 - 1, v + text_len(v));
        cv_text(184, 22, &FONT_B, v, C_HI);
    } else {
        char e[24] = "EMPTY: ";
        text_cat(e, BTN_NAME[B_EDIT]);
        text_cat(e, " ADDS");
        cv_text(8, 16, &FONT_B, e, C_GRAY);
    }
    char h[40];
    if (ledit.mode == LEDIT_BAR) {                       /* the legend: what the lit buttons do in this mode */
        copy_text(h, "SELECT BAR  ", sizeof h);
        text_cat(h, BTN_NAME[B_EDIT]);
        text_cat(h, " COPY  REC QUANT");
    } else {
        copy_text(h, "SELECT NOTE  REC DEL  ", sizeof h);
        text_cat(h, BTN_NAME[B_EDIT]);
        text_cat(h, " ADD");
    }
    cv_text(8, 38, &FONT_XS, h, C_GRAY);
    copy_text(h, BTN_NAME[BTN_PAGES], sizeof h);
    text_cat(h, " MODE  SEL HELD: MUTES");
    cv_text(8, 49, &FONT_XS, h, C_GRAY);
    help_menu_out(46, C_GRAY);
    cv_blit(0, LEDIT_TOP + LEDIT_ROLL);
}
