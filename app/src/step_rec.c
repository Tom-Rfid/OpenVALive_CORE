/* SPDX-License-Identifier: MIT
 * OpenVALive - STEP REC: a loop made one step (1/16) at a time, transport stopped. REC tapped at STOP on a track.
 *
 * A synth track: each note played is a step, then the next.
 *   a chord      keys pressed within one window (a 1/16 at the tempo with the metronome on, else 70 ms) are one step
 *                (for the ARP, or played as a block). A key still held from the step before joins it only if it is
 *                held through the whole window; let go during it, it was the step before's (a late release). A key
 *                touched shorter than 25 ms is not taken (a brush).
 *   SEL          (the SMK-37's NOTE) a key still held: a tie, the step before lasts one more step; none held: a rest
 *   EDIT         one step back, that step emptied          SELECT    the cursor, a step back / on
 *   OCT- / OCT+  the keys' octave                          PLAY      play / stop (the loop heard, still editing)
 *   REC or a menu button: done (ENV: UNDO takes back the whole of it)
 * An empty track: the loop grows a bar at a time (12 at most). A track with a loop: the steps replace its notes, step
 * by step, round the loop.
 *
 * A drum track: the beat grid, one bar of 16 steps on the 16 white keys (lit: a hit of the instrument).
 *   a white key  a hit of the instrument on that step / taken out          the other keys: play, and pick the
 *   SELECT       the instrument (the kit's, in turn)                           instrument (the one heard)
 *   OCT- / OCT+  the bar before / after (an empty track: a new bar after the last)
 *   EDIT         the instrument's hits on this bar out     PLAY, REC, menu buttons: as above
 * The Live Core does the changes (LIVE_NOTE_EDIT STEP_*): it may be playing. */

#define SREC_HELD 1u                            /* (a window note) still held */
#define SREC_PREV 2u                            /* held from the step before: taken only if held to the window's end */
#define SREC_OUT 4u                             /* not taken (a brush, or a late release) */
#define SREC_BRUSH_MS 25u
#define SREC_STEP 24u                           /* ticks a step (1/16) */
#define SREC_STEPS_MAX (OLS_MAX_TICKS / SREC_STEP)

/* the beat grid's instruments, SELECT's order (General MIDI drum notes: the kit's keys) */
static const struct {
    uint8_t note;
    const char *name;
} GRID_INST[] = {
    { 36, "KICK" }, { 38, "SNARE" }, { 42, "CLOSED HAT" }, { 46, "OPEN HAT" }, { 39, "CLAP" }, { 37, "RIM" },
    { 41, "TOM LOW" }, { 45, "TOM MID" }, { 48, "TOM HIGH" }, { 49, "CRASH" }, { 51, "RIDE" }, { 44, "PEDAL HAT" },
    { 56, "COWBELL" }, { 54, "TAMBOURINE" }, { 75, "CLAVES" },
};
#define GRID_INSTS (sizeof GRID_INST / sizeof GRID_INST[0])

static int srec_is_open(void) { return srec.open; }

static const ols_pattern_t *srec_pat(void) { return &live.track[srec.track].pat; }

static void srec_send(uint8_t op, uint16_t id, float v)
{
    send_live(LIVE_NOTE_EDIT, op, id, v, srec.track);
    srec.drawn = 0;
}

/* the loop reaches step s: an empty track's grows (a bar at a time); 0: past what it can hold */
static int srec_reach(uint32_t s)
{
    if ((s + 1u) * SREC_STEP <= srec.length) {
        return 1;
    }
    if (!srec.grow || (s + 1u) * SREC_STEP > OLS_MAX_TICKS) {
        return 0;
    }
    srec.length = (uint16_t)(((s * SREC_STEP) / OLS_TICKS_PER_BAR + 1u) * OLS_TICKS_PER_BAR);
    srec_send(NOTE_EDIT_SET_LENGTH, 0, (float)srec.length);
    return 1;
}

