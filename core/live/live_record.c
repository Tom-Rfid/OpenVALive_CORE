/*
 * OpenVALive - Live Core
 * live_record.c : recording into a track, and Capture.
 *
 * Recording (REC while playing): a note enters the pattern when its key is
 * released, with its real length. A take (REC on .. off) is one undo step. Timing is kept as played (96 PPQN) while
 * the take runs; when it ends, QUANT recalls the take's notes to the grid (take_quantize): the first note on the
 * 16th and the whole take shifted as much (the gaps between notes as played), then each note a share of the way
 * (the force) to its grid line, so the loop sits in time and still sounds played. A note far from the grid (a third
 * of a step or more: a triplet, a push) is left where it is. AUTO finds rolls (two hits or more, each less than
 * 3/4 of a 16th after the last: a fast double too) and draws them to the 32nd or the 16th triplet, whichever their
 * pace is nearer; a flam (two hits within 5 ticks) moves as one, and so does a slide (hits each less than 9 ticks
 * after the last, faster than a 32nd: a glissando across the keys keeps the rhythm it was played with). A hit never lands on or before the one before it
 * (two quick hits stay two), and a note never lasts into the next one of the same pitch (very short, close notes
 * stay clean).
 *
 * Capture: every note played is kept in a ring of the last 128 notes,
 * recording or not, transport running or not. CAPTURE turns the last phrase
 * into the selected track's loop (a take: every note since the arm, the loop
 * lasting until it is taken):
 *   - transport running: the phrase keeps its place in the bars;
 *   - transport stopped: the first note becomes the downbeat, and the
 *     transport starts right where you are in the phrase, so the loop
 *     carries on in time with what you were playing.
 */
#include "live_internal.h"

#define PHRASE_GAP_TICKS (OLS_TICKS_PER_BAR + OLS_TICKS_PER_BAR / 2u)  /* a silence this long ends a phrase */

/* ---------------------------------------------------------------- the capture ring */

static uint32_t capture_now(const ols_live_t *L)
{
    return L->clock.running ? L->clock.tick : L->clock.free_tick;
}

static ols_capture_note_t *capture_at(ols_live_t *L, uint32_t age)
{
    /* age 0 = the newest note */
    uint32_t i = (L->cap_write + OLS_CAPTURE_NOTES - 1u - age) % OLS_CAPTURE_NOTES;
    return &L->cap[i];
}

static void capture_note_on(ols_live_t *L, int track, uint8_t note, uint8_t vel)
{
    ols_capture_note_t *c = &L->cap[L->cap_write];
    c->t = capture_now(L);
    c->len = 0;
    c->note = note;
    c->vel = vel;
    c->track = (uint8_t)track;
    c->on_grid = L->clock.running;
    L->cap_write = (uint16_t)((L->cap_write + 1u) % OLS_CAPTURE_NOTES);
    if (L->cap_count < OLS_CAPTURE_NOTES) {
        L->cap_count++;
    }
}

static void capture_note_off(ols_live_t *L, int track, uint8_t note)
{
    uint32_t now = capture_now(L);
    for (uint32_t age = 0; age < L->cap_count; age++) {
        ols_capture_note_t *c = capture_at(L, age);
        if (c->note == note && c->track == track && c->len == 0) {
            uint32_t len = now > c->t ? now - c->t : 1u;
            c->len = (uint16_t)(len > 0xFFFFu ? 0xFFFFu : len);
            return;
        }
    }
}

/* ---------------------------------------------------------------- recording */

#define FLAM_TICKS 5u                           /* hits this close are one (a flam): ~26 ms at 120 BPM */
#define SLIDE_GAP 9u                            /* hits closer than this, one after the other: a slide (a glissando,
                                                 * faster than any grid): it moves as one, as played */
#define ROLL_GAP (OLS_TICKS_PER_STEP * 3u / 4u)   /* hits closer than this, three or more: a roll */
#define ROLL_MIN 2u                             /* (a fast double is a roll of two) */

