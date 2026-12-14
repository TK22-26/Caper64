#include "sound_source.h"
#include "sequence/playback.h"

void resume_sound_sources(void) {
    SoundSource *source;
    for (source = gSoundSourceList; source != NULL; source = source->next) {
        source->handle = music_start_effect_ex(source->effect, source->volume, source->pan, 0, -1);
    }
}
