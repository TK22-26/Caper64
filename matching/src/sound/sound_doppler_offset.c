#include "sound_source.h"

f32 sound_doppler_offset(SoundSource *source, s32 distance) {
    f64 shift = (f32)(source->lastDistance - distance) / 64.0;
    source->lastDistance = distance;
    return (f32)shift;
}
