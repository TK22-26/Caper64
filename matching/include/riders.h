#ifndef CAPER_RIDERS_H
#define CAPER_RIDERS_H

#include "game_dialogue.h"

typedef struct {
    s32 state;
    RoomPoint acceleration;
    s32 cueBase;
    u32 countdown;
    s32 invulnerable, pause, steeringFrame;
    s32 lastYaw, pathYaw, reserved2C;
    s32 speed;
    Triangle *floor;
    s32 reacting;
    RoomClip *current, *previous, *steer, *fall, *bump;
    SoundSource *sound;
    RoomNode *root;
    void *joints[0];
} RideState;

typedef struct {
    RoomActor actor;
    RideState state;
} Rider;

typedef struct {
    s32 phase, pursuit;
    Triangle *floor;
    u32 frame;
    s32 reacting;
    RoomClip *current, *run, *strike, *other;
    u32 turnFrames;
    s32 turnInterval, cooldown, cueBase;
    s32 delay, ramp, turnStep, yaw;
    s32 turnsLeft;
    s32 turnTimer, speed, goalSpeed, acceleration;
    void *joints[0];
} PursuitState;

typedef struct {
    RoomActor actor;
    PursuitState state;
} Pursuer;

typedef struct {
    s32 motor, bump, fall;
    char path[20], camera[20];
    char riderPoint[20], riderModel[20], ride[20], steer[20], bumpClip[20], fallClip[20];
    char pursuerPoint[20], pursuerModel[20], run[20], extra[20], strike[20];
    u32 reserved110[2];
    s32 pursuerSegment, riderSegment;
    f32 pursuerTime, riderTime;
} ChaseCourse;

extern ChaseCourse D_80089C30, D_80089D58, *D_80095560;
extern Spline *D_80095564;
extern SplineCursor D_80095568, D_80095598, D_800955C8;
extern MeshRecord108 D_800955F8;
extern Rider *D_80095664;
extern Pursuer *D_80095668;
extern Basis D_80095670;
extern RoomActor *D_800BBAB4;
extern RoomPad D_800BFB50;
extern s32 D_800B594C;

void euler_rotation_q12(RoomPoint *angles, Basis *matrix);
u32 length_int3(RoomPoint *point);
s32 distance_int3(RoomPoint *a, RoomPoint *b);
s16 heading_integer(s32 x1, s32 z1, s32 x2, s32 z2);
void release_sound_source(SoundSource *source);

void begin_chase_fade(Rider *rider, RideState *ride);
void aim_chase_camera(Rider *rider, RideState *ride);
void advance_chase_camera(Rider *rider, RideState *ride);
void play_rider_cue(RoomActor *actor, u16 cue);
void play_pursuer_cue(RoomActor *actor, u16 cue);
s32 stagger_rider(Rider *rider, s32 obstacle);
s32 rider_contact(RoomActor *actor, RoomActor *other);
void accelerate_rider(Rider *rider, RideState *ride);
void damp_rider_speed(Rider *rider, RideState *ride);
void integrate_rider_velocity(Rider *rider, RideState *ride);
void update_rider_motion(Rider *rider, RideState *ride);
void finish_rider_reaction(Rider *rider, RideState *ride);
void tick_rider(RoomActor *actor);
void stop_rider_sound(Rider *rider);
s32 pursuer_contact(RoomActor *actor, RoomActor *other);
void reset_pursuer(Pursuer *actor, PursuitState *ride, s32 mode);
void resume_pursuer(Pursuer *actor, PursuitState *ride);
void move_pursuer(Pursuer *pursuer, PursuitState *ride);
void tick_pursuer(RoomActor *actor);
Pursuer *spawn_pursuer(void);
Rider *spawn_rider(void);
s32 configure_chase_camera(void);
s32 start_chase_course(RoomActor *actor, s32 mode);

#endif
