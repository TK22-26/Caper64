#ifndef CAPER_ROOM_ACTIONS_H
#define CAPER_ROOM_ACTIONS_H

#include "room_script.h"
#include "screen_graphics.h"

enum {
    PLAYER_NORMAL,
    PLAYER_NARROW_VIEW,
    PLAYER_PICK_UP,
    PLAYER_BRING_FORWARD,
    PLAYER_INSPECT,
    PLAYER_PUT_BACK,
    PLAYER_WIDEN_VIEW,
    PLAYER_SOUND_CUE,
    PLAYER_HOLD,
    PLAYER_HOLD_ALT
};

enum {
    PLAYER_PICKUP_JOINT = 44,
    PLAYER_RETURN_JOINT = 61
};

extern s32 D_800BB170;
extern void *D_800B3284, *D_800BB4C0;
extern const char *D_800B5878;

void grant_item(const char *name);
void move_player_on_floor(RoomActor *actor, RoomPlayerState *state, s32 allowCamera);
void steer_player(RoomActor *actor, RoomPlayerState *state);
void initialize_perspective(s32 fieldOfView, s32 aspect, s32 nearClip, s32 farClip,
                            s32 width, s32 height, s32 left, s32 top, void *view);

#endif
