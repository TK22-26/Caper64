#include "sequence/commands.h"

s32 music_start_song(void *song)
{
    s32 handle = start_music_sequence(song);

    queue_clear_voice_flag(handle);
    return handle;
}