/* the cursor one step on: round the loop (an empty track's grows on, to 12 bars) */
static void srec_advance(void)
{
    srec.cursor++;
    if (srec.cursor * SREC_STEP >= srec.length && (!srec.grow || srec.cursor >= SREC_STEPS_MAX)) {
        srec.cursor = 0;
    }
    srec.drawn = 0;
}

/* the step before written again: its notes, as long as it lasts now (a hair short: the same note again strikes) */
static void srec_write_prev(void)
{
    uint32_t tick = (uint32_t)srec.pstep * SREC_STEP;
    srec_send(NOTE_EDIT_STEP_CLEAR, SREC_STEP, (float)tick);
    uint32_t len = (uint32_t)srec.plen * SREC_STEP - 2u;
    for (uint32_t i = 0; i < srec.pn; i++) {
        srec_send(NOTE_EDIT_STEP_ADD, (uint16_t)(srec.pnote[i] | srec.pvel[i] << 7),
                  (float)(tick + len * (uint32_t)NOTE_EDIT_LEN_UNIT));
    }
}

/* the window ends: its notes are the step's */
static void srec_take_window(void)
{
    srec.win = 0;
    uint8_t n = 0;
    for (uint32_t i = 0; i < srec.n; i++) {
        uint8_t f = srec.flag[i];
        if ((f & SREC_OUT) || ((f & SREC_PREV) && !(f & SREC_HELD))) {
            continue;
        }
        srec.pnote[n] = srec.note[i];
        srec.pvel[n] = srec.vel[i];
        n++;
    }
    srec.n = 0;
    if (!n || !srec_reach(srec.cursor)) {
        return;                                 /* (only brushes: nothing) */
    }
    srec.pn = n;
    srec.pstep = srec.cursor;
    srec.plen = 1;
    srec_write_prev();
    srec_advance();
}

static uint32_t srec_window_ms(void)
{
    if (!live.metronome) {
        return 70u;
    }
    uint32_t ms = (uint32_t)(15000.0f / clock_bpm(&live.clock));   /* a 1/16 at the tempo */
    return ms < 40u ? 40u : (ms > 200u ? 200u : ms);
}

/* a note played on the track (send_note_on) */
static void srec_heard(uint8_t note, uint8_t vel)
{
    if (srec.grid) {
        srec.inst = note;                       /* a key or pad of the kit: its instrument */
        srec.drawn = 0;
        return;
    }
    uint32_t now = plat_ms();
    if (!srec.win) {                            /* a new step: its window opens; the keys still held may join it */
        srec.win = 1;
        srec.win_end = now + srec_window_ms();
        srec.n = 0;
        for (uint32_t i = 0; i < srec.held_n && srec.n < SREC_NOTES; i++) {
            if (srec.held[i] != note) {
                srec.note[srec.n] = srec.held[i];
                srec.vel[srec.n] = 100;
                for (uint32_t j = 0; j < srec.pn; j++) {
                    if (srec.pnote[j] == srec.held[i]) {
                        srec.vel[srec.n] = srec.pvel[j];   /* (its own velocity, from the step before) */
                    }
                }
                srec.flag[srec.n] = SREC_HELD | SREC_PREV;
                srec.down[srec.n] = (uint16_t)now;
                srec.n++;
            }
        }
    }
    if (srec.held_n < SREC_NOTES) {
        srec.held[srec.held_n++] = note;
    }
    for (uint32_t i = 0; i < srec.n; i++) {
        if (srec.note[i] == note) {             /* (struck again within the window: a fresh press) */
            srec.vel[i] = vel;
            srec.flag[i] = SREC_HELD;
            srec.down[i] = (uint16_t)now;
            return;
        }
    }
    if (srec.n < SREC_NOTES) {
        srec.note[srec.n] = note;
        srec.vel[srec.n] = vel ? vel : 1u;
        srec.flag[srec.n] = SREC_HELD;
        srec.down[srec.n] = (uint16_t)now;
        srec.n++;
    }
    srec.drawn = 0;
}

