#ifndef CAPER_PROPS_H
#define CAPER_PROPS_H

#include "room_models.h"

/* Toss parameters are embedded in the catcher's state. */
typedef struct {
    RoomPoint angles, position, lowPoint, highPoint, left, right;
    const char *model, *clip;
    RoomActor *catcher;
} TossSetup;

typedef struct {
    s32 canToss;
    RoomPoint lowPoint, highPoint, left, right;
    u32 frame;
    RoomClip *clip;
    RoomActor *catcher;
    RoomNode *joints[0];
} TossState;

typedef struct {
    RoomActor actor;
    TossState state;
} ThrowingActor;

typedef struct {
    RoomPoint velocity, angles, position;
    const char *model;
} FallingSetup;

typedef struct {
    RoomActor actor;
    RoomPoint acceleration;
    RoomNode *joints[0];
} FallingProp;

void set_prop_gravity(RoomActor *self, RoomPoint *acceleration);
void accelerate_falling_prop(RoomActor *self, RoomPoint *acceleration);
void move_falling_prop(RoomActor *self, RoomPoint *acceleration);

s32 toss_contact(RoomActor *obstacle, RoomActor *moving);
s32 falling_prop_contact(RoomActor *obstacle, RoomActor *moving);
s32 on_toss_contact(RoomActor *obstacle, RoomActor *moving);
s32 on_falling_prop_contact(RoomActor *obstacle, RoomActor *moving);
void tick_prop_toss(RoomActor *actor);
void tick_falling_prop(RoomActor *actor);
ThrowingActor *spawn_prop_toss(TossSetup *setup);
FallingProp *spawn_falling_prop(FallingSetup *setup);

void enable_prop_toss(ThrowingActor *self);
void disable_prop_toss(ThrowingActor *self);
s32 test_prop_contact(RoomActor *prop, RoomActor *other);
void animate_room_prop(RoomProp *prop);
s32 handle_prop_contact(RoomActor *prop, RoomActor *other);

#endif
