#include "sound_source.h"

void update_sound_sources(void) {
    SoundSource *source;
    for (source = D_800946F0; source != NULL; source = source->next) {
        update_sound_source(source->actor, source);
    }
}
