#ifndef CAPER_ROOM_SCRIPT_H
#define CAPER_ROOM_SCRIPT_H

#include "geometry.h"
#include "room_models.h"
#include "sound_source.h"

typedef struct {
    u32 updateOffset;
    u8 commands[0];
} RoomScript;

typedef struct {
    void *song;
    u8 flags[4];
    RoomScript *script;
    const void *resume;
    s16 variables[8];
    SoundSource *voice;
    RoomFloor *floor;
    char name[16];
    char scriptName[16];
    RoomPoint target;
    RoomPoint origin;
    s32 resumePending, timer, endReached, completed, loop;
    s32 pitch, id, approach, speed, targetStep, turnStep, collision;
    s32 pulseStep, brightness, songHandle;
    s32 targetDistance, targetAngle, moveDelay, rampFrames;
    s32 floorId;
    s32 turnVelocity, heading, turnFrames, turnTimer;
    s32 range, rangeLimit, rangeStep;
    s32 groundY, shadowX, shadowZ;
    s32 mode, moveStage, previousMode;
    s32 step, frame;
    SplineCursor path;
    RoomClip *clip;
    RoomNode *model;
    RoomNode *shadow;
    void *joints[0];
} RoomScriptState;

typedef struct {
    RoomActor actor;
    RoomScriptState state;
} RoomScriptActor;

extern u8 *D_800948EC;
extern u8 *D_800948E8;
extern s16 *D_800948D4;
extern s16 *D_800948D0;
extern s32 D_800BBB10;
extern s32 D_800BB014;

void *resource_allocate_clear(u32 size);
void heap_fill(void *memory, u32 size, u32 value);
void object_resume_all(void);
void sync_player_heading(RoomPlayer *player);
void advance_script_actor(RoomActor *actor, RoomScriptState *state);
void update_actor_shadow(RoomActor *actor, RoomScriptState *state);
void pulse_script_actor(RoomActor *actor, RoomScriptState *state);
s32 script_contact_player(RoomActor *actor, RoomActor *player);
s32 script_contact_actor(RoomActor *actor, RoomActor *other);
s32 execute_event_script(const u8 *pc, RoomActor *body, RoomScriptState *state,
                         s32 trigger, s32 direction, s32 value, RoomActor *other);
s32 initialize_script(RoomScript *script, RoomActor *body, RoomScriptState *state,
                      s32 trigger, s32 direction, s32 value, RoomActor *other);
s32 update_script(RoomScript *script, RoomActor *body, RoomScriptState *state,
                  s32 trigger, s32 direction, s32 value, RoomActor *other);

#endif
