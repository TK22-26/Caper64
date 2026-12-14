#include "sound_source.h"

void update_sound_sources(void) {
    SoundSource *source;
    for (source = gSoundSourceList; source != NULL; source = source->next) {
        update_sound_source(source->actor, source);
    }
}
