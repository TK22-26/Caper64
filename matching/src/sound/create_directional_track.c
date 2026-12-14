#include "sound_source.h"
#include "heap.h"
#include "resources.h"
#include "sequence/playback.h"

SoundSource *create_directional_track(SoundActor *actor, u32 start, u32 end,
                                      SoundPosition *origin, s32 angle, s32 spread) {
    SoundSource *source = resource_allocate(sizeof(SoundSource));

    if (source != NULL) {
        source->song = load_rom_block(start, end - start);
        if (source->song != NULL) {
            source->option = 0;
            source->pitch = 0.0f;
            source->lastDistance = 0;
            source->directional = 1;
            source->isSong = 1;
            source->fixed = 0;
            source->position = *origin;
            source->actor = actor;

            build_sound_cone(source, origin, angle, spread);
            spatialize_sound(&gListenerPosition, origin, &source->volume, &source->pan, &source->distance);
            if (!inside_sound_cone(source, &actor->position)) {
                source->volume = 0;
            }

            source->handle = music_start_song(source->song);
            if (source->handle) {
                music_set_volume(source->handle, source->volume);
                music_set_pan(source->handle, source->pan);
                source->next = gSoundSourceList;
                gSoundSourceList = source;
                return source;
            }
            resource_deallocate(source->song);
        }
        resource_deallocate(source);
    }
    return NULL;
}
