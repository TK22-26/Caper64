#include "sound_source.h"

extern s32 adjust_voice_parameter(s32 handle, s32 value);

s32 play_sound_effect(SoundActor *actor, s32 effect, s32 option, u32 scale) {
    s32 volume, pan, distance;
    s32 handle = 0;

    if (actor != NULL) {
        if (spatialize_sound(&D_800946F4, &actor->position, &volume, &pan, &distance)) {
            volume = (volume * scale) >> 12;
            handle = music_start_effect_ex(effect, volume, pan, 0, -1);
            if (handle) {
                if (option) {
                    adjust_voice_parameter(handle, option);
                }
            }
        }
    } else {
        volume = scale >> 5;
        handle = music_start_effect_ex(effect, volume, 128, 0, -1);
        if (handle) {
            if (option) {
                adjust_voice_parameter(handle, option);
            }
        }
    }
    return handle;
}
