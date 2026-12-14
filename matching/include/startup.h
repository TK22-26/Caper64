#ifndef CAPER_STARTUP_H
#define CAPER_STARTUP_H

#include "common.h"

s32 initialize_game_memory(void);
s32 initialize_audio_runtime(void);
s32 allocate_graphics_buffers(void);
void reset_game_globals(void);
s32 load_audio_banks(void);
void check_tv_standard(void);
void run_episode_loop(void);
void run_title_loop(void *arg);
void run_initial_thread(void *arg);

extern s32 gInitialPadCount;

#endif
