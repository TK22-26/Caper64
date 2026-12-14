#ifndef CAPER_ROOM_CINEMA_H
#define CAPER_ROOM_CINEMA_H

#include "geometry.h"
#include "room_models.h"
#include "room_text.h"

enum {
    TRACK_DONE = 0,
    TRACK_READY = 1,
    TRACK_PLAY = 2,
    TRACK_WALK = 3,
    TRACK_HOLD = 5,
    TRACK_SYNC = 6,
    TRACK_FADE = 7,
    TRACK_WAIT_FADE = 8,
    TRACK_ZOOM = 9,
    TRACK_DIALOG = 10,
    TRACK_PATH = 11,
    TRACK_AUDIO = 12,
    TRACK_ITEM = 13,
    TRACK_LOOP = 14,
    TRACK_SKIP = 15
};

typedef struct CutsceneActor CutsceneActor;
typedef struct CutsceneDirector CutsceneDirector;

typedef struct {
    u32 count;
    u32 offsets[0];
} Cutscene;

typedef struct {
    char name[16];
    u8 commands[0];
} CutsceneTrack;

typedef struct {
    char name[16];
    f32 lastParameter;
    CutsceneActor *item, *giver, *recipient;
    RoomPoint origin, fixedPosition;
    s32 endReached, finishPath, loop, soundBank;
    RoomPoint itemStep;
    s32 itemFrames;
    void *sound;
    s32 lastPoint;
    s32 viewHeight, zoomFrames, zoomStep, walkFrames;
    u8 reserved70[8];
    s32 speed, frame;
    RoomClip *clip;
    CutsceneDirector *director;
    s32 soundHandle, pitch;
    u32 shadowX, shadowZ;
    s32 groundY, reserved9C;
    u32 action;
    s32 phase, counter;
    u8 *script;
    SplineCursor path;
    RoomNode *shadow;
    RoomNode *model;
    RoomNode *joints[0];
} CutsceneState;

struct CutsceneActor {
    RoomActor actor;
    CutsceneState state;
};

typedef struct {
    Cutscene *scene;
    Basis *savedCamera;
    Basis camera;
    s32 frame, phase, skipped;
    CutsceneActor *actors[0];
} CutsceneDirectorState;

struct CutsceneDirector {
    RoomActor actor;
    CutsceneDirectorState state;
};

extern RoomTextDirectory *gEpisodeText;
extern RoomActor *gCutsceneActorHead;
extern s32 gFadeFramesLeft;
extern s32 gCutsceneTrackReady;

CutsceneDirector *create_cutscene_director(Cutscene *scene);
CutsceneActor *create_cutscene_actor(CutsceneDirector *director, CutsceneTrack *track);
void play_cutscene_sound(CutsceneActor *actor, u16 effect);
void execute_cutscene_track(RoomActor *actor, CutsceneState *state);
s32 advance_cutscene_track(RoomActor *actor, CutsceneState *state);
void update_cutscene_shadow(RoomActor *actor, CutsceneState *state);
void update_cutscene_actor(CutsceneActor *actor);
void release_cutscene_item(CutsceneActor *actor);
void advance_cutscene_director(CutsceneDirector *director);

void set_cutscene_camera(CutsceneDirector *director, RoomShot *shot);
void restore_cutscene_camera(CutsceneDirector *director);
CutsceneActor *find_cutscene_actors(const char *name);
CutsceneActor *create_cutscene_item(const char *name);

#endif
