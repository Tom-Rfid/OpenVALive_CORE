/* OpenVALive - the dev sounds (OLS_DEV_SOUNDS: the sound lab and the browser emulator only): a change laid over a
 * factory sound when it loads, taken away again, a kit's the same; without OLS_DEV_SOUNDS none of it exists. */
#include <math.h>
#include <stdio.h>
#include "../core/engines/va/engine_va.h"
#include "../core/engines/drum/engine_drum.h"

static engine_va_t va;
static engine_drum_t dr;
static int fails;
static void check(int ok, const char *what) { if (!ok) { printf("dev sounds: %s\n", what); fails++; } }

int main(void)
{
    engine_va_init(&va, 0, 0);
    engine_va_load_preset(&va, VA_PRESET_ACID);
    float cut = engine_va_get_param(&va, VA_P_CUTOFF), reso = engine_va_get_param(&va, VA_P_RESO);
    engine_va_dev_set(VA_PRESET_ACID, VA_P_CUTOFF, 0.9f);
    engine_va_load_preset(&va, VA_PRESET_ACID);
    check(fabsf(engine_va_get_param(&va, VA_P_CUTOFF) - 0.9f) < 1e-6f, "the change is laid over the sound");
    check(fabsf(engine_va_get_param(&va, VA_P_RESO) - reso) < 1e-6f, "the other parameters stay the sound's");
    engine_va_load_preset(&va, VA_PRESET_INIT);
    check(fabsf(engine_va_get_param(&va, VA_P_CUTOFF) - 0.9f) > 1e-3f, "another sound is not changed");
    engine_va_dev_set(VA_PRESET_ACID, VA_P_CUTOFF, -1.0f);
    engine_va_load_preset(&va, VA_PRESET_ACID);
    check(fabsf(engine_va_get_param(&va, VA_P_CUTOFF) - cut) < 1e-6f, "a value < 0 takes the change away");
    engine_va_dev_set(VA_PRESET_ACID, VA_P_RESO, 0.1f);
    engine_va_dev_clear(-1);
    engine_va_load_preset(&va, VA_PRESET_ACID);
    check(fabsf(engine_va_get_param(&va, VA_P_RESO) - reso) < 1e-6f, "clear forgets every change");

    engine_drum_init(&dr);
    engine_drum_load_kit(&dr, DR_KIT_909);
    float kick = engine_drum_get_param(&dr, DR_P_KICK_DECAY);
    engine_drum_dev_set(DR_KIT_909, DR_P_KICK_DECAY, 0.2f);
    engine_drum_load_kit(&dr, DR_KIT_909);
    check(fabsf(engine_drum_get_param(&dr, DR_P_KICK_DECAY) - 0.2f) < 1e-6f, "a kit's change is laid over it");
    engine_drum_dev_clear(DR_KIT_909);
    engine_drum_load_kit(&dr, DR_KIT_909);
    check(fabsf(engine_drum_get_param(&dr, DR_P_KICK_DECAY) - kick) < 1e-6f, "a kit's changes forgotten");
    if (fails) return 1;
    printf("dev sounds: laid over a sound and a kit as they load, taken away, cleared\n");
    return 0;
}
