#include "room_script.h"
#include "audio_transition.h"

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
