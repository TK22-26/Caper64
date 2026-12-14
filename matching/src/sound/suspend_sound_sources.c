#include "sound_source.h"

extern void music_stop_group(s32 group, s32 fade);

void suspend_sound_sources(void) {
    SoundSource *source;
    music_stop_group(1, 0);
    for (source = D_800946F0; source != NULL; source = source->next) {
        music_stop_handle(source->handle, 0);
        source->handle = 0;
    }
}
