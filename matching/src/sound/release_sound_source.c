#include "sound_source.h"

void release_sound_source(SoundSource *source) {
    SoundSource *cursor;
    SoundSource *previous;

    music_stop_handle(source->handle, 0);
    if (source == D_800946F0) {
        D_800946F0 = source->next;
    } else {
        cursor = D_800946F0;
        previous = NULL;
        while (cursor != NULL) {
            if (source == cursor) {
                previous->next = source->next;
                cursor = NULL;
            } else {
                previous = cursor;
                cursor = cursor->next;
            }
        }
    }
    resource_deallocate(source);
}