static uint32_t nearest(uint32_t pos, uint32_t grid)
{
    return (pos + grid / 2u) / grid * grid;
}

static void take_quantize(ols_live_t *L, ols_track_t *tr, uint32_t first);

/* LOOP EDIT's QUANTIZE: every note of the loop to the grid, as a take is (QUANT OFF: to the 16th) */
OLS_COLD void live_quantize_loop(ols_live_t *L, ols_track_t *tr)
{
    ols_pattern_t *p = &tr->pat;
    for (uint16_t i = 0; i < p->count; i++) {
        p->n[i].chance |= TAKE_MARK;
    }
    uint8_t q = L->quantize;
    L->quantize = q == OLS_QUANT_OFF ? OLS_QUANT_16 : q;
    take_quantize(L, tr, 0xFFFFu);
    L->quantize = q;
    L->changes++;
}

/* the marked notes of a track to the grid (see the top); the first note was at `first` (0xFFFF: unknown) */
static void take_quantize(ols_live_t *L, ols_track_t *tr, uint32_t first)
{
    ols_pattern_t *p = &tr->pat, *s = &L->scratch;
    s->length = p->length;
    s->count = 0;
    uint16_t kept = 0;
    for (uint16_t i = 0; i < p->count; i++) {   /* the take's notes out, in order */
        ols_note_t n = p->n[i];
        if (n.chance & TAKE_MARK) {
            n.chance &= (uint8_t)~TAKE_MARK;
            s->n[s->count++] = n;
        } else {
            p->n[kept++] = n;
        }
    }
    p->count = kept;
    if (s->count == 0u) {
        return;
    }
    if (L->quantize != OLS_QUANT_OFF) {
        int32_t len = (int32_t)p->length;
        if (first < p->length) {                /* the first note on the 16th, all the take with it */
            int32_t shift = (int32_t)nearest(first, OLS_TICKS_PER_STEP) - (int32_t)first;
            for (uint16_t i = 0; i < s->count; i++) {
                s->n[i].tick = (uint16_t)(((int32_t)s->n[i].tick + shift + len) % len);
            }
            pattern_sort(s);
        }
        /* the hits (a flam is one: lead[] its first note) and each hit's grid */
        uint8_t lead[OLS_PATTERN_NOTES], grid[OLS_PATTERN_NOTES];
        for (uint16_t i = 0; i < s->count; i++) {
            uint32_t gap = i > 0u ? (uint32_t)(s->n[i].tick - s->n[i - 1u].tick) : 0xFFFFu;
            int with = i > 0u && ((uint32_t)(s->n[i].tick - s->n[lead[i - 1]].tick) <= FLAM_TICKS || gap < SLIDE_GAP);
            lead[i] = (uint8_t)(with ? lead[i - 1] : i);   /* (a flam, or the next key of a slide: with its first) */
            grid[i] = OLS_TICKS_PER_STEP;
        }
        if (L->quantize == OLS_QUANT_AUTO) {   /* rolls: runs of hits, each close after the last */
            uint16_t i = 0;
            while (i < s->count) {
                uint16_t j = i, hits = 1;
                uint32_t last = s->n[i].tick;
                for (uint16_t k = (uint16_t)(i + 1u); k < s->count; k++) {
                    if (lead[k] != k) {
                        j = k;                          /* (a flam's second note: same hit) */
                        continue;
                    }
                    if ((uint32_t)s->n[k].tick - last >= ROLL_GAP) {
                        break;
                    }
                    last = s->n[k].tick;
                    hits++;
                    j = k;
                }
                if (hits >= ROLL_MIN) {
                    uint32_t pace = (last - s->n[i].tick) / (hits - 1u);
                    uint8_t g = pace * 2u < 12u + 16u ? 12u : 16u;   /* the 32nd or the 16th triplet */
                    for (uint16_t k = i; k <= j; k++) {
                        grid[k] = g;
                    }
                }
                i = (uint16_t)(j + 1u);
            }
        }
        int32_t force = L->quant_force;
        int32_t move = 0, prev = -1000;         /* prev: where the hit before landed (not wrapped) */
        for (uint16_t i = 0; i < s->count; i++) {
            int32_t pos = s->n[i].tick;
            if (lead[i] == i) {                 /* a hit: a share of the way to its grid line, unless far from it */
                int32_t g = grid[i];
                int32_t d = (int32_t)nearest((uint32_t)pos, (uint32_t)g) - pos;
                int32_t far = (d < 0 ? -d : d) * 3 >= g;
                move = far ? 0 : (d * force + (d < 0 ? -50 : 50)) / 100;
                if (pos + move <= prev) {       /* (onto the hit before, or past it: two quick hits stay two) */
                    move = pos > prev ? 0 : prev + 2 - pos;
                }
                prev = pos + move;
            }
            s->n[i].tick = (uint16_t)((pos + move + len) % len);
        }
        pattern_sort(s);
        for (uint16_t i = 0; i < s->count; i++) {   /* a note ends before the next of its pitch starts */
            for (uint16_t k = 1; k <= s->count; k++) {
                const ols_note_t *nx = &s->n[(i + k) % s->count];
                if (nx->note != s->n[i].note) {
                    continue;
                }
                int32_t gap = ((int32_t)nx->tick - (int32_t)s->n[i].tick + len) % len;
                gap = gap == 0 ? len : gap;
                if ((int32_t)s->n[i].len >= gap) {
                    s->n[i].len = (uint16_t)(gap > 1 ? gap - 1 : 1);
                }
                break;
            }
        }
    }
    for (uint16_t i = 0; i < s->count; i++) {   /* back in, in order (a note on another of its own: one) */
        const ols_note_t *n = &s->n[i];
        int at = pattern_add(p, n->tick, n->len, n->note, n->vel);
        if (at >= 0) {
            p->n[at].chance = n->chance;
            p->n[at].ratchet = n->ratchet;
        }
    }
}

