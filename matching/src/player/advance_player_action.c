#include "room_actions.h"

void advance_player_action(RoomActor *actor, RoomPlayerState *state)
{
    RoomPoint target;
    RoomNode *hand;

    switch (state->action) {
    case PLAYER_NORMAL:
        break;
    case PLAYER_NARROW_VIEW:
        state->action = PLAYER_PICK_UP;
        state->animate = 1;
        state->finishOnWrap = 1;
        if (state->item->position.y < (s32)((u32)actor->size / 4) + actor->position.y) {
            state->clip = state->pickupLow;
        } else {
            state->clip = state->pickupHigh;
        }
        state->frame = 0;
        break;
    case PLAYER_PICK_UP:
        state->action = PLAYER_BRING_FORWARD;
        state->timer = 8;
        target.x = 0;
        target.y = 0;
        target.z = -(D_800BB7F0[0].nearClip + state->item->size);
        transform_q12(D_800C02C8[0], &target, &target);
        target.x += ((Basis *)D_800C02C8[0])->row[3][0] / 4096;
        target.y += ((Basis *)D_800C02C8[0])->row[3][1] / 4096;
        target.z += ((Basis *)D_800C02C8[0])->row[3][2] / 4096;

        /* Eight frames of Q12 travel, shrinking large items to a radius of 150. */
        state->itemStep.x = (target.x - state->item->position.x) * 512;
        state->itemStep.y = (target.y - state->item->position.y) * 512;
        state->itemStep.z = (target.z - state->item->position.z) * 512;
        state->scaleStep = 0;
        if ((u32)state->item->size > 150) {
            state->scaleStep = (4096 - (150 * 4096) / (u32)state->item->size) * 512;
        }
        state->item->angles.x = 0;
        state->item->angles.y = 0;
        state->item->angles.z = 0;
        state->item->brightness = 4096;
        break;
    case PLAYER_BRING_FORWARD:
        state->action = PLAYER_INSPECT;
        state->timer = 450;
        D_800BB014 = 2;
        D_800B5878 = ((RoomScriptActor *)state->item)->state.name;
        D_800B3284 = D_800BB4C0;
        break;
    case PLAYER_INSPECT:
        state->action = PLAYER_PUT_BACK;
        state->timer = 8;
        D_800BB014 = 0;
        hand = state->joints[PLAYER_RETURN_JOINT];
        state->itemStep.x = (hand->worldX / 4096 - state->item->position.x) * 512;
        state->itemStep.y = (hand->worldY / 4096 - state->item->position.y) * 512;
        state->itemStep.z = (hand->worldZ / 4096 - state->item->position.z) * 512;
        break;
    case PLAYER_PUT_BACK:
        state->action = PLAYER_WIDEN_VIEW;
        state->timer = 12;
        state->zoomStep = 5 * 4096;
        state->screenHeight = 180 * 4096;
        grant_item(((RoomScriptActor *)state->item)->state.name);
        object_destroy(state->item);
        break;
    case PLAYER_WIDEN_VIEW:
    case PLAYER_SOUND_CUE:
        state->action = PLAYER_NORMAL;
        object_resume_all();
        D_800BB170 = 0;
        break;
    case PLAYER_HOLD:
        state->action = PLAYER_NORMAL;
        break;
    }
}
