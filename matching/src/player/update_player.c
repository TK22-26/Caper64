#include "room_actors.h"

void update_player(RoomPlayer *player)
{
    RoomPlayerState *state = &player->state;

    if (player->actor.suspended) {
        return;
    }
    if (state->cooldown) {
        state->cooldown--;
    }
    run_player_action(&player->actor, state);
    if (state->animate && state->clip) {
        animation_apply_frame(&player->actor, state->joints, state->clip, state->frame,
                              player_pose_sound);
        player->actor.transformValid = 0;
        if ((u32)(++state->frame) >= state->clip->frameCount) {
            state->frame = 0;
            if (state->finishOnWrap) {
                state->finishOnWrap = 0;
                state->animate = 0;
                state->clip = NULL;
                advance_player_action(&player->actor, state);
            }
        }
    } else {
        player->actor.transformValid = 0;
        animation_apply_frame(&player->actor, state->joints, state->rest, 0, NULL);
    }
}
