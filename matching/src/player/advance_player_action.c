#include "game_dialogue.h"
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
        if (state->item->position.y < (s32)((u32)actor->radius / 4) + actor->position.y) {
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
        target.z = -(gRoomViewport[0].nearClip + state->item->radius);
        transform_q12(gActiveCamera[0], &target, &target);
        target.x += gActiveCamera[0]->row[3][0] / 4096;
        target.y += gActiveCamera[0]->row[3][1] / 4096;
        target.z += gActiveCamera[0]->row[3][2] / 4096;

        /* Eight frames of Q12 travel, shrinking large items to a radius of 150. */
        state->itemStep.x = (target.x - state->item->position.x) * 512;
        state->itemStep.y = (target.y - state->item->position.y) * 512;
        state->itemStep.z = (target.z - state->item->position.z) * 512;
        state->scaleStep = 0;
        if ((u32)state->item->radius > 150) {
            state->scaleStep = (4096 - (150 * 4096) / (u32)state->item->radius) * 512;
        }
        state->item->angles.x = 0;
        state->item->angles.y = 0;
        state->item->angles.z = 0;
        state->item->brightness = 4096;
        break;
    case PLAYER_BRING_FORWARD:
        state->action = PLAYER_INSPECT;
        state->timer = 450;
        gHudMode = 2;
        gHudMessageKey = ((RoomScriptActor *)state->item)->state.name;
        gHudMessageTable = gInspectionTextDirectory;
        break;
    case PLAYER_INSPECT:
        state->action = PLAYER_PUT_BACK;
        state->timer = 8;
        gHudMode = 0;
        hand = state->joints[PLAYER_RETURN_JOINT];
        state->itemStep.x = (hand->transform.row[3][0] / 4096 - state->item->position.x) * 512;
        state->itemStep.y = (hand->transform.row[3][1] / 4096 - state->item->position.y) * 512;
        state->itemStep.z = (hand->transform.row[3][2] / 4096 - state->item->position.z) * 512;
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
        gPlayerActionBusy = 0;
        break;
    case PLAYER_HOLD:
        state->action = PLAYER_NORMAL;
        break;
    }
}
