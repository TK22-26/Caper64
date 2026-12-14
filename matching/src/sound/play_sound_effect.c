#include "sound_source.h"
#include "sequence/playback.h"

s32 play_sound_effect(void *instance, s32 effect, s32 option, u32 scale) {
    /* Some callers pass an enclosing struct whose first member is the actor. */
    SoundActor *actor = instance;
    s32 volume, pan, distance;
    s32 handle = 0;

    if (actor != NULL) {
        if (spatialize_sound(&gListenerPosition, &actor->position, &volume, &pan, &distance)) {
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
