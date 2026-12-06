/*
 * OpenVALive - Live Core
 * live_motion.c : the motion lanes (a Korg / Elektron style "motion sequence").
 *
 * Each track has OLS_MOTION_LANES lanes of OLS_MOTION_STEPS values, one per 1/16 of a bar, played round and round
 * with the transport. Each lane is aimed at one modulation destination of the track's engine (engine.h motion_lane,
 * va: CUTOFF, RESO, DELAY...): the value of the step playing rides on the sound there (0.5 = none), the sound itself
 * does not change. A lane aimed at 0 is the sound's MOTION modulation source (engine.h motion; the one lane of
 * projects version 2), its matrix saying what it moves.
 *
 * Recording is live: while the host sends LIVE_MOTION_WRITE (a knob turned, the loop playing), the lane's step under
 * the playhead takes the value, so a knob's movement is drawn into the bar and plays back on every bar after it.
 * LIVE_MOTION_CLEAR switches lanes off and gives their destinations back (no modulation).
 *
 * Stopped, a lane keeps its last value. The lanes are saved in projects (project.c, version 3).
 */
#include "live_internal.h"

#define MOTION_DST_MAX 16u                      /* (resend: every destination an engine may have, given back) */

static void lane_give(ols_track_t *tr, uint32_t k, float v)
{
    if (tr->motion_dst[k] == 0u) {
        if (tr->engine.api->motion != 0) {
            tr->engine.api->motion(tr->engine.ctx, v);
        }
    } else if (tr->engine.api->motion_lane != 0) {
        tr->engine.api->motion_lane(tr->engine.ctx, tr->motion_dst[k], v);
    }
}

/* a lane switched off: its destination without modulation (MOTION 0, a destination 0.5) */
static void lane_rest(ols_track_t *tr, uint32_t k)
{
    lane_give(tr, k, tr->motion_dst[k] == 0u ? 0.0f : 0.5f);
}

static void motion_give(ols_track_t *tr, uint8_t step)
{
    tr->motion_step = step;
    for (uint32_t k = 0; k < OLS_MOTION_LANES; k++) {
        if ((tr->motion_on >> k) & 1u) {
            lane_give(tr, k, (float)tr->motion[k][step] * (1.0f / 255.0f));
        }
    }
}

/* the step a tick falls in */
static uint8_t motion_step_of(uint32_t tick)
{
    return (uint8_t)((tick / OLS_TICKS_PER_STEP) % OLS_MOTION_STEPS);
}

/* At every tick of the transport: a track whose lanes reached a new step gives it to its engine. */
void live_motion_tick(ols_live_t *L, uint32_t now)
{
    uint8_t step = motion_step_of(now);
    for (int t = 0; t < L->track_count; t++) {
        ols_track_t *tr = &L->track[t];
        if (tr->motion_on && step != tr->motion_step) {
            motion_give(tr, step);
        }
    }
}

/* LIVE_MOTION_WRITE: the lane's step under the playhead (stopped: the step it would play next) takes v, heard at
 * once; a lane off, or aimed elsewhere, starts afresh, flat at v */
void live_motion_write(ols_live_t *L, int t, uint8_t lane, uint8_t dst, float v)
{
    if (t < 0 || t >= L->track_count || lane >= OLS_MOTION_LANES) {
        return;
    }
    ols_track_t *tr = &L->track[t];
    uint32_t tick = L->clock.running ? L->clock.tick : 0u;
    uint8_t step = motion_step_of(tick);
    float c = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
    uint8_t q = (uint8_t)(c * 255.0f + 0.5f);
    uint8_t bit = (uint8_t)(1u << lane);
    if (!(tr->motion_on & bit) || tr->motion_dst[lane] != dst) {
        if (tr->motion_on & bit) {
            lane_rest(tr, lane);                /* (its old destination given back) */
        }
        for (uint32_t s = 0; s < OLS_MOTION_STEPS; s++) {
            tr->motion[lane][s] = q;
        }
        tr->motion_dst[lane] = dst;
        tr->motion_on |= bit;
    }
    tr->motion[lane][step] = q;
    lane_give(tr, lane, c);
    L->changes++;
}

/* LIVE_MOTION_CLEAR: which = 0 every lane, else lane which - 1; their destinations given back */
void live_motion_clear(ols_live_t *L, int t, uint8_t which)
{
    if (t < 0 || t >= L->track_count) {
        return;
    }
    ols_track_t *tr = &L->track[t];
    for (uint32_t k = 0; k < OLS_MOTION_LANES; k++) {
        if ((which == 0u || which == k + 1u) && ((tr->motion_on >> k) & 1u)) {
            lane_rest(tr, k);
            tr->motion_on &= (uint8_t)~(1u << k);
        }
    }
    if (!tr->motion_on) {
        tr->motion_step = OLS_MOTION_NONE;
    }
    L->changes++;
}

/* After a load or an engine change: every destination given back, then the lanes play again (now, stopped) */
void live_motion_resend(ols_live_t *L)
{
    uint8_t step = motion_step_of(L->clock.running ? L->clock.tick : 0u);
    for (int t = 0; t < L->track_count; t++) {
        ols_track_t *tr = &L->track[t];
        if (tr->engine.api->motion != 0) {
            tr->engine.api->motion(tr->engine.ctx, 0.0f);
        }
        for (uint8_t d = 1; tr->engine.api->motion_lane != 0 && d < MOTION_DST_MAX; d++) {
            tr->engine.api->motion_lane(tr->engine.ctx, d, 0.5f);
        }
        tr->motion_step = OLS_MOTION_NONE;
        if (tr->motion_on) {
            motion_give(tr, step);
        }
    }
}
