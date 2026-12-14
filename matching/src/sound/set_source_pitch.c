#include "sound_source.h"

void set_source_pitch(SoundSource *source, f32 pitch) {
    if (pitch > 12.0) {
        pitch = 12.0f;
    }
    if (pitch < -12.0) {
        pitch = -12.0f;
    }
    source->pitch = pitch;
}
