#ifndef CAPER_ROOM_CATCH_H
#define CAPER_ROOM_CATCH_H

#include "props.h"

typedef MeshRecord52 CatchMark;

typedef struct {
    RoomShot *camera;
    RoomActor *player;
    RoomPoint angles, left, right;
    CatchMark *low, *high, *thrower;
    const char *model, *idle, *headClip, *rightCatch, *leftCatch, *eatBoth, *eatRight, *eatLeft;
} CatchSettings;

typedef struct {
    RoomShot *camera;
    TossSetup toss;
    RoomActor *player;
    ThrowingActor *target;
    s32 headHit, caughtRight, caughtLeft;
    RoomPoint center, leftLimit, rightLimit;
    s32 motion, speed, leftHeight, rightHeight;
    s32 frame, headFrame, leftFrame, rightFrame;
    s32 rewardSound, biteSound;
    s32 phase;
    u32 rightCount, leftCount;
    u32 radius;
    RoomClip *idle, *headClip, *rightCatch, *leftCatch, *eatBoth, *eatRight, *eatLeft;
    RoomNode *leftTop, *rightTop;
    RoomNode *joints[0];
} CatchState;

typedef struct {
    RoomActor actor;
    CatchState state;
} Catcher;

enum {
    CATCH_HEAD = 3,
    CATCH_RIGHT_FIRST = 5,
    CATCH_LEFT_HAND = 24,
    CATCH_RIGHT_HAND = 27,
    CATCH_LEFT_FIRST = 28,
    CATCH_STACK_LIMIT = 12
};

Catcher *spawn_catcher(CatchSettings *settings);
void tick_catch_round(Catcher *catcher);
s32 filter_catch_contact(RoomActor *actor, RoomActor *other);
s32 resolve_catch_contact(RoomActor *actor, RoomActor *other);
s32 contact_test_object_node(RoomActor *actor, RoomNode *node, RoomPoint *a, RoomPoint *b);

extern s32 gHudMode;
extern s32 gFadeFramesLeft;
extern u8 gFadeRed, gFadeGreen, gFadeBlue, gFadeAlpha;
extern s32 gFadeAlphaQ16;
extern s32 gFadeStepQ16;
extern void *gCatchSongData, *gSongData;
extern s32 gCatchSongHandle, gSongHandle;

void begin_catch_fade(RoomActor *actor, CatchState *state);
void finish_catch_round(RoomActor *actor, CatchState *state);
s32 start_catch_round(RoomActor *player, const char *camera, const char *leftName,
                      const char *rightName, const char *lowName, const char *highName,
                      const char *throwerName, s32 song);
s32 catch_target_height(Catcher *catcher);

#endif
