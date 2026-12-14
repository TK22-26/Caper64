#ifndef CAPER_SOUND_SOURCE_H
#define CAPER_SOUND_SOURCE_H

#include "scene_types.h"

typedef Vector3 SoundPosition;
typedef SceneObject SoundActor;

typedef struct {
    s32 x, z;
} SoundPoint;

typedef struct SoundSource {
    f32 pitch;
    SoundPosition position;
    s32 volume;
    s32 pan;
    s32 distance;
    SoundPoint cone[3];
    s32 lastDistance;
    s32 effect;
    s32 option;
    s32 handle;
    struct SoundSource *next;
    void *song;
    s32 fixed;
    s32 isSong;
    s32 directional;
    SoundActor *actor;
} SoundSource;

extern SoundSource *gSoundSourceList;
extern SoundPosition gListenerPosition;
extern Basis gListenerBasis;

s32 play_sound_effect(void *instance, s32 effect, s32 option, u32 scale);
s32 spatialize_sound(SoundPosition *ear, SoundPosition *point, s32 *volume, s32 *pan, s32 *distance);
void build_sound_cone(SoundSource *source, SoundPosition *point, s32 angle, s32 spread);
s32 inside_sound_cone(SoundSource *source, SoundPosition *point);
s32 update_sound_source(SoundActor *actor, SoundSource *source);
f32 sound_doppler_offset(SoundSource *source, s32 distance);

SoundSource *create_actor_sound(SoundActor *actor, s32 effect);
void release_sound_source(SoundSource *source);
void suspend_sound_sources(void);
void update_sound_sources(void);
void resume_sound_sources(void);
void update_listener_orientation(Basis *matrix);
void update_listener_position(SoundPosition *position);

void set_source_pitch(SoundSource *source, f32 pitch);
SoundSource *create_fixed_sound(s32 effect);
s32 sound_cone_half_plane(f32 ax, f32 az, f32 bx, f32 bz, f32 x, f32 z);

#endif