/* ---------------------------------------------------------------- the LOOP REC take, and GRAB
 *
 * EDIT tapped: the take starts on the bar line nearest the press (half a bar either side: a press late in a bar starts
 * it on the next "1", a press early in a bar keeps what was played since its "1"). EDIT again: it ends on the bar line
 * nearest that press; one still to come, the take runs to it (the bar being played is finished). 1..12 whole bars;
 * at 12 it ends by itself. A note an 8th or less before the start is on the "1" (a pickup). The notes past the end
 * (a late press) are the loop's next round: they stay, from its start. GRAB (EDIT held) is a take made after the
 * fact: the phrase just played (back to a silence of a bar), from the bar line at its first note to the bar line
 * nearest the press. The loop keeps its place in the bars (a note's tick in the loop = its clock tick). */

#define LT_PICKUP (OLS_PPQN / 2u)               /* a note this much before the "1": on the "1" */

static uint32_t bar_nearest(uint32_t t)
{
    return (t + OLS_TICKS_PER_BAR / 2u) / OLS_TICKS_PER_BAR * OLS_TICKS_PER_BAR;
}

static uint32_t el_reference(const ols_live_t *L, int track)
{
    const ols_track_t *tr = &L->track[track];
    uint32_t r = tr->pat.count ? tr->pat.length : 0u;
    if (r == 0u) {                              /* an empty track: the longest loop that plays, as a reference */
        for (int t = 0; t < L->track_count; t++) {
            if (L->track[t].pat.count && L->track[t].pat.length > r) {
                r = L->track[t].pat.length;
            }
        }
    }
    r = r / OLS_TICKS_PER_BAR * OLS_TICKS_PER_BAR;
    return r ? (r > OLS_MAX_TICKS ? OLS_MAX_TICKS : r) : 4u * OLS_TICKS_PER_BAR;
}

/* the take's notes in the ring, oldest first: index by age, 0 at the end */
static int el_note(ols_live_t *L, uint32_t *age, ols_capture_note_t **out)
{
    while (*age > 0u) {
        ols_capture_note_t *c = capture_at(L, --*age);
        if (c->track == L->el_track && c->on_grid && c->t + LT_PICKUP >= L->el_t0) {
            *out = c;
            return 1;
        }
    }
    return 0;
}