/* a note let go (send_note_off) */
static void srec_lifted(uint8_t note)
{
    for (uint32_t i = 0; i < srec.held_n; i++) {
        if (srec.held[i] == note) {
            srec.held[i] = srec.held[--srec.held_n];
            break;
        }
    }
    if (srec.grid || !srec.win) {
        return;
    }
    uint16_t now = (uint16_t)plat_ms();
    for (uint32_t i = 0; i < srec.n; i++) {
        if (srec.note[i] != note || !(srec.flag[i] & SREC_HELD)) {
            continue;
        }
        srec.flag[i] &= (uint8_t)~SREC_HELD;
        if ((srec.flag[i] & SREC_PREV) || (uint16_t)(now - srec.down[i]) < SREC_BRUSH_MS) {
            srec.flag[i] |= SREC_OUT;           /* a late release (it was the step before's), or a brush */
        }
    }
}

/* SEL: a key held, a tie (the step before one step longer); none, a rest */
static void srec_sel(void)
{
    if (srec.win) {
        srec_take_window();
    }
    if (!srec_reach(srec.cursor)) {
        return;
    }
    srec_send(NOTE_EDIT_STEP_CLEAR, SREC_STEP, (float)(srec.cursor * SREC_STEP));   /* (an old loop's notes there go) */
    if (srec.held_n && srec.pn && srec.pstep + srec.plen == srec.cursor && srec.plen < 64u) {
        srec.plen++;
        srec_write_prev();
        app_say("STEP REC", "TIE");
    } else {
        srec.pn = 0;                            /* (a rest ends the tie's chain) */
        app_say("STEP REC", "REST");
    }
    srec_advance();
}

/* EDIT: one step back, emptied */
static void srec_back(void)
{
    srec.win = 0;
    srec.n = 0;
    if (srec.cursor == 0) {
        if (srec.grow) {
            return;
        }
        srec.cursor = (uint16_t)(srec.length / SREC_STEP);
    }
    srec.cursor--;
    srec_send(NOTE_EDIT_STEP_CLEAR, SREC_STEP, (float)(srec.cursor * SREC_STEP));
    if (srec.pn && srec.cursor >= srec.pstep && srec.cursor < srec.pstep + srec.plen) {
        srec.plen = (uint8_t)(srec.cursor - srec.pstep);
        if (srec.plen) {
            srec_write_prev();                  /* a tie shortened */
        } else {
            srec.pn = 0;
        }
    }
    app_say("STEP REC", "BACK");
}

/* the grid's instrument: its name ("NOTE 60" for one not in the list) */
static const char *grid_inst_name(uint8_t note, char *t)
{
    for (uint32_t i = 0; i < GRID_INSTS; i++) {
        if (GRID_INST[i].note == note) {
            return GRID_INST[i].name;
        }
    }
    copy_text(t, "NOTE ", 8);
    int_text(note, t + 5);
    return t;
}

/* the grid: has the instrument a hit on step s (of the loop)? */
static int grid_hit(uint32_t s)
{
    const ols_pattern_t *p = srec_pat();
    for (uint32_t i = 0; i < p->count; i++) {
        if (p->n[i].note == srec.inst && p->n[i].tick >= s * SREC_STEP && p->n[i].tick < (s + 1u) * SREC_STEP) {
            return 1;
        }
    }
    return 0;
}

/* a white key on the grid (the FM-1's keys here, the SMK-37's from its key scan): 1 taken (a hit put in or out) */
static int srec_grid_key(uint32_t k, uint32_t vel)
{
    if (!srec.open || !srec.grid) {
        return 0;
    }
    int w = white_index(k);
    if (w < 0) {
        return 0;
    }
    uint32_t s = (uint32_t)srec.page * OLS_STEPS_PER_BAR + (uint32_t)w;
    if (!srec_reach(s)) {
        return 1;
    }
    vel = vel < 1u ? 1u : (vel > 127u ? 127u : vel);
    srec_send(NOTE_EDIT_STEP_TOGGLE, (uint16_t)(srec.inst | vel << 7),
              (float)(s * SREC_STEP + (SREC_STEP / 2u) * (uint32_t)NOTE_EDIT_LEN_UNIT));
    if (!grid_hit(s)) {                         /* (put in: heard) */
        push_event(EV_NOTE_ON, srec.track, srec.inst, (uint8_t)vel, 0, 0.0f);
        push_event(EV_NOTE_OFF, srec.track, srec.inst, 0, 0, 0.0f);
    }
    return 1;
}

