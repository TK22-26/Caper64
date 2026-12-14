#include "sound_source.h"
#include "sequence/playback.h"

void suspend_sound_sources(void) {
    SoundSource *source;
    music_stop_group(1, 0);
    for (source = gSoundSourceList; source != NULL; source = source->next) {
        music_stop_handle(source->handle, 0);
        source->handle = 0;
    }
}