/* the take into its track (one undo step), len ticks long: 0 = no note, nothing done */
static int el_commit(ols_live_t *L, uint32_t len)
{
    uint32_t age = L->cap_count;
    ols_capture_note_t *c;
    if (!el_note(L, &age, &c)) {
        return 0;
    }
    int track = L->el_track;
    ols_track_t *tr = &L->track[track];
    ols_live_undo_push(L, track);
    uint32_t now = capture_now(L), first = 0xFFFFFFFFu;
    live_sequencer_notes_off(L, tr);
    pattern_clear(&tr->pat, len);
    tr->pat.phase = (uint16_t)(L->el_t0 % len);   /* the loop's tick 0 = its "1" (the bar it started on): on the
                                                   * screen it starts at the left, it plays in its place */
    age = L->cap_count;
    while (el_note(L, &age, &c)) {
        uint32_t t = c->t < L->el_t0 ? L->el_t0 : c->t;   /* (a pickup: on the "1") */
        t = t + len - tr->pat.phase;            /* (t - phase, kept positive: its tick in the loop, mod len) */
        uint32_t d = c->len ? c->len : (now > c->t ? now - c->t : OLS_TICKS_PER_STEP);
        d = d > len ? len : (d < 1u ? 1u : d);
        int at = pattern_add(&tr->pat, t % len, d, c->note, c->vel);
        if (at >= 0) {
            tr->pat.n[at].chance |= TAKE_MARK;
        }
        first = first == 0xFFFFFFFFu ? t : first;
    }
    take_quantize(L, tr, first % len);          /* the take to the grid (QUANT) */
    if (tr->mute) {
        ols_live_mute(L, track, 0);             /* taken on a muted track: the new loop is heard */
    }
    for (int t = 0; t < L->track_count; t++) {
        if (t != track && L->track[t].pat.count == 0u) {
            pattern_set_length(&L->track[t].pat, len);   /* an empty track takes the loop's length and its "1" (the
                                                          * first loop sets them all); a track with notes keeps its own */
            L->track[t].pat.phase = tr->pat.phase;
        }
    }
    L->changes++;
    return 1;
}

static void el_finish(ols_live_t *L, int made)
{
    if (L->quiet == L->el_track + 1u) {
        L->quiet = 0;                           /* the track plays (its new loop, or its old one) */
    }
    L->el_armed = 0;
    L->el_end = 0;
    L->el_done = made ? 1u : 2u;
    L->el_seq++;
    if (made) {
        L->cap_count = 0;                       /* the notes are used: the next GRAB starts afresh */
    }
}

/* the take ends on bar line e: now if it is past, else when the clock gets there */
static int el_end_at(ols_live_t *L, uint32_t e)
{
    e = e < L->el_t0 + OLS_TICKS_PER_BAR ? L->el_t0 + OLS_TICKS_PER_BAR : e;
    e = e > L->el_t0 + OLS_MAX_TICKS ? L->el_t0 + OLS_MAX_TICKS : e;
    L->el_len = e - L->el_t0;
    if (e > L->clock.tick) {
        L->el_end = e;
        return 1;
    }
    int made = el_commit(L, e - L->el_t0);
    el_finish(L, made);
    return made;
}

void live_elastic_cancel(ols_live_t *L)
{
    L->el_armed = 0;
    L->el_end = 0;
}

void live_elastic_tick(ols_live_t *L, uint32_t now)
{
    if (L->el_end) {
        if (now >= L->el_end) {
            el_end_at(L, L->el_end);
        }
        return;
    }
    if (now >= L->el_t0 + OLS_MAX_TICKS) {
        el_end_at(L, L->el_t0 + OLS_MAX_TICKS);  /* the longest loop: it ends by itself */
        return;
    }
    uint32_t bars = now > L->el_t0 ? (now - L->el_t0) / OLS_TICKS_PER_BAR + 1u : 1u;
    L->el_len = bars * OLS_TICKS_PER_BAR;       /* the bar being played counts */
}

