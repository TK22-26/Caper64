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
void node_set_flag(RoomNode *node, s32 enabled);
void node_set_tree_flag(RoomNode *node, s32 enabled);

extern RoomActor *D_800B3288;
extern s32 D_800BB014;
extern s32 D_800B2E44;
extern u8 D_800BAFE0, D_800C0BA2, D_800BB16C, D_800BFB68;
extern s32 D_800B2FC4;
extern s32 D_800BB098;
extern void *D_800C15AC, *D_800BFB80;
extern s32 D_800C06C0, D_800B3280;

void object_resume_all(void);
void sync_player_heading(RoomPlayer *player);
void retire_music_buffer(void *song, s32 handle, s32 fade);
s32 music_start_song(void *song);

#endif
