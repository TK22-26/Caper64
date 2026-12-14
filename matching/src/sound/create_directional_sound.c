#include "sound_source.h"
#include "heap.h"
#include "sequence/playback.h"

SoundSource *create_directional_sound(SoundActor *actor, s32 effect, SoundPosition *origin,
                                      s32 angle, s32 spread) {
    SoundSource *source = resource_allocate(sizeof(SoundSource));

    if (source != NULL) {
        source->effect = effect;
        source->option = 0;
        source->pitch = 0.0f;
        source->lastDistance = 0;
        source->directional = 1;
        source->isSong = 0;
        source->fixed = 0;
        source->position = *origin;
        source->actor = actor;

        build_sound_cone(source, origin, angle, spread);
        spatialize_sound(&gListenerPosition, origin, &source->volume, &source->pan, &source->distance);
        if (!inside_sound_cone(source, &actor->position)) {
            source->volume = 0;
        }

        source->handle = music_start_effect_ex(effect, source->volume, source->pan, 0, -1);
        if (source->handle) {
            source->next = gSoundSourceList;
            gSoundSourceList = source;
            return source;
        }
        resource_deallocate(source);
    }
    return NULL;
}
