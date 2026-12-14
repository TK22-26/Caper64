#include "sound_source.h"
#include "heap.h"
#include "sequence/playback.h"

void release_sound_source(SoundSource *source) {
    SoundSource *cursor;
    SoundSource *previous;

    music_stop_handle(source->handle, 0);
    if (source == gSoundSourceList) {
        gSoundSourceList = source->next;
    } else {
        cursor = gSoundSourceList;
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
