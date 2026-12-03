/*
 * OpenVALive - the sound bank: every sound a track can take.
 *
 * A "sound" is a number, fixed for good (the settings and the USER sounds' origins keep it): the synth sounds (the VA
 * presets) from 0, the drum kits from OLS_SOUND_FIRST_DRUM, the USER sounds from OLS_SOUND_FIRST_USER. A new synth
 * sound takes the next free number, so nothing saved moves. Which ones are built, their order and families: the
 * sounds.conf file (tools/sounds_conf.py). Each track owns one engine of each kind (a slot); choosing a
 * sound loads it into the right engine and, if the kind changes, plugs that
 * engine into the track (ols_live_set_engine). Hosts (FM-1, desktop) use
 * this so the list of sounds is the same everywhere.
 */
#ifndef OLS_BANK_H
#define OLS_BANK_H

#include "va/engine_va.h"
#include "drum/engine_drum.h"
#include "../live/live.h"

enum { OLS_KIND_VA = 0, OLS_KIND_DRUM = 1, OLS_KIND_COUNT };

#define OLS_SOUND_VA_SLOTS 192                 /* synth sounds 0..191 (VA_PRESET_COUNT of them so far): room for every
                                                * theme's own sounds (profiles/) */
#define OLS_SOUND_FIRST_DRUM 192               /* drum kits 192..207 (DR_KIT_COUNT of them so far) */
#define OLS_SOUND_DRUM_SLOTS 16
#define OLS_USER_SOUNDS 8
#define OLS_SOUND_FIRST_USER (OLS_SOUND_FIRST_DRUM + OLS_SOUND_DRUM_SLOTS)   /* USER 1..8: 208..215 */
#define OLS_SOUND_TOTAL (OLS_SOUND_FIRST_USER + OLS_USER_SOUNDS)             /* the numbers' span: 216 */
#define OLS_SOUND_COUNT (VA_PRESET_COUNT + DR_KIT_COUNT)                     /* the factory sounds there are */
typedef char ols_sound_slots_kept[(VA_PRESET_COUNT <= OLS_SOUND_VA_SLOTS && DR_KIT_COUNT <= OLS_SOUND_DRUM_SLOTS) ? 1 : -1];

int ols_sound_exists(int sound);             /* a factory sound with that number (built or not: sounds.conf) */

/* A sound kept by the player: the engine kind and every parameter (124 bytes). */
typedef struct {
    uint8_t valid;
    uint8_t kind;
    uint16_t v[OLS_MAX_PARAMS];
} ols_user_sound_t;

/* The engines one track can switch between. */
typedef struct {
    engine_va_t *va;
    engine_drum_t *drum;
} ols_slot_t;

const char *ols_sound_name(int sound);       /* "PAD", "DRUMS 808"... */
int ols_sound_kind(int sound);
ols_engine_t ols_slot_engine(ols_slot_t *slot, int kind);

/* Audio side: loads a sound into a track (engine switch included). Sounds
 * from OLS_SOUND_FIRST_USER on come from `user` (may be 0: then ignored). */
void ols_bank_select(ols_live_t *L, ols_slot_t *slots, int track, int sound);
void ols_bank_select_user(ols_live_t *L, ols_slot_t *slots, int track, const ols_user_sound_t *user);

/* Audio side: keeps the track's sound as it is now into `user`. */
void ols_bank_store_user(const ols_live_t *L, int track, ols_user_sound_t *user);

/* Lets project files switch engines when a saved track used another kind. */
void ols_bank_attach(ols_live_t *L, ols_slot_t *slots);

#endif /* OLS_BANK_H */
