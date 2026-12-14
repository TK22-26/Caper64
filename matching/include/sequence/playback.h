#ifndef CAPER_SEQUENCE_PLAYBACK_H
#define CAPER_SEQUENCE_PLAYBACK_H

#include "common.h"

s32 music_start_song(void *song);
void music_stop_group(s32 mask, s32 fade);
s32 music_count_handle(s32 handle);
s32 music_stop_handle(s32 handle, s32 fade);
void music_set_master_volume(u32 channels, s32 volume);
s32 music_set_volume(s32 handle, s32 volume);
s32 music_set_pan(s32 handle, s32 pan);
s32 music_start_effect_ex(s32 effect, s32 volume, s32 pan, s32 restart, s32 priority);
s32 adjust_voice_parameter(s32 handle, s32 value);

s32 music_set_frequency(s32 handle, f32 frequency);

#endif
