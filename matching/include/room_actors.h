#ifndef CAPER_ROOM_ACTORS_H
#define CAPER_ROOM_ACTORS_H

#include "geometry.h"
#include "resources.h"
#include "scene_object.h"
#include "screen_graphics.h"

typedef Vector3 RoomPoint;

/* Room-specific state follows the same object and node records used by the renderer. */
typedef SceneObject RoomActor;
typedef SceneNode RoomNode;
typedef AnimationClip RoomClip;
typedef MeshRecord108 RoomShot;
typedef Triangle RoomFloor;

typedef struct {
    u32 frame;
    RoomClip *clip;
    RoomNode *joints[0];
} RoomPropState;

typedef struct {
    RoomActor actor;
    RoomPropState state;
} RoomProp;

typedef struct {
    RoomActor *item;
    RoomPoint eye;
    Basis camera;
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
    RoomNode *shadow;
    RoomNode *joints[0];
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
    RoomNode *joints[0];
} RoomPickup;

typedef struct {
    RoomActor actor;
    u32 pickup;
    s32 step;
    RoomNode *joints[0];
} RoomSnack;

extern RoomPlayer *gPlayer;
extern s32 gPlayerCourage;
extern s32 gCourageBoostActive;
extern s32 gControlStyle;
extern ScreenViewport gRoomViewport[];

void player_pose_sound(RoomActor *actor, u16 effect);
void run_player_action(RoomActor *actor, RoomPlayerState *state);
void advance_player_action(RoomActor *actor, RoomPlayerState *state);
void steer_camera_relative(RoomActor *actor, RoomPlayerState *state);
void steer_tank(RoomActor *actor, RoomPlayerState *state);
void steer_digital(RoomActor *actor, RoomPlayerState *state);
void change_clip_planes(s32 fieldOfView, s32 nearClip, s32 farClip, void *viewport);
void mark_pickup_collected(u32 id);
s32 pickup_available(u32 id);
s32 adjust_player_courage(s32 delta);
s32 contact_test_objects(RoomActor *first, RoomActor *second, RoomPoint *a, RoomPoint *b);
s32 contact_resolve_motion(RoomPoint *point, RoomPoint *velocity,
                           RoomPoint *other, RoomPoint *delta, s32 weight);

extern Basis *gActiveCamera[1];

s32 default_player_contact(RoomActor *player, RoomActor *other);
s32 dispatch_player_contact(RoomActor *player, RoomActor *other);
void apply_camera_lighting(RoomPlayer *player, RoomShot *shot);

void begin_courage_boost(void);
void end_courage_boost(void);
void set_player_camera(RoomPlayer *player, RoomShot *shot);
void sync_player_heading(RoomPlayer *player);
void player_start_pickup(RoomPlayer *player, RoomActor *item);

s32 player_camera_yaw(RoomPlayer *player);
void pulse_snack(RoomSnack *snack);
s32 collect_snack(RoomActor *snack, RoomActor *other);
void check_pickup(RoomPickup *pickup);
void update_player(RoomPlayer *player);
void reposition_player(RoomActor *actor, RoomPoint *position);
RoomPlayer *create_player(void *spawn);
RoomFloor *player_floor(RoomPlayer *player);
s32 player_pace(RoomPlayer *player);
s32 player_action(RoomPlayer *player);
s32 player_can_take_hit(RoomPlayer *player);
void hit_player(RoomPlayer *player, s32 delta, s32 cooldown);
void lock_player(RoomPlayer *player);
void unlock_player(RoomPlayer *player);
void refresh_player_lighting(RoomPlayer *player);
void player_start_cue(RoomPlayer *player, s32 ticks);

#endif