static void srec_open(void)
{
    if (ui.on_a) {
        app_say("STEP REC", "PICK A TRACK");
        return;
    }
    uint32_t t = mirror.track;
    srec.open = 1;
    srec.drawn = 0;
    srec.track = (uint8_t)t;
    srec.grid = live.track[t].kind == OLS_KIND_DRUM;
    srec.length = live.track[t].pat.length;
    srec.grow = srec.length == 0u || live.track[t].pat.count == 0u;   /* an empty track: its loop grows from one
                                                 * bar, as the steps go on */
    srec.length = srec.grow ? 0u : srec.length;
    srec.win = srec.n = srec.pn = srec.held_n = 0;
    srec.cursor = 0;
    srec.page = 0;
    if (srec.grid && srec.inst == 0u) {
        srec.inst = GRID_INST[0].note;
    }
    srec.buttons = plat_buttons();
    srec.keys = 0;
    send_live(LIVE_NOTE_EDIT, NOTE_EDIT_BEGIN, 0, 0.0f, (uint8_t)t);   /* one undo step for it all */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    app_say(srec.grid ? "BEAT GRID" : "STEP REC", "");
}

static void srec_close(void)
{
    if (srec.win) {
        srec_take_window();
    }
    srec.open = 0;
    ui.buttons = plat_buttons();
    ui.rec_used = 1;                            /* (REC let go now: not a STEP REC again) */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = 1;
    app_say(srec.grid ? "BEAT GRID" : "STEP REC", "UNDO: ENV");
}

static void srec_lights(void)
{
    uint32_t lit = (1u << B_EDIT) | (1u << BTN_VALIDATE) | (1u << B_REC), keys = ui.keys, dim_k = 0;
    if (srec.grid) {
        keys = 0;
        for (uint32_t w = 0; w < OLS_STEPS_PER_BAR && w < WHITE_KEYS; w++) {
            dim_k |= 1u << WHITE_KEY[w];
            if (grid_hit((uint32_t)srec.page * OLS_STEPS_PER_BAR + w)) {
                keys |= 1u << WHITE_KEY[w];
            }
        }
        if (live.clock.running && srec.length) {   /* the step playing: lit as it passes */
            uint32_t s = ((live.clock.tick % srec.length + srec.length - srec_pat()->phase % srec.length)
                          % srec.length) / SREC_STEP;
            if (s / OLS_STEPS_PER_BAR == srec.page) {
                keys ^= 1u << WHITE_KEY[s % OLS_STEPS_PER_BAR];
            }
        }
    }
    uint32_t play = 1u << B_PLAY;
    uint32_t dim = (MENU_BUTTONS | (1u << B_OCTDN) | (1u << B_OCTUP)) & ~lit;
    dim = (dim & ~play) | (live.clock.running ? 0u : LED_PLAY_GREEN);
    lit = (lit & ~play) | (live.clock.running ? LED_PLAY_GREEN : 0u);
    plat_play_red(1);
    plat_lights(lit, keys, dim, dim_k & ~keys, 1);
}

