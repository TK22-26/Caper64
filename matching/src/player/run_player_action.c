#include "room_actions.h"
#include "game_dialogue.h"

extern u32 D_80084990[], D_800849A0;
extern RoomPad D_800BFB50, D_800BAFC0;

RoomActor *visit_object_groups(RoomActor *actor, u32 *groups, u32 count,
                               RoomContact handler, u32 *flags);
s32 random_below(s32 limit);

void run_player_action(RoomActor *actor, RoomPlayerState *state)
{
    u32 flags;
    RoomNode *hand;
    s32 height;

    switch (state->action) {
    case PLAYER_NORMAL:
        visit_object_groups(actor, D_80084990, D_800849A0, dispatch_player_contact, &flags);
        if (D_800BAFF4) {
            move_player_on_floor(actor, state, 1);
            if (!state->action) {
                steer_player(actor, state);
                if (!--state->idleTimer) {
                    state->idleTimer = 1350;
                    state->animate = 1;
                    state->finishOnWrap = 1;
                    state->frame = 0;
                    if (random_below(1)) {
                        state->clip = state->idleA;
                    } else {
                        state->clip = state->idleB;
                    }
                }
            }
        }
        break;
    case PLAYER_NARROW_VIEW:
        if (state->timer) {
            state->screenHeight -= state->zoomStep;
            height = (state->screenHeight + 2048) / 4096;
            initialize_perspective(D_800BB7F0[0].fieldOfView, 320 * 4096 / height,
                                   D_800BB7F0[0].nearClip, D_800BB7F0[0].farClip,
                                   480, height, 0, (240 - height) / 2, D_800BB7F0);
            state->timer--;
        } else {
            advance_player_action(actor, state);
        }
        break;
    case PLAYER_PICK_UP:
        if ((u32)state->frame >= state->clip->frameCount / 2) {
            hand = state->joints[PLAYER_PICKUP_JOINT];
            state->item->position.x = hand->worldX / 4096;
            state->item->position.y = hand->worldY / 4096;
            state->item->position.z = hand->worldZ / 4096;
            state->item->transformValid = 0;
        }
        if ((u32)state->frame == state->clip->frameCount / 2) {
            play_sound_effect(actor, 0x6B, 0, 4096);
        }
        break;
    case PLAYER_BRING_FORWARD:
        if (state->timer) {
            state->item->position.x += state->itemStep.x / 4096;
            state->item->position.y += state->itemStep.y / 4096;
            state->item->position.z += state->itemStep.z / 4096;
            state->item->scale.x -= state->scaleStep / 4096;
            state->item->scale.y -= state->scaleStep / 4096;
            state->item->scale.z -= state->scaleStep / 4096;
            state->item->transformValid = 0;
            state->timer--;
        } else {
            advance_player_action(actor, state);
        }
        break;
    case PLAYER_INSPECT:
        if (state->timer) {
            state->item->angles.y += 100;
            state->item->transformValid = 0;
            state->timer--;
            if ((D_800BFB50.buttons & 0x8000) && !(D_800BAFC0.buttons & 0x8000)) {
                advance_player_action(actor, state);
            }
        } else {
            advance_player_action(actor, state);
        }
        break;
    case PLAYER_PUT_BACK:
        if (state->timer) {
            state->item->position.x += state->itemStep.x / 4096;
            state->item->position.y += state->itemStep.y / 4096;
            state->item->position.z += state->itemStep.z / 4096;
            state->item->transformValid = 0;
            state->timer--;
        } else {
            advance_player_action(actor, state);
        }
        break;
    case PLAYER_WIDEN_VIEW:
        if (state->timer) {
            state->screenHeight += state->zoomStep;
            height = (state->screenHeight + 2048) / 4096;
            initialize_perspective(D_800BB7F0[0].fieldOfView, 320 * 4096 / height,
                                   D_800BB7F0[0].nearClip, D_800BB7F0[0].farClip,
                                   480, height, 0, (240 - height) / 2, D_800BB7F0);
            state->timer--;
        } else {
            advance_player_action(actor, state);
        }
        break;
    case PLAYER_SOUND_CUE:
        if (state->timer >= 0 && (u32)state->frame == state->clip->frameCount / 2) {
            play_sound_effect(actor, state->timer, 0, 4096);
        }
        break;
    case PLAYER_HOLD:
    case PLAYER_HOLD_ALT:
        visit_object_groups(actor, D_80084990, D_800849A0, dispatch_player_contact, &flags);
        if (D_800BAFF4) {
            move_player_on_floor(actor, state, 0);
            actor->velocity.x = 0;
            actor->velocity.y = 0;
            actor->velocity.z = 0;
        }
        break;
    }
}
