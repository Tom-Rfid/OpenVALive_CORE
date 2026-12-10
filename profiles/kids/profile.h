/*
 * OpenVALive KIDS: the theme for children. Its own sounds (sounds.conf here: magic, animals, toys, a band,
 * cartoon falls and crashes...), a toy-block boot picture, the MASTER capped at 70 % and the keys locked to
 * the pentatonic scale at start (both OPTION CONTROL rows, kept in the settings: a parent may change them).
 * See ../select.h for how a theme is chosen and what these paths are relative to.
 */
#define OLS_PROFILE_NAME "KIDS"
#define APP_SOUND_CONF "../../profiles/kids/sound_conf.h"         /* from app/src/ */
#define OLS_VA_BUILT "../../../profiles/kids/va_built.h"          /* from core/engines/va/ */
#define OLS_PROFILE_SPLASH "../../profiles/kids/splash_data.h"    /* from app/src/ */
#define OLS_PROFILE_MAX_VOL 70u
#define OLS_PROFILE_SCALE 3u                    /* SCALE_PENTA: C D E G A, every key sounds right */
#define OLS_PROFILE_WAVE { 0xE63946, 0xFFBE0B, 0x3A86FF, 0x2BB24C }   /* the boot light round the pads (SMK-37): the
                                                 * KIDS letters' colours, K red, I yellow, D blue, S green */