static void srec_input(void)
{
    uint32_t buttons = plat_buttons();
    uint32_t pressed = buttons & ~srec.buttons;
    srec.buttons = buttons;
    if (pressed & (MENU_BUTTONS | (1u << B_REC))) {   /* REC again, or a menu button: done */
        srec_close();
        return;
    }
    if (pressed & (1u << B_PLAY)) {
        send_live(LIVE_PLAY_TOGGLE, 0, 0, 0.0f, 0);
    }
    if (srec.grid) {                            /* the 16 white keys are the steps, the other keys play */
        touch_poll();
        uint32_t keys = touch_keys(), steps = 0;
        for (uint32_t w = 0; w < OLS_STEPS_PER_BAR && w < WHITE_KEYS; w++) {
            steps |= 1u << WHITE_KEY[w];
        }
        uint32_t struck = keys & ~srec.keys & steps;
        srec.keys = keys;
        for (uint32_t k = 0; struck; k++) {
            if ((struck >> k) & 1u) {
                struck &= ~(1u << k);
                srec_grid_key(k, touch_vel(k));
            }
        }
        scan_keys(keys & ~steps, 0);
        ui.keys = keys & ~steps;
        if (pressed & (1u << B_OCTDN) && srec.page > 0u) {
            srec.page--;
            srec.drawn = 0;
        }
        if (pressed & (1u << B_OCTUP)) {
            uint32_t bars = srec.length / OLS_TICKS_PER_BAR;
            if ((uint32_t)srec.page + 1u < bars || (srec.grow && bars && srec.page + 1u < OLS_MAX_BARS)) {
                srec.page++;
                srec_reach((uint32_t)srec.page * OLS_STEPS_PER_BAR);   /* (a new bar: the loop one longer) */
                srec.drawn = 0;
            }
        }
        if (pressed & (1u << B_EDIT)) {         /* the instrument's hits on this bar out */
            for (uint32_t w = 0; w < OLS_STEPS_PER_BAR; w++) {
                uint32_t s = (uint32_t)srec.page * OLS_STEPS_PER_BAR + w;
                if (grid_hit(s)) {
                    srec_send(NOTE_EDIT_STEP_TOGGLE, (uint16_t)(srec.inst | 100u << 7),
                              (float)(s * SREC_STEP + SREC_STEP * (uint32_t)NOTE_EDIT_LEN_UNIT));
                }
            }
        }
        int32_t turn = plat_enc(EN_SELECT);
        if (turn) {                             /* SELECT: the kit's instruments in turn */
            uint32_t i = 0;
            while (i < GRID_INSTS && GRID_INST[i].note != srec.inst) {
                i++;
            }
            i = i >= GRID_INSTS ? 0u : (i + GRID_INSTS + (turn > 0 ? 1u : GRID_INSTS - 1u)) % GRID_INSTS;
            srec.inst = GRID_INST[i].note;
            push_event(EV_NOTE_ON, srec.track, srec.inst, 100, 0, 0.0f);   /* (heard) */
            push_event(EV_NOTE_OFF, srec.track, srec.inst, 0, 0, 0.0f);
            srec.drawn = 0;
        }
    } else {
        menu_keys();                            /* the keys play: each note a step (srec_heard) */
        if (srec.win && (int32_t)(plat_ms() - srec.win_end) >= 0) {
            srec_take_window();
        }
        if (pressed & (1u << BTN_VALIDATE)) {
            srec_sel();
        }
        if (pressed & (1u << B_EDIT)) {
            srec_back();
        }
        if (pressed & (1u << B_OCTDN)) {
            change_octave(-1);
        }
        if (pressed & (1u << B_OCTUP)) {
            change_octave(1);
        }
        int32_t turn = plat_enc(EN_SELECT);
        if (turn) {                             /* SELECT: the cursor moves (no tie across it) */
            uint32_t steps = srec.length / SREC_STEP + (srec.grow ? 1u : 0u);
            steps = steps ? steps : 1u;
            srec.cursor = (uint16_t)(((int32_t)srec.cursor + (turn > 0 ? 1 : -1) + (int32_t)steps) % (int32_t)steps);
            srec.pn = 0;
            srec.drawn = 0;
        }
    }
    for (uint32_t k = 0; k < KNOB_COUNT; k++) {
        (void)plat_enc((int)(EN_K1 + k));
    }
    (void)plat_enc(EN_ALGO);
    (void)plat_enc(EN_PRESET);
    srec_lights();
    if (live.clock.running) {
        srec.drawn = 0;                         /* (the playhead) */
    }
}

/* ------------------------------------------------------------ the screen */

