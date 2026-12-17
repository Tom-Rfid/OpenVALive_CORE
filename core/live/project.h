/*
 * OpenVALive - Live Core
 * project.h : a whole live set as bytes (to save in flash, in a file, or send).
 *
 * Contents: tempo, swing, quantize, the selected track; per track its mute,
 * gain, every engine parameter and its pattern; the stored scenes; the motion lanes.
 *
 * Format "OLSP" version 2 (version 1, without the motion lanes, still loads), little endian, ends with a
 * CRC-32. Parameters are stored as 16-bit values (0..65535 = 0..1). A loader refuses anything
 * damaged, and a project made for another number of tracks or parameters
 * loads what fits. Size: about 1 KB per busy track plus 0.4 KB per scene,
 * at most OLS_PROJECT_MAX bytes.
 */
#ifndef OLS_PROJECT_H
#define OLS_PROJECT_H

#include "live.h"

#define OLS_PROJECT_MAX (16u + OLS_TRACKS * (8u + 2u * OLS_MAX_PARAMS + 8u * OLS_PATTERN_NOTES) \
                         + 1u + OLS_SCENES * (2u + OLS_TRACKS * 2u * OLS_SCENE_PARAMS) \
                         + OLS_TRACKS * (1u + OLS_MOTION_LANES * (1u + OLS_MOTION_STEPS)) + 4u)
/* the most a set needs with one motion lane a track (a fuller set leaves its last lanes out when saved with less room:
 * ols_project_save's max) */
#define OLS_PROJECT_ONE_LANE (OLS_PROJECT_MAX - OLS_TRACKS * (OLS_MOTION_LANES - 1u) * (1u + OLS_MOTION_STEPS))
/* the most a set needs with no motion lane (the fullest set leaves them all out) */
#define OLS_PROJECT_NO_LANE (OLS_PROJECT_MAX - OLS_TRACKS * OLS_MOTION_LANES * (1u + OLS_MOTION_STEPS))

/* Writes the project into buf. Returns its size, or 0 if max is too small. */
uint32_t ols_project_save(const ols_live_t *L, uint8_t *buf, uint32_t max);

/* Loads a project. Returns 1 on success; 0 (and nothing changed) if the data is damaged.
 * Call it on the audio side, or before audio starts. */
int ols_project_load(ols_live_t *L, const uint8_t *buf, uint32_t len);

uint32_t ols_crc32(const uint8_t *data, uint32_t len);

#endif /* OLS_PROJECT_H */
