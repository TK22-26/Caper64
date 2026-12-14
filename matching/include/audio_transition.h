#ifndef CAPER_AUDIO_TRANSITION_H
#define CAPER_AUDIO_TRANSITION_H

#include "common.h"

enum TransitionKind {
    AUDIO_FREE,
    AUDIO_STOP,
    AUDIO_RELEASE,
    AUDIO_START
};

typedef struct {
    void *data;
    s32 kind;
    s32 *destination;
    s32 handle;
    s32 delay;
} AudioTransition;

extern AudioTransition D_80094740[8];
extern s32 D_800947E0;
extern void music_stop_handle(s32 handle, s32 fade);

#endif
