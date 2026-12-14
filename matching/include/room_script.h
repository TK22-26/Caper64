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
    RoomNode *joints[0];
} RoomScriptState;

typedef struct {
    RoomActor actor;
    RoomScriptState state;
} RoomScriptActor;

extern u8 *gScriptFlags;
extern u8 *gSavedScriptFlags;
extern s16 *gScriptVariables;
extern s16 *gSavedScriptVariables;
extern s32 gScriptMusicTrack;
extern s32 gHudMode;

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

s32 dispatch_script_contact(RoomActor *actor, RoomActor *other);
RoomActor *find_actors_by_name(const char *name);
void plan_actor_turn(RoomActor *actor, RoomScriptState *state);

void move_script_actor(RoomActor *actor, RoomScriptState *state);
void play_actor_sound(RoomScriptActor *body, u16 effect);
void update_script_actor(RoomScriptActor *body);
void release_actor_audio(RoomScriptActor *body);
void position_script_actor(RoomActor *actor, RoomPoint *position);
RoomActor *find_actors_by_id(s32 id);
s32 update_room_script(RoomScript *script, RoomActor *body, RoomScriptState *state,
                       s32 trigger, s32 direction, s32 value, RoomActor *other);
s32 allocate_script_buffers(void);
void clear_script_buffers(void);

extern char gScriptNames[][16];
extern RoomActor *gScriptActorHead;
extern RoomScript *gEpisodeScript, *gRoomScript;

#endif
