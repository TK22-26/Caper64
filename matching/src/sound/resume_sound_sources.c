#include "sound_source.h"

void resume_sound_sources(void) {
    SoundSource *source;
    for (source = D_800946F0; source != NULL; source = source->next) {
        source->handle = music_start_effect_ex(source->effect, source->volume, source->pan, 0, -1);
    }
}
