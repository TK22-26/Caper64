#include "sound_source.h"

SoundSource *create_actor_sound(SoundActor *actor, s32 effect) {
    SoundSource *source = resource_allocate(sizeof(SoundSource));

    if (source != NULL) {
        spatialize_sound(&D_800946F4, &actor->position, &source->volume, &source->pan, &source->distance);
        source->handle = music_start_effect_ex(effect, source->volume, source->pan, 0, -1);
        if (source->handle) {
            source->effect = effect;
            source->option = 0;
            source->pitch = 0.0f;
            source->lastDistance = 0;
            source->directional = 0;
            source->isSong = 0;
            source->fixed = 0;
            source->actor = actor;
            source->next = D_800946F0;
            D_800946F0 = source;
            return source;
        }
        resource_deallocate(source);
    }
    return NULL;
}
