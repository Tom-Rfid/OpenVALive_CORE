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
 *   FX           NOTE GRID, then NOTE AUTO, then back: as the beat grid, a row a note (B down to C), its three octaves
 *                its lanes
 *
 * A drum track: the BEAT GRID, the kit in 6 rows of families (KICK, SNARE, HATS, TOMS, CYMBAL, PERC), each row cut in
 * lanes, an instrument each (its colour); the bar's 16 steps across; a cursor on a lane and a step.
 *   SELECT       the step (left / right)                PRESET    the lane, through every row (the keys' instrument)
 *   EDIT         tapped: the cursor's hit in / out; held + SELECT: the hit moves a step
 *   SEL          the lane's hits on this bar out        K1 / K2   the step cut in 1-4 hits / its velocity
 *   a key        (the default) plays and goes on the cursor's step in its own lane; again: out (the cursor stays)
 *   FX           the keys' modes: AUTO (a key writes, then the next step; EDIT a rest), 16 KEYS (the white keys the
 *                lane's steps, as a TR), back       ALGO   right: the cursor's hit in, left: out
 *   the black keys play the kit                          OCT- / OCT+  the bar before / after (an empty track: a new bar)
 *   PLAY, REC, menu buttons: as above
 * The Live Core does the changes (LIVE_NOTE_EDIT STEP_*): it may be playing. */

#define SREC_HELD 1u                            /* (a window note) still held */
#define SREC_PREV 2u                            /* held from the step before: taken only if held to the window's end */
#define SREC_OUT 4u                             /* not taken (a brush, or a late release) */
#define SREC_BRUSH_MS 25u
#define SREC_STEP 24u                           /* ticks a step (1/16) */
#define SREC_STEPS_MAX (OLS_MAX_TICKS / SREC_STEP)

/* the beat grid's rows: the kit's instruments in 6 families (General MIDI drum notes: the kit's keys); in a row each
 * one its colour and height in the cell (K3 picks it) */
#define GRID_SUBS 4u
static const struct {
    const char *row;
    uint8_t n;
    uint8_t note[GRID_SUBS];
    const char *name[GRID_SUBS];
} GRID_ROW[] = {
    { "KICK", 1, { 36 }, { "KICK" } },
    { "SNARE", 3, { 38, 40, 39 }, { "SNARE", "SNARE 2", "CLAP" } },
    { "HATS", 3, { 42, 46, 44 }, { "CLOSED HAT", "OPEN HAT", "PEDAL HAT" } },
    { "TOMS", 4, { 50, 48, 45, 41 }, { "TOM HIGH", "TOM MID", "TOM LOW", "TOM FLOOR" } },
    { "CYMBAL", 2, { 49, 51 }, { "CRASH", "RIDE" } },
    { "PERC", 4, { 37, 56, 75, 54 }, { "RIM", "COWBELL", "CLAVES", "TAMBOURINE" } },
};
#define GRID_INSTS (sizeof GRID_ROW / sizeof GRID_ROW[0])   /* (rows) */
static const uint16_t SUB_COL[GRID_SUBS] = { 0xFFE0u, 0x2FF5u, 0x461Fu, 0xF81Fu };   /* yellow, mint, blue, pink */

/* the row and place in it of a kit note; 0: none */
static int grid_find(uint8_t note, uint32_t *row, uint32_t *sub)
{
    for (uint32_t r = 0; r < GRID_INSTS; r++) {
        for (uint32_t k = 0; k < GRID_ROW[r].n; k++) {
            if (GRID_ROW[r].note[k] == note) {
                *row = r;
                *sub = k;
                return 1;
            }
        }
    }
    return 0;
}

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

static void grid_auto_note(uint8_t note, uint8_t vel);

/* a note played on the track (send_note_on) */
static void srec_heard(uint8_t note, uint8_t vel)
{
    if (srec.ngrid) {                           /* NOTE GRID: only AUTO hears the keys (they write on the cursor) */
        grid_auto_note(note, vel);
        return;
    }
    if (srec.grid) {
        srec.inst = note;                       /* a key or pad of the kit: its instrument, the cursor on its row */
        uint32_t r, k;
        if (grid_find(note, &r, &k)) {
            srec.row = (uint8_t)r;
            srec.oct = (uint8_t)k;
        }
        grid_auto_note(note, vel);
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
    uint32_t r, k;
    if (grid_find(note, &r, &k)) {
        return GRID_ROW[r].name[k];
    }
    copy_text(t, "NOTE ", 8);
    int_text(note, t + 5);
    return t;
}

/* ---------------------------------------------------------------- the grids
 * BEAT GRID (a drum track) and NOTE GRID (a synth track, FX): every row on the screen in a fixed order (the kit's
 * instruments; the 12 notes from B down to C), the 16 steps of the bar shown across. A cursor: SELECT the step,
 * PRESET the row, EDIT a hit in or out; K1 cuts the step in 1-4 hits, K2 its velocity; NOTE GRID: K3 the octave
 * (three, each its colour: high on top). The white keys are the cursor row's 16 steps, as before. */
#define GRID_SHOWN 8u                           /* rows on the screen at once (it scrolls with the cursor) */
enum { GRID_COLUMN, GRID_AUTO, GRID_STEPS, GRID_MODES };   /* the keys' modes (srec.autom), FX in turn */

static uint32_t grid_rows(void) { return srec.grid ? (uint32_t)GRID_INSTS : 12u; }

static uint8_t ngrid_base(void)                 /* NOTE GRID's lowest C: from the line's octave, three octaves up */
{
    int32_t b = 36 + 12 * ((int32_t)set.octave[srec.track] + srec.nshift);
    return (uint8_t)(b < 0 ? 0 : (b > 84 ? 84 : b));
}

/* a row's lanes: BEAT GRID its instruments, NOTE GRID its three octaves (the high on top) */
static uint32_t grid_lanes(uint32_t row)
{
    return srec.grid ? GRID_ROW[row % GRID_INSTS].n : 3u;
}

/* the pitch of a row's lane k (0: the top one) */
static uint8_t grid_pitch(uint32_t row, uint32_t k)
{
    if (srec.grid) {
        uint32_t r = row % GRID_INSTS;
        return GRID_ROW[r].note[k < GRID_ROW[r].n ? k : 0u];
    }
    return (uint8_t)(ngrid_base() + 12u * (2u - k % 3u) + (11u - row % 12u));
}

/* the note of pitch on step s, or 0 */
static const ols_note_t *grid_note(uint32_t s, uint8_t pitch)
{
    const ols_pattern_t *p = srec_pat();
    for (uint32_t i = 0; i < p->count; i++) {
        if (p->n[i].note == pitch && p->n[i].tick >= s * SREC_STEP && p->n[i].tick < (s + 1u) * SREC_STEP) {
            return &p->n[i];
        }
    }
    return 0;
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
    if (!srec.open || !(srec.grid || srec.ngrid) || srec.autom != GRID_STEPS) {
        return 0;                               /* (COLUMN, AUTO: the keys play and write on the cursor) */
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
        srec.inst = GRID_ROW[0].note[0];
    }
    srec.ngrid = 0;
    srec.col = 0;
    srec.oct = 1;
    srec.autom = srec.auto_wait = srec.edit_moved = 0;
    srec.nshift = 0;
    srec.row = 0;
    srec.top = 0;
    if (srec.grid) {                            /* the cursor on the instrument picked before */
        uint32_t r, k;
        srec.oct = 0;
        if (grid_find(srec.inst, &r, &k)) {
            srec.row = (uint8_t)r;
            srec.oct = (uint8_t)k;
        }
    }
    srec.buttons = plat_buttons();
    srec.keys = 0;
    send_live(LIVE_NOTE_EDIT, NOTE_EDIT_BEGIN, 0, 0.0f, (uint8_t)t);   /* one undo step for it all */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    app_say(srec.grid ? "BEAT GRID" : "STEP REC", srec.grid ? "" : "FX: NOTE GRID");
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
    lit |= 1u << BTN_PAGES;                     /* FX: the modes (AUTO) */
    if ((srec.grid || srec.ngrid) && srec.autom == GRID_STEPS) {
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

/* the cursor one step on (AUTO): round the bar into the next (an empty track's loop grows, to 12 bars) */
static void grid_step_on(void)
{
    srec.col++;
    if (srec.col >= OLS_STEPS_PER_BAR) {
        srec.col = 0;
        uint32_t bars = srec.length / OLS_TICKS_PER_BAR;
        if ((uint32_t)srec.page + 1u < bars || (srec.grow && srec.page + 1u < OLS_MAX_BARS)) {
            srec.page++;
        } else {
            srec.page = 0;
        }
    }
    srec.drawn = 0;
}

/* COLUMN / AUTO: a key played goes on the cursor's step, in its own lane (a kick in KICK, a snare in SNARE). COLUMN:
 * the same again takes it out, the cursor stays; AUTO: written (a chord: all of it), the cursor moves on once every key
 * is let go */
static void grid_auto_note(uint8_t note, uint8_t vel)
{
    if (srec.autom == GRID_STEPS) {
        return;
    }
    uint32_t s = (uint32_t)srec.page * OLS_STEPS_PER_BAR + srec.col;
    if (!srec_reach(s)) {
        return;
    }
    if (srec.autom == GRID_COLUMN || !grid_note(s, note)) {
        srec_send(NOTE_EDIT_STEP_TOGGLE, (uint16_t)(note | (uint32_t)(vel ? vel : 100u) << 7),
                  (float)(s * SREC_STEP + (SREC_STEP / 2u) * (uint32_t)NOTE_EDIT_LEN_UNIT));
    }
    if (srec.ngrid) {                           /* the cursor on that note's lane, when it is in the grid's octaves */
        int32_t d = (int32_t)note - (int32_t)ngrid_base();
        if (d >= 0 && d < 36) {
            srec.row = (uint8_t)(11 - d % 12);
            srec.oct = (uint8_t)(2 - d / 12);
            srec.top = (uint8_t)(srec.row < srec.top ? srec.row
                                                     : (srec.row >= srec.top + GRID_SHOWN ? srec.row - GRID_SHOWN + 1u : srec.top));
        }
        srec.inst = note;
    }
    srec.auto_wait = srec.autom == GRID_AUTO;
}

/* the cursor's lane: its pitch the one the keys and EDIT put in */
static void grid_row_set(uint32_t row)
{
    srec.row = (uint8_t)row;
    if (srec.row < srec.top) {
        srec.top = srec.row;
    } else if (srec.row >= srec.top + GRID_SHOWN) {
        srec.top = (uint8_t)(srec.row - GRID_SHOWN + 1u);
    }
    if (srec.oct >= grid_lanes(srec.row)) {
        srec.oct = 0;
    }
    srec.inst = grid_pitch(srec.row, srec.oct);
    push_event(EV_NOTE_ON, srec.track, srec.inst, 100, 0, 0.0f);   /* (heard) */
    push_event(EV_NOTE_OFF, srec.track, srec.inst, 0, 0, 0.0f);
    srec.drawn = 0;
}

/* PRESET: one lane up / down, through every row's lanes */
static void grid_lane_step(int32_t d)
{
    int32_t row = srec.row, k = srec.oct + d;
    if (k < 0) {
        if (row == 0) {
            return;
        }
        row--;
        k = (int32_t)grid_lanes((uint32_t)row) - 1;
    } else if (k >= (int32_t)grid_lanes((uint32_t)row)) {
        if (row + 1 >= (int32_t)grid_rows()) {
            return;
        }
        row++;
        k = 0;
    }
    srec.oct = (uint8_t)k;
    grid_row_set((uint32_t)row);
}

/* EDIT held + SELECT: the cursor's hit moves a step, the cursor with it (its velocity and cut kept) */
static void grid_move_hit(int32_t d)
{
    uint32_t bar0 = (uint32_t)srec.page * OLS_STEPS_PER_BAR, s = bar0 + srec.col;
    int32_t to = (int32_t)srec.col + d;
    const ols_note_t *n = grid_note(s, srec.inst);
    if (!n || to < 0 || to >= (int32_t)OLS_STEPS_PER_BAR || grid_note(bar0 + (uint32_t)to, srec.inst)) {
        return;
    }
    uint32_t vel = n->vel, hits = n->ratchet, t = bar0 + (uint32_t)to;
    srec_send(NOTE_EDIT_STEP_TOGGLE, (uint16_t)(srec.inst | 100u << 7),
              (float)(s * SREC_STEP + (SREC_STEP / 2u) * (uint32_t)NOTE_EDIT_LEN_UNIT));
    srec_send(NOTE_EDIT_STEP_TOGGLE, (uint16_t)(srec.inst | vel << 7),
              (float)(t * SREC_STEP + (SREC_STEP / 2u) * (uint32_t)NOTE_EDIT_LEN_UNIT));
    if (hits > 1u) {
        srec_send(NOTE_EDIT_STEP_RATCHET, (uint16_t)(srec.inst | hits << 7), (float)(t * SREC_STEP));
    }
    srec.col = (uint8_t)to;
}

static void grid_input(uint32_t pressed, uint32_t released, uint32_t buttons)
{
    touch_poll();
    uint32_t keys = touch_keys(), steps = 0;
    if (srec.autom == GRID_STEPS) {             /* the 16 white keys: the cursor lane's steps */
        for (uint32_t w = 0; w < OLS_STEPS_PER_BAR && w < WHITE_KEYS; w++) {
            steps |= 1u << WHITE_KEY[w];
        }
    }
    uint32_t struck = keys & ~srec.keys & steps;
    srec.keys = keys;
    for (uint32_t k = 0; struck; k++) {
        if ((struck >> k) & 1u) {
            struck &= ~(1u << k);
            srec.col = (uint8_t)white_index(k);
            srec_grid_key(k, touch_vel(k));
        }
    }
    if (srec.grid || srec.autom != GRID_STEPS) {
        scan_keys(keys & ~steps, 0);            /* the other keys play (COLUMN, AUTO: and write on the cursor) */
        ui.keys = keys & ~steps;
    }
    if (srec.auto_wait && !keys) {              /* AUTO: every key let go, the next step */
        srec.auto_wait = 0;
        grid_step_on();
    }
    uint32_t bar0 = (uint32_t)srec.page * OLS_STEPS_PER_BAR, s = bar0 + srec.col;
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
    if (pressed & (1u << B_EDIT)) {
        srec.edit_moved = 0;
    }
    int32_t turn = plat_enc(EN_SELECT);
    if (turn && ((buttons >> B_EDIT) & 1u)) {   /* EDIT held + SELECT: the hit moves */
        grid_move_hit(turn > 0 ? 1 : -1);
        srec.edit_moved = 1;
        srec.drawn = 0;
    } else if (turn) {                          /* SELECT: the step */
        srec.col = (uint8_t)clamp((int32_t)srec.col + (turn > 0 ? 1 : -1), 0, OLS_STEPS_PER_BAR - 1);
        srec.drawn = 0;
    }
    s = bar0 + srec.col;
    if ((released & (1u << B_EDIT)) && !srec.edit_moved) {
        if (srec.autom == GRID_AUTO) {          /* AUTO: EDIT a rest, the next step */
            grid_step_on();
        } else if (srec_reach(s)) {             /* the cursor's hit in / out */
            srec_send(NOTE_EDIT_STEP_TOGGLE, (uint16_t)(srec.inst | 100u << 7),
                      (float)(s * SREC_STEP + (SREC_STEP / 2u) * (uint32_t)NOTE_EDIT_LEN_UNIT));
            if (!grid_note(s, srec.inst)) {
                push_event(EV_NOTE_ON, srec.track, srec.inst, 100, 0, 0.0f);
                push_event(EV_NOTE_OFF, srec.track, srec.inst, 0, 0, 0.0f);
            }
        }
    }
    if (pressed & (1u << BTN_VALIDATE)) {       /* SEL: the cursor lane's hits on this bar out */
        for (uint32_t w = 0; w < OLS_STEPS_PER_BAR; w++) {
            if (grid_note(bar0 + w, srec.inst)) {
                srec_send(NOTE_EDIT_STEP_TOGGLE, (uint16_t)(srec.inst | 100u << 7),
                          (float)((bar0 + w) * SREC_STEP + SREC_STEP * (uint32_t)NOTE_EDIT_LEN_UNIT));
            }
        }
        app_say("CLEAR LANE", "THIS BAR");
    }
    turn = plat_enc(EN_PRESET);
    if (turn) {                                 /* PRESET: the lane (every row's, in order) */
        grid_lane_step(turn > 0 ? 1 : -1);
    }
    turn = plat_enc(EN_ALGO);
    if (turn && srec_reach(s) && (turn > 0) != (grid_note(s, srec.inst) != 0)) {   /* ALGO: right the cursor's hit
                                                 * in, left out */
        srec_send(NOTE_EDIT_STEP_TOGGLE, (uint16_t)(srec.inst | 100u << 7),
                  (float)(s * SREC_STEP + (SREC_STEP / 2u) * (uint32_t)NOTE_EDIT_LEN_UNIT));
    }
    turn = plat_enc(EN_K3);
    if (turn && srec.ngrid) {                   /* K3: the NOTE GRID's three octaves up / down (the SMK-37's keys
                                                 * reach further) */
        int32_t b = 36 + 12 * ((int32_t)set.octave[srec.track] + srec.nshift + (turn > 0 ? 1 : -1));
        if (b >= 0 && b <= 84) {
            srec.nshift = (int8_t)(srec.nshift + (turn > 0 ? 1 : -1));
            srec.inst = grid_pitch(srec.row, srec.oct);
            char o[16] = "C";
            int_text(ngrid_base() / 12 - 1, o + 1);
            text_cat(o, " - B");
            int_text(ngrid_base() / 12 + 1, o + text_len(o));
            app_say("OCTAVES", o);
            srec.drawn = 0;
        }
    }
    const ols_note_t *n = grid_note(s, srec.inst);
    for (uint32_t k = 0; k < 2u; k++) {
        turn = plat_enc((int)(EN_K1 + k));
        if (!turn || !n) {
            continue;                           /* (K1, K2: on a hit) */
        }
        if (k == 0u) {                          /* K1: the step cut in 1..4 hits */
            uint32_t r = (uint32_t)clamp((int32_t)n->ratchet + (turn > 0 ? 1 : -1), 1, 4);
            srec_send(NOTE_EDIT_STEP_RATCHET, (uint16_t)(srec.inst | r << 7), (float)(s * SREC_STEP));
            static const char *const CUT[4] = { "x1", "x2 (1/32)", "x3 (TRIPLET)", "x4 (1/64)" };
            app_say("HITS", CUT[r - 1u]);
        } else {                                /* K2: its velocity */
            int32_t v = clamp((int32_t)n->vel + (turn > 0 ? 8 : -8), 1, 127);
            srec_send(NOTE_EDIT_STEP_VEL, (uint16_t)(srec.inst | (uint32_t)v << 7), (float)(s * SREC_STEP));
            say_int("VELOCITY", v, "");
        }
    }
}

static void srec_input(void)
{
    uint32_t buttons = plat_buttons();
    uint32_t pressed = buttons & ~srec.buttons, released = srec.buttons & ~buttons;
    srec.buttons = buttons;
    if (pressed & (1u << BTN_PAGES)) {          /* FX: BEAT GRID <-> AUTO; a synth track: KEYS -> GRID -> AUTO */
        if (srec.win) {
            srec_take_window();
        }
        if (srec.grid) {
            srec.autom = (uint8_t)((srec.autom + 1u) % GRID_MODES);
        } else if (!srec.ngrid) {
            srec.ngrid = 1;
            srec.autom = GRID_COLUMN;
            srec.row = 0;
            srec.oct = 1;
            srec.top = 0;
            srec.col = (uint8_t)(srec.cursor % OLS_STEPS_PER_BAR);
            srec.page = (uint8_t)(srec.cursor / OLS_STEPS_PER_BAR);
            srec.inst = grid_pitch(srec.row, srec.oct);
        } else if (srec.autom + 1u < GRID_MODES) {
            srec.autom++;
        } else {
            srec.ngrid = 0;
            srec.autom = GRID_COLUMN;
        }
        srec.auto_wait = 0;
        srec.keys = 0;
        srec.drawn = 0;
        static const char *const MODE[GRID_MODES] = { "KEYS: ON THE STEP", "AUTO: THEN THE NEXT", "16 KEYS: THE STEPS" };
        app_say(srec.grid ? "BEAT GRID" : (srec.ngrid ? "NOTE GRID" : "STEP REC"),
                srec.grid || srec.ngrid ? MODE[srec.autom] : "KEYS");
        pressed &= ~(1u << BTN_PAGES);
    }
    if (pressed & (MENU_BUTTONS | (1u << B_REC))) {   /* REC again, or a menu button: done */
        srec_close();
        return;
    }
    if (pressed & (1u << B_PLAY)) {
        send_live(LIVE_PLAY_TOGGLE, 0, 0, 0.0f, 0);
    }
    if (srec.grid || srec.ngrid) {              /* the 16 white keys are the cursor row's steps, the others play */
        grid_input(pressed, released, buttons);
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
    if (live.clock.running || live.changes != srec.changes) {
        srec.changes = live.changes;
        srec.drawn = 0;                         /* (the playhead; an edit the Live Core has just made) */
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
    copy_text(t, srec.grid ? (srec.autom == GRID_AUTO ? "AUTO T" : "BEAT T")
                           : (srec.ngrid ? (srec.autom == GRID_AUTO ? "AUTO T" : "NOTE T") : "STEP REC  T"), sizeof t);
    int_text(srec.track + 1, t + text_len(t));
    cv_begin(240, SREC_TOP, C_BLACK);
    cv_text(8, 6, &FONT_B, t, C_HI);
    char c[24];
    if (srec.grid || srec.ngrid) {              /* three framed boxes: the bar, the cursor's beat.step, its hit's
                                                 * velocity and cut ("-": no hit) */
        char box[3][12];
        copy_text(box[0], "BAR ", 12);
        int_text(srec.page + 1, box[0] + 4);
        int_text(srec.col / 4 + 1, box[1]);
        text_cat(box[1], ".");
        int_text(srec.col % 4 + 1, box[1] + text_len(box[1]));
        const ols_note_t *n = grid_note((uint32_t)srec.page * OLS_STEPS_PER_BAR + srec.col, srec.inst);
        if (n) {
            copy_text(box[2], "V", 12);
            int_text(n->vel, box[2] + 1);
            if (n->ratchet > 1u) {
                text_cat(box[2], " x");
                int_text(n->ratchet, box[2] + text_len(box[2]));
            }
        } else {
            copy_text(box[2], "-", 12);
        }
        int32_t x = 236;
        for (int b = 2; b >= 0; b--) {
            int32_t w = text_w(&FONT_XS, box[b]) + 8;
            x -= w;
            cv_rect(x, 5, w, 1, C_GRAY);
            cv_rect(x, 23, w, 1, C_GRAY);
            cv_rect(x, 5, 1, 19, C_GRAY);
            cv_rect(x + w - 1, 5, 1, 19, C_GRAY);
            cv_text(x + 4, 8, &FONT_XS, box[b], b == 2 && n ? C_YELLOW : C_HI);
            x -= 3;
        }
    } else {                                    /* the step the next note goes to: bar.beat.step */
        int_text(srec.cursor / 16 + 1, c);
        uint32_t k = text_len(c);
        c[k++] = '.';
        int_text(srec.cursor % 16 / 4 + 1, c + k);
        k = text_len(c);
        c[k++] = '.';
        int_text(srec.cursor % 4 + 1, c + k);
        cv_text(232 - text_w(&FONT_B, c), 6, &FONT_B, c, C_YELLOW);
    }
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

/* the grids: the rows (6 families / the 12 notes, GRID_SHOWN at once), each cut in its lanes (BEAT GRID its
 * instruments, NOTE GRID its three octaves, high on top), each lane its colour; the bar's 16 steps across; a cut step
 * shows its hits side by side; the cursor's lane a light band, its step a white frame; the playing step red */
static void srec_draw_grid(void)
{
    static const char *const NOTE_NAME[12] = { "B", "A#", "A", "G#", "G", "F#", "F", "E", "D#", "D", "C#", "C" };
    static const uint16_t OCT_COL[3] = { C_YELLOW, C_MINT, RGB(70, 130, 255) };   /* high, mid, low */
    uint32_t from = (uint32_t)srec.page * OLS_STEPS_PER_BAR;
    int32_t head = srec_playhead();
    int32_t head_step = head >= 0 && (uint32_t)head / SREC_STEP >= from && (uint32_t)head / SREC_STEP < from + 16u
                            ? (int32_t)((uint32_t)head / SREC_STEP - from) : -1;
    const uint32_t shown = grid_rows() < GRID_SHOWN ? grid_rows() : GRID_SHOWN;
    uint32_t lanes_shown = 0;                   /* every lane the same height (a row as tall as its lanes) */
    for (uint32_t r = 0; r < shown && srec.top + r < grid_rows(); r++) {
        lanes_shown += grid_lanes(srec.top + r);
    }
    const int32_t LH = (int32_t)((SREC_AREA - shown) / (lanes_shown ? lanes_shown : 1u)), X0 = 46, CW = 12;
    for (int32_t band = 0; band < SREC_AREA; band += 48) {
        cv_begin(240, 48, C_BLACK);
        cv_oy -= band;
        int32_t y = 0;
        for (uint32_t r = 0; r < shown && srec.top + r < grid_rows(); r++) {
            uint32_t row = srec.top + r, lanes = grid_lanes(row);
            int32_t lh = LH, rh = LH * (int32_t)lanes + 1;
            int here = row == srec.row;
            cv_text(2, y + rh / 2 - 6, &FONT_XS, srec.grid ? GRID_ROW[row].row : NOTE_NAME[row],
                    here ? C_YELLOW : C_GRAY);
            for (uint32_t k = 0; k < lanes; k++) {
                int32_t ly = y + (int32_t)k * lh;
                int cur = here && k == srec.oct;
                uint16_t col = srec.grid ? SUB_COL[k] : OCT_COL[k];
                uint8_t pitch = grid_pitch(row, k);
                for (uint32_t c = 0; c < OLS_STEPS_PER_BAR; c++) {
                    int32_t x = X0 + (int32_t)c * CW;
                    uint16_t bg = (int32_t)c == head_step ? RGB(110, 20, 20)
                                  : (cur ? RGB(60, 56, 90) : (c % 4u == 0 ? RGB(48, 48, 58) : RGB(30, 30, 36)));
                    cv_rect(x, ly, CW - 2, lh - 1, bg);
                    const ols_note_t *n = grid_note(from + c, pitch);
                    if (n) {                                            /* (softer: dimmer) */
                        uint16_t vc = col;
                        if (n->vel < 100u) {
                            uint32_t f = 64u + n->vel * 192u / 100u;
                            vc = (uint16_t)((((col >> 11) * f >> 8) << 11) | ((((col >> 5) & 63u) * f >> 8) << 5)
                                            | ((col & 31u) * f >> 8));
                        }
                        uint32_t hits = n->ratchet > 1u ? n->ratchet : 1u;
                        int32_t hw = (CW - 2) / (int32_t)hits;
                        for (uint32_t h = 0; h < hits; h++) {
                            cv_rect(x + (int32_t)h * hw, ly, hw - (hits > 1u ? 1 : 0), lh - 1, vc);
                        }
                    }
                    if (cur && c == srec.col) {                         /* the cursor: a white frame */
                        cv_rect(x - 1, ly - 1, CW, 1, C_WHITE);
                        cv_rect(x - 1, ly + lh - 1, CW, 1, C_WHITE);
                        cv_rect(x - 1, ly - 1, 1, lh + 1, C_WHITE);
                        cv_rect(x + CW - 2, ly - 1, 1, lh + 1, C_WHITE);
                    }
                }
            }
            y += rh;
            if (r + 1u < shown && srec.top + r + 1u < grid_rows()) {
                cv_rect(X0 - 2, y - 1, 242 - X0, 1, RGB(150, 150, 160));   /* a light line between the families */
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
    if (srec.grid || srec.ngrid) {
        srec_draw_grid();
    } else {
        srec_draw_roll();
    }
    cv_begin(240, 240 - SREC_TOP - SREC_AREA, C_BLACK);
    cv_rect(0, 0, 240, 1, C_LINE);
    char h[40];
    if (srec.grid || srec.ngrid) {               /* the bars (the one shown lit), then what the controls do */
        uint32_t bars = srec.length / OLS_TICKS_PER_BAR;
        bars = bars ? bars : 1u;
        for (uint32_t b = 0; b < bars; b++) {
            cv_rect(8 + (int32_t)b * 14, 6, 12, 8, b == srec.page ? C_YELLOW : RGB(60, 60, 70));
        }
        char c[12];
        int_text(srec.page + 1, c);
        text_cat(c, "/");
        int_text((int32_t)bars, c + text_len(c));
        cv_text(232 - text_w(&FONT_XS, c), 4, &FONT_XS, c, C_HI);
        static const char *const KEYS_DO[GRID_MODES] = { "KEYS: ON THE STEP  ", "KEYS: WRITE, NEXT  ",
                                                         "16 KEYS: STEPS  " };
        copy_text(h, KEYS_DO[srec.autom], sizeof h);
        text_cat(h, BTN_NAME[B_EDIT]);
        text_cat(h, srec.autom == GRID_AUTO ? " REST" : " HIT");
        cv_text(8, 20, &FONT_XS, h, C_HI);
        copy_text(h, srec.ngrid ? "K1 CUT K2 VEL K3 OCT  FX MODE" : "K1 CUT K2 VEL  FX MODE  ", sizeof h);
        if (srec.grid) {
            text_cat(h, GRID_ROW[srec.row].name[srec.oct]);
        }
    } else {
        copy_text(h, BTN_NAME[BTN_VALIDATE], sizeof h);
        text_cat(h, ": REST / HELD: TIE");
        cv_text(8, 8, &FONT_B, h, srec.win ? C_YELLOW : C_HI);
        copy_text(h, BTN_NAME[B_EDIT], sizeof h);
        text_cat(h, ": BACK  FX: NOTE GRID");
    }
    cv_text(8, 34, &FONT_XS, h, C_GRAY);
    help_menu_out(46, C_GRAY);
    cv_blit(0, SREC_TOP + SREC_AREA);
}