#define SREC_TOP 34
#define SREC_AREA 144                           /* three bands of 48 */

/* the playhead's tick in the loop (from its "1"); -1 stopped */
static int32_t srec_playhead(void)
{
    uint32_t len = srec.length;
    if (!live.clock.running || !len) {
        return -1;
    }
    return (int32_t)((live.clock.tick % len + len - srec_pat()->phase % len) % len);
}

static void srec_title(void)
{
    char t[24];
    copy_text(t, srec.grid ? "BEAT GRID  T" : "STEP REC  T", sizeof t);
    int_text(srec.track + 1, t + text_len(t));
    cv_begin(240, SREC_TOP, C_BLACK);
    cv_text(8, 6, &FONT_B, t, C_HI);
    char c[16];
    if (srec.grid) {
        copy_text(c, "BAR ", sizeof c);
        int_text(srec.page + 1, c + 4);
    } else {                                    /* the step the next note goes to: bar.beat.step */
        int_text(srec.cursor / 16 + 1, c);
        uint32_t k = text_len(c);
        c[k++] = '.';
        int_text(srec.cursor % 16 / 4 + 1, c + k);
        k = text_len(c);
        c[k++] = '.';
        int_text(srec.cursor % 4 + 1, c + k);
    }
    cv_text(232 - text_w(&FONT_B, c), 6, &FONT_B, c, srec.grid ? C_HI : C_YELLOW);
    cv_rect(0, SREC_TOP - 2, 240, 1, C_LINE);
    cv_blit(0, 0);
}

/* a synth track: the loop as a roll, the cursor's step (yellow), the step just played (yellow notes) */
static void srec_draw_roll(void)
{
    const ols_pattern_t *p = srec_pat();
    uint32_t len = srec.length > p->length ? srec.length : p->length;
    uint32_t span = (uint32_t)(srec.cursor + 1u) * SREC_STEP;
    len = span > len ? (span + OLS_TICKS_PER_BAR - 1u) / OLS_TICKS_PER_BAR * OLS_TICKS_PER_BAR : len;
    len = len ? len : OLS_TICKS_PER_BAR;
    int lo = 127, hi = 0;
    for (uint32_t i = 0; i < p->count; i++) {
        lo = p->n[i].note < lo ? p->n[i].note : lo;
        hi = p->n[i].note > hi ? p->n[i].note : hi;
    }
    if (hi < lo) {
        lo = 54;
        hi = 66;
    }
    if (hi - lo < 11) {
        lo = (lo + hi) / 2 - 6 < 0 ? 0 : (lo + hi) / 2 - 6;
        hi = lo + 11;
    }
    int32_t rows = hi - lo + 1, rh = SREC_AREA / rows < 2 ? 2 : SREC_AREA / rows;
    int32_t head = srec_playhead();
    for (int32_t band = 0; band < SREC_AREA; band += 48) {
        cv_begin(240, 48, C_BLACK);
        cv_oy -= band;
        for (uint32_t b = 0; b * OLS_TICKS_PER_BAR < len; b++) {
            cv_rect(4 + (int32_t)(b * OLS_TICKS_PER_BAR * 232u / len), 0, 1, SREC_AREA, C_LINE);
        }
        int32_t cx = 4 + (int32_t)((uint32_t)srec.cursor * SREC_STEP * 232u / len);
        int32_t cw = (int32_t)(SREC_STEP * 232u / len);
        cv_rect(cx, 0, cw < 2 ? 2 : cw, SREC_AREA, RGB(60, 52, 10));   /* the step to come: a dark yellow column */
        for (uint32_t i = 0; i < p->count; i++) {
            const ols_note_t *n = &p->n[i];
            int32_t x = 4 + (int32_t)(n->tick * 232u / len), w = (int32_t)(n->len * 232u / len);
            int32_t y = (hi - n->note) * SREC_AREA / rows;
            int last = srec.pn && n->tick == srec.pstep * SREC_STEP;
            cv_rect(x, y, w < 2 ? 2 : w, rh - 1, last ? C_YELLOW : C_MINT);
        }
        if (head >= 0) {
            cv_rect(3 + (int32_t)((uint32_t)head * 232u / len), 0, 2, SREC_AREA, C_RED);
        }
        cv_oy += band;
        cv_blit(0, SREC_TOP + band);
    }
}

