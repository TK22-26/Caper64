#include "room_catch.h"

void finish_catch_round(RoomActor *actor, CatchState *state)
{
    D_800B3288->hidden = 0;
    D_800BB014 = 0;
    state->player->hidden = 0;
    object_resume_all();
    sync_player_heading(D_800BBA80);
    object_destroy(actor);
    object_destroy(state->target);

    if (D_800C15AC) {
        retire_music_buffer(D_800C15AC, D_800C06C0, 0);
        D_800C15AC = NULL;
    }
    if (D_800BFB80) {
        D_800B3280 = music_start_song(D_800BFB80);
    }
}
