#include "sound_source.h"
#include "sequence/playback.h"

s32 update_sound_source(SoundActor *actor, SoundSource *source) {
    f32 shift;

    if (source != NULL && music_count_handle(source->handle)) {
        if (source->fixed) {
            return 1;
        }
        shift = 0.0f;
        if (source->directional) {
            if (spatialize_sound(&gListenerPosition, &source->position,
                                 &source->volume, &source->pan, &source->distance)) {
                if (!inside_sound_cone(source, &actor->position)) {
                    source->volume = 0;
                } else {
                    shift = sound_doppler_offset(source, source->distance);
                }
            }
        } else if (spatialize_sound(&gListenerPosition, &actor->position,
                                    &source->volume, &source->pan, &source->distance)) {
            shift = sound_doppler_offset(source, source->distance);
        }

        music_set_volume(source->handle, source->volume);
        music_set_pan(source->handle, source->pan);
        shift += source->pitch;
        if (shift > 12.0) {
            shift = 12.0f;
        }
        if (shift < -12.0) {
            shift = -12.0f;
        }
        music_set_frequency(source->handle, shift);
        return 1;
    }
    return 0;
}
