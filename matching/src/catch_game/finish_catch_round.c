#include "audio_transition.h"
#include "room_catch.h"
#include "room_script.h"
#include "sequence/playback.h"

void finish_catch_round(RoomActor *actor, CatchState *state)
{
    gItemPreview->hidden = 0;
    gHudMode = 0;
    state->player->hidden = 0;
    object_resume_all();
    sync_player_heading(gPlayer);
    object_destroy(actor);
    object_destroy(state->target);

    if (gCatchSongData) {
        retire_music_buffer(gCatchSongData, gCatchSongHandle, 0);
        gCatchSongData = NULL;
    }
    if (gSongData) {
        gSongHandle = music_start_song(gSongData);
    }
}