void live_take_begin(ols_live_t *L)
{
    L->take_on = 1;
    L->take_first = 0xFFFFu;
}

/* the take ends: its notes to the grid, on every track (the take's track, or another one selected while it ran) */
void live_take_end(ols_live_t *L)
{
    if (!L->take_on) {
        return;
    }
    for (int t = 0; t < L->track_count; t++) {
        take_quantize(L, &L->track[t], L->take_first);
    }
    L->take_on = 0;
    L->changes++;
}

void live_record_note_on(ols_live_t *L, int track, uint8_t note, uint8_t vel)
{
    capture_note_on(L, track, note, vel);

    ols_track_t *tr = &L->track[track];
    if (!L->recording || !L->clock.running || track != L->current
        || tr->held_count >= OLS_HELD_NOTES || L->clock.tick < L->rec_from) {
        return;                                 /* (still counting in) */
    }
    ols_held_note_t *h = &tr->held[tr->held_count++];
    h->note = note;
    h->vel = vel;
    h->start = L->clock.tick;
    h->pos = (uint16_t)live_track_pos(L, tr, L->clock.tick);
    if (L->take_on == 1u) {
        L->take_first = h->pos;                 /* the take's first note: QUANT sets it on the 16th */
        L->take_on = 2;
    }
}

void live_record_note_off(ols_live_t *L, int track, uint8_t note)
{
    capture_note_off(L, track, note);

    ols_track_t *tr = &L->track[track];
    for (int i = 0; i < tr->held_count; i++) {
        ols_held_note_t h = tr->held[i];
        if (h.note != note) {
            continue;
        }
        tr->held[i] = tr->held[tr->held_count - 1];
        tr->held_count--;

        uint32_t len = L->clock.tick > h.start ? L->clock.tick - h.start : 1u;
        int at = pattern_add(&tr->pat, h.pos, len, note, h.vel);
        if (at >= 0 && L->take_on) {
            tr->pat.n[at].chance |= TAKE_MARK;  /* to the grid when the take ends */
        }
        L->changes++;
        return;
    }
}

/* ---------------------------------------------------------------- capture */

static uint32_t bars_for(uint32_t ticks)
{
    uint32_t bars = (ticks + OLS_TICKS_PER_BAR - 1u) / OLS_TICKS_PER_BAR;
    if (bars < 1u) {
        bars = 1u;
    }
    /* musicians play in 1, 2, 4 or 8 bars: 3 becomes 4, 5..7 become 8 */
    if (bars == 3u) {
        bars = 4u;
    } else if (bars > 4u) {
        bars = 8u;
    }
    return bars;
}

/* the selected track's notes in the ring, from the newest back: `take` = 0 the last phrase (a silence of 1.5 bars, or
 * a change between stopped and playing, ends it), 1 every note since ols_live_capture_arm (the loop runs to now) */
