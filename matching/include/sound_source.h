#ifndef CAPER_SOUND_SOURCE_H
#define CAPER_SOUND_SOURCE_H

#include "common.h"

typedef struct {
    s32 x, y, z;
} SoundPosition;

typedef struct {
    s32 x, z;
} SoundPoint;

typedef struct {
    u8 reserved[0xC];
    SoundPosition position;
} SoundActor;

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

extern SoundSource *D_800946F0;
extern SoundPosition D_800946F4;

extern void *resource_allocate(u32 size);
extern void resource_deallocate(void *memory);
extern s32 music_start_effect_ex(s32 effect, s32 volume, s32 pan, s32 restart, s32 limit);
extern void music_stop_handle(s32 handle, s32 fade);
extern void music_set_volume(s32 handle, s32 volume);
extern void music_set_pan(s32 handle, s32 pan);
extern s32 music_start_song(void *song);
extern void *load_rom_block(u32 start, u32 length);

s32 spatialize_sound(SoundPosition *ear, SoundPosition *point, s32 *volume, s32 *pan, s32 *distance);
void build_sound_cone(SoundSource *source, SoundPosition *point, s32 angle, s32 spread);
s32 inside_sound_cone(SoundSource *source, SoundPosition *point);
s32 update_sound_source(SoundActor *actor, SoundSource *source);
f32 sound_doppler_offset(SoundSource *source, s32 distance);

#endif
