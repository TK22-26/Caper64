#ifndef CAPER_ROOM_ACTORS_H
#define CAPER_ROOM_ACTORS_H

#include "geometry.h"
#include "screen_graphics.h"

typedef Vector3 RoomPoint;

typedef struct RoomActor RoomActor;
typedef struct RoomNode RoomNode;

struct RoomActor {
    s32 flags;
    s32 kind;
    u32 reserved08;
    RoomPoint position;
    RoomPoint velocity;
    RoomPoint angles;
    RoomPoint scale;
    s32 size;
    s32 hidden;
    s32 transformValid;
    s32 motionValid;
    s32 paused;
    RoomNode *root, *nodes;
    u8 reserved58[0x10];
    RoomActor *next;
    s32 suspended;
    u8 reserved70[0x14];
    RoomActor *match;
    u32 reserved88;
    void (*update)(RoomActor *actor);
    s32 (*contact)(RoomActor *self, RoomActor *other);
    u32 reserved94;
    void (*moveTo)(RoomActor *actor, RoomPoint *position);
    u32 reserved9C;
    s32 brightness;
};

typedef MeshRecord108 RoomShot;
typedef Triangle RoomFloor;

typedef struct {
    u32 frameCount;
} RoomClip;

typedef struct {
    u32 frame;
    RoomClip *clip;
    void *joints[0];
} RoomPropState;

typedef struct {
    RoomActor actor;
    RoomPropState state;
} RoomProp;

typedef struct {
    RoomActor *item;
    RoomPoint eye;
    u8 camera[0x40];
    RoomFloor *floor;
    s32 timer, zoomStep;
    RoomPoint itemStep;
    s32 scaleStep, screenHeight, steeringYaw, cameraYaw;
    u8 reserved11C[8];
    s32 floorId, action, frame, pace, cooldown, idleTimer;
    s32 locked, waitForNeutral, animate, finishOnWrap;
    RoomClip *clip;
    RoomClip *reverse;
    RoomClip *rest, *hurt, *hurtWeak, *run, *idleA, *idleB;
    RoomClip *pickupLow, *pickupHigh, *walk;
    void *trigger;
    void *shadow;
    void *joints[0];
} RoomPlayerState;

typedef struct {
    RoomActor actor;
    RoomPlayerState state;
} RoomPlayer;

typedef struct {
    RoomActor actor;
    u32 radius;
    s32 id;
    char name[16];
    void *joints[0];
} RoomPickup;

typedef struct {
    RoomActor actor;
    u32 pickup;
    s32 step;
    void *joints[0];
} RoomSnack;

extern RoomPlayer *D_800BBA80;
extern s32 D_800BAFF4;
extern s32 D_800B2FE8;
extern s32 D_80086ED8;
extern ScreenViewport D_800BB7F0[];

void animation_apply_frame(RoomActor *actor, void **joints, RoomClip *clip,
                           u32 frame, void (*sound)(RoomActor *, u16));
void player_pose_sound(RoomActor *actor, u16 effect);
void run_player_action(RoomActor *actor, RoomPlayerState *state);
void advance_player_action(RoomActor *actor, RoomPlayerState *state);
void steer_camera_relative(RoomActor *actor, RoomPlayerState *state);
void steer_tank(RoomActor *actor, RoomPlayerState *state);
void steer_digital(RoomActor *actor, RoomPlayerState *state);
void update_listener_position(RoomPoint *point);
void update_listener_orientation(void *camera);
void oriented_camera_pose_q12(void *camera, RoomPoint *eye, RoomPoint *target, RoomPoint *up);
void change_clip_planes(s32 fieldOfView, s32 nearClip, s32 farClip, void *viewport);
void mark_pickup_collected(u32 id);
s32 pickup_available(u32 id);
s32 adjust_player_courage(s32 delta);
s32 contact_test_objects(RoomActor *first, RoomActor *second, RoomPoint *a, RoomPoint *b);
s32 contact_resolve_motion(RoomPoint *point, RoomPoint *velocity,
                           RoomPoint *other, RoomPoint *delta, u32 weight);

extern void *D_800C02C8[1];
extern void *D_800C0D88;

s32 default_player_contact(RoomActor *player, RoomActor *other);
s32 dispatch_player_contact(RoomActor *player, RoomActor *other);
void apply_camera_lighting(RoomPlayer *player, RoomShot *shot);
void object_destroy(void *actor);
s32 play_sound_effect(void *actor, s32 effect, s32 channel, u32 scale);

#endif