static int capture_notes(ols_live_t *L, int take)
{
    int track = L->current;

    uint32_t first = 0, count = 0;
    uint8_t grid = 0;
    uint32_t newest_t = 0, oldest_t = 0;
    for (uint32_t age = 0; age < L->cap_count; age++) {
        const ols_capture_note_t *c = capture_at(L, age);
        if (c->track != track) {
            continue;
        }
        if (count == 0) {
            grid = c->on_grid;
            newest_t = c->t;
        } else if (c->on_grid != grid || (!take && oldest_t - c->t > PHRASE_GAP_TICKS)
                   || newest_t - c->t >= OLS_MAX_TICKS) {
            break;
        }
        oldest_t = c->t;
        first = age;
        count++;
    }
    if (count == 0) {
        return 0;
    }

    uint32_t end = take ? capture_now(L) : newest_t;   /* a take: the loop lasts until it was stopped */
    if (end < newest_t || end - oldest_t >= OLS_MAX_TICKS) {
        end = newest_t;
    }
    uint32_t bars = bars_for(end - oldest_t + 1u);
    uint32_t length = bars * OLS_TICKS_PER_BAR;
    uint32_t origin = grid ? 0u : oldest_t;  /* stopped: the first note is the downbeat */

    ols_live_undo_push(L, track);
    ols_track_t *tr = &L->track[track];
    live_sequencer_notes_off(L, tr);
    pattern_clear(&tr->pat, length);

    for (uint32_t age = first + 1u; age-- > 0u;) {
        const ols_capture_note_t *c = capture_at(L, age);
        if (c->track != track || c->t < oldest_t) {
            continue;
        }
        uint32_t len = c->len ? c->len : OLS_TICKS_PER_STEP;
        int at = pattern_add(&tr->pat, (c->t - origin) % length, len, c->note, c->vel);
        if (at >= 0) {
            tr->pat.n[at].chance |= TAKE_MARK;
        }
    }
    take_quantize(L, tr, (oldest_t - origin) % length);   /* the phrase is a take: to the grid (QUANT) */

    if (!grid && !L->clock.external) {
        /* carry on in time: the transport starts where the phrase is now */
        uint32_t into = L->clock.free_tick - oldest_t;
        clock_locate(&L->clock, into, L->clock.free_frac);
        L->clock.running = 1;
        if (L->send_clock) {
            live_midi_out(L, 0xFA, 0, 0);
        }
    }

    L->cap_count = 0;            /* the phrase is used: the next capture starts afresh */
    L->changes++;
    return 1;
}

OLS_COLD int ols_live_capture(ols_live_t *L)
{
    return capture_notes(L, 0);
}

OLS_COLD void ols_live_capture_arm(ols_live_t *L)
{
    L->el_track = L->current;
    L->el_t0 = bar_nearest(L->el_mark);
    L->el_ref = el_reference(L, L->current);
    L->el_end = 0;
    L->el_len = OLS_TICKS_PER_BAR;
    L->el_armed = L->clock.running;
}

OLS_COLD int ols_live_capture_take(ols_live_t *L)
{
    if (!L->el_armed) {
        L->quiet = 0;
        return capture_notes(L, 1);
    }
    if (L->el_end) {
        return 1;                               /* (its end already set) */
    }
    return el_end_at(L, bar_nearest(L->el_mark));
}

OLS_COLD int ols_live_grab(ols_live_t *L)
{
    if (!L->clock.running) {
        return ols_live_capture(L);             /* (stopped: the last phrase, the transport starting with it) */
    }
    if (L->el_armed) {
        return ols_live_capture_take(L);
    }
    int track = L->current;
    uint32_t e = bar_nearest(L->el_mark), oldest = 0, newer = 0;
    int found = 0;
    for (uint32_t age = 0; age < L->cap_count; age++) {    /* the phrase: back to a silence of a bar */
        const ols_capture_note_t *c = capture_at(L, age);
        if (c->track != track || !c->on_grid) {
            continue;
        }
        uint32_t c_end = c->t + (c->len ? c->len : OLS_TICKS_PER_STEP);
        if (found && (c_end + OLS_TICKS_PER_BAR <= newer || e > c->t + OLS_MAX_TICKS + LT_PICKUP)) {
            break;
        }
        oldest = c->t;
        newer = c->t;
        found = 1;
    }
    if (!found) {
        L->el_done = 2;
        L->el_seq++;
        return 0;
    }
    uint32_t t0 = (oldest + LT_PICKUP) / OLS_TICKS_PER_BAR * OLS_TICKS_PER_BAR;
    if (e > t0 + OLS_MAX_TICKS) {
        t0 = e - OLS_MAX_TICKS;                 /* the last 12 bars of a longer phrase */
    }
    L->el_track = (uint8_t)track;
    L->el_t0 = t0;
    L->el_ref = el_reference(L, track);
    L->el_end = 0;
    L->el_armed = 1;
    return el_end_at(L, e);
}