/* a drum track: the bar's 16 steps, a row an instrument (the one picked first, then those with hits) */
static void srec_draw_grid(void)
{
    const ols_pattern_t *p = srec_pat();
    uint8_t row[6];
    uint32_t nr = 0;
    row[nr++] = srec.inst;
    uint32_t from = (uint32_t)srec.page * OLS_TICKS_PER_BAR, to = from + OLS_TICKS_PER_BAR;
    for (uint32_t i = 0; i < p->count && nr < 6u; i++) {
        uint32_t j = 0;
        while (j < nr && row[j] != p->n[i].note) {
            j++;
        }
        if (j == nr && p->n[i].tick >= from && p->n[i].tick < to) {
            row[nr++] = p->n[i].note;
        }
    }
    int32_t head = srec_playhead();
    int32_t head_step = head >= 0 && (uint32_t)head >= from && (uint32_t)head < to
                            ? (int32_t)(((uint32_t)head - from) / SREC_STEP) : -1;
    for (int32_t band = 0; band < SREC_AREA; band += 48) {
        cv_begin(240, 48, C_BLACK);
        cv_oy -= band;
        for (uint32_t r = 0; r < nr; r++) {
            int32_t y = 2 + (int32_t)r * 24;
            char t[12];
            cv_text(4, y + 5, &FONT_XS, grid_inst_name(row[r], t), r == 0 ? C_YELLOW : C_GRAY);
            for (uint32_t s = 0; s < OLS_STEPS_PER_BAR; s++) {
                int32_t x = 80 + (int32_t)s * 10;
                int hit = 0;
                for (uint32_t i = 0; i < p->count; i++) {
                    if (p->n[i].note == row[r] && p->n[i].tick >= from + s * SREC_STEP
                        && p->n[i].tick < from + (s + 1u) * SREC_STEP) {
                        hit = 1;
                    }
                }
                uint16_t c = hit ? (r == 0 ? C_YELLOW : C_MINT) : (s % 4u == 0 ? RGB(60, 60, 70) : RGB(34, 34, 40));
                if ((int32_t)s == head_step) {
                    c = hit ? C_WHITE : C_RED;
                }
                cv_rect(x, y + 3, 8, 16, c);
            }
        }
        cv_oy += band;
        cv_blit(0, SREC_TOP + band);
    }
}

static void srec_draw(void)
{
    if (srec.drawn) {
        return;
    }
    srec.drawn = 1;
    srec_title();
    if (srec.grid) {
        srec_draw_grid();
    } else {
        srec_draw_roll();
    }
    cv_begin(240, 240 - SREC_TOP - SREC_AREA, C_BLACK);
    cv_rect(0, 0, 240, 1, C_LINE);
    char h[40];
    if (srec.grid) {
        char t[12];
        copy_text(h, "SELECT: ", sizeof h);
        text_cat(h, grid_inst_name(srec.inst, t));
        cv_text(8, 8, &FONT_B, h, C_YELLOW);
        copy_text(h, "OCT: BAR  ", sizeof h);
        text_cat(h, BTN_NAME[B_EDIT]);
        text_cat(h, ": CLEAR ROW");
    } else {
        copy_text(h, BTN_NAME[BTN_VALIDATE], sizeof h);
        text_cat(h, ": REST / HELD: TIE");
        cv_text(8, 8, &FONT_B, h, srec.win ? C_YELLOW : C_HI);
        copy_text(h, BTN_NAME[B_EDIT], sizeof h);
        text_cat(h, ": BACK");
    }
    cv_text(8, 34, &FONT_XS, h, C_GRAY);
    help_menu_out(46, C_GRAY);
    cv_blit(0, SREC_TOP + SREC_AREA);
}
