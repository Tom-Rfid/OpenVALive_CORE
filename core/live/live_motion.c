/*
 * OpenVALive - Live Core
 * live_motion.c : the motion lanes (a Korg / Elektron style "motion sequence").
 *
 * Each track has one lane of OLS_MOTION_STEPS values, one per 1/16 of a bar, played round and round with the
 * transport. The value of the step playing goes to the track's engine as its MOTION modulation source
 * (engine.h motion, 0..1); the sound's modulation matrix says what MOTION moves (the cutoff, the pitch...).
 *
 * Recording is live: while the host sends LIVE_MOTION_WRITE (a knob turned, the loop playing), the step under the
 * playhead takes the value, so a knob's movement is drawn into the bar and plays back on every bar after it.
 * LIVE_MOTION_CLEAR switches the lane off and gives the engine 0 (no modulation).
 *
 * Stopped, a lane keeps its last value. The lanes are saved in projects (project.c, version 2).
 */
#include "live_internal.h"

static void motion_give(ols_track_t *tr, uint8_t step)
{
    tr->motion_step = step;
    if (tr->engine.api->motion != 0) {
        tr->engine.api->motion(tr->engine.ctx, (float)tr->motion[step] * (1.0f / 255.0f));
    }
}

/* the step a tick falls in */
static uint8_t motion_step_of(uint32_t tick)
{
    return (uint8_t)((tick / OLS_TICKS_PER_STEP) % OLS_MOTION_STEPS);
}

/* At every tick of the transport: a lane that reached a new step gives it to its engine. */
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

/* LIVE_MOTION_WRITE: the step under the playhead (stopped: the step it would play next) takes v, heard at once */
void live_motion_write(ols_live_t *L, int t, float v)
{
    if (t < 0 || t >= L->track_count) {
        return;
    }
    ols_track_t *tr = &L->track[t];
    uint32_t tick = L->clock.running ? L->clock.tick : 0u;
    uint8_t step = motion_step_of(tick);
    float c = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
    if (!tr->motion_on) {
        for (uint32_t s = 0; s < OLS_MOTION_STEPS; s++) {
            tr->motion[s] = (uint8_t)(c * 255.0f + 0.5f);   /* a new lane starts flat at the first value */
        }
        tr->motion_on = 1;
    }
    tr->motion[step] = (uint8_t)(c * 255.0f + 0.5f);
    motion_give(tr, step);
    L->changes++;
}

/* LIVE_MOTION_CLEAR: the lane off, its engine's MOTION back to 0 */
void live_motion_clear(ols_live_t *L, int t)
{
    if (t < 0 || t >= L->track_count) {
        return;
    }
    ols_track_t *tr = &L->track[t];
    tr->motion_on = 0;
    tr->motion_step = OLS_MOTION_NONE;
    if (tr->engine.api->motion != 0) {
        tr->engine.api->motion(tr->engine.ctx, 0.0f);
    }
    L->changes++;
}

/* After a load or an engine change: every lane gives its value again at the next tick (or now, stopped) */
void live_motion_resend(ols_live_t *L)
{
    uint8_t step = motion_step_of(L->clock.running ? L->clock.tick : 0u);
    for (int t = 0; t < L->track_count; t++) {
        ols_track_t *tr = &L->track[t];
        if (tr->motion_on) {
            motion_give(tr, step);
        } else {
            tr->motion_step = OLS_MOTION_NONE;
            if (tr->engine.api->motion != 0) {
                tr->engine.api->motion(tr->engine.ctx, 0.0f);
            }
        }
    }
}
