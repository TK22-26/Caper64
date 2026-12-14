#include "room_script.h"

void release_sound_source(SoundSource *source);
void retire_music_buffer(void *song, s32 handle, s32 fade);

void release_actor_audio(RoomScriptActor *body)
{
    if (body->state.voice) {
        release_sound_source(body->state.voice);
    }
    if (body->state.song) {
        retire_music_buffer(body->state.song, body->state.songHandle, 0);
        body->state.song = NULL;
    }
}
