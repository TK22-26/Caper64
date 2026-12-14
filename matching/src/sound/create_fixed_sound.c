#include "sound_source.h"
#include "heap.h"
#include "sequence/playback.h"

SoundSource *create_fixed_sound(s32 effect) {
    SoundSource *source = resource_allocate(sizeof(SoundSource));

    if (source != NULL) {
        source->handle = music_start_effect_ex(effect, 128, 128, 0, -1);
        if (source->handle) {
            source->volume = 128;
            source->pan = 128;
            source->effect = effect;
            source->option = 0;
            source->pitch = 0.0f;
            source->lastDistance = 0;
            source->directional = 0;
            source->isSong = 0;
            source->fixed = 1;
            source->actor = NULL;
            source->next = gSoundSourceList;
            gSoundSourceList = source;
            return source;
        }
        resource_deallocate(source);
    }
    return NULL;
}
