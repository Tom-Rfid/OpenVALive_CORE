/*
 * OpenVALive - the theme a firmware is built for (electro, kids...): one folder per theme under profiles/.
 *
 * A target picks one by defining OLS_PROFILE_<NAME> where the app and the DSP unit are compiled (the app's
 * app.h, and the DSP unit's flags); none: electro, the sounds of sounds.conf at the root. A theme brings its
 * sounds (profiles/<name>/sounds.conf -> sound_conf.h and va_built.h, written by tools/sounds_conf.py), its
 * boot picture (splash_data.h, tools/make_splash_picture.py) and the settings it starts with (profile.h).
 * Everything else (the engine, the Live Core, the screens, the controls) is the same for every theme.
 *
 * Included by app/src/app_state.c and core/engines/va/engine_va_presets.c. The paths a theme's profile.h
 * defines are relative to those files (as #include reads them): APP_SOUND_CONF and OLS_PROFILE_SPLASH from
 * app/src/, OLS_VA_BUILT from core/engines/va/.
 *
 * A new theme: a folder with its sounds.conf and profile.h, and one #elif here.
 */
#ifndef OLS_PROFILE_SELECT_H
#define OLS_PROFILE_SELECT_H

#if defined(OLS_PROFILE_KIDS)
#include "kids/profile.h"
#define OLS_PROFILE_ID 1u
#endif

#ifndef OLS_PROFILE_ID
#define OLS_PROFILE_ID 0u                       /* electro; kept in the settings: another theme's start its own */
#endif

#ifndef OLS_PROFILE_NAME
#define OLS_PROFILE_NAME ""                     /* electro: the boot screen shows the version alone */
#endif
#ifndef OLS_PROFILE_MAX_VOL
#define OLS_PROFILE_MAX_VOL 0u                  /* MAX VOLUME at start, % (0: none) */
#endif
#ifndef OLS_PROFILE_SCALE
#define OLS_PROFILE_SCALE 0u                    /* SCALE LOCK at start (SCALE_*: 0 off) */
#endif

#endif
