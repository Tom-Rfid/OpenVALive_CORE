/*
 * OpenVALive - dev sounds: the browser emulator only (PLAT_WEB with OLS_DEV_SOUNDS), never in a firmware.
 *
 * The sound lab (tools/sound_lab) changes factory sounds; the emulator takes those changes without a new firmware:
 * the page calls app_dev_sound() for each changed parameter, then app_dev_apply(). The engines lay the changes over
 * the sound's own whenever it loads (engine_va_dev_set, engine_drum_dev_set), and app_dev_apply() loads it again on
 * the tracks and on A where it is playing now. Nothing is saved: a reload of the page starts from the factory
 * sounds (the page keeps the dev sounds and sends them again).
 */

static uint8_t dev_touched[256u / 8u];          /* the sounds changed since the last app_dev_apply() */

static int dev_is_touched(uint32_t sound) { return sound < 256u && (dev_touched[sound >> 3] >> (sound & 7u)) & 1u; }

/* one parameter of a factory sound (a synth sound, or a drum kit from OLS_SOUND_FIRST_DRUM); value < 0: the
 * factory value again */
static void app_dev_sound(uint32_t sound, uint16_t id, float value)
{
    if (sound < OLS_SOUND_FIRST_DRUM) {
        engine_va_dev_set((int)sound, id, value);
    } else if (sound < OLS_SOUND_FIRST_USER) {
        engine_drum_dev_set((int)(sound - OLS_SOUND_FIRST_DRUM), id, value);
    } else {
        return;                                 /* (the user sounds are the FM-1's own: not dev sounds) */
    }
    dev_touched[sound >> 3] |= (uint8_t)(1u << (sound & 7u));
}

/* every change forgotten (sound -1), or one sound's */
static void app_dev_forget(int32_t sound)
{
    if (sound < 0) {
        engine_va_dev_clear(-1);
        engine_drum_dev_clear(-1);
        for (uint32_t i = 0; i < sizeof dev_touched; i++) {
            dev_touched[i] = 0xFFu;             /* (everything playing loads again) */
        }
        return;
    }
    if ((uint32_t)sound < OLS_SOUND_FIRST_DRUM) {
        engine_va_dev_clear(sound);
    } else if ((uint32_t)sound < OLS_SOUND_FIRST_USER) {
        engine_drum_dev_clear(sound - (int32_t)OLS_SOUND_FIRST_DRUM);
    }
    if (sound < 256) {
        dev_touched[sound >> 3] |= (uint8_t)(1u << (sound & 7));
    }
}

/* the changed sounds loaded again where they play (the tracks, A); returns how many lines took one */
static int app_dev_apply(void)
{
    int n = 0;
    for (uint8_t t = 0; t < TRACKS; t++) {
        if (dev_is_touched(set.preset[t])) {
            send_preset(t, set.preset[t]);
            n++;
        }
    }
    if (dev_is_touched(set.live_sound)) {
        send_preset(T_LIVE, set.live_sound);
        n++;
    }
    for (uint32_t i = 0; i < sizeof dev_touched; i++) {
        dev_touched[i] = 0;
    }
    if (n) {
        app_say("DEV SOUND", "LOADED");
    }
    return n;
}
