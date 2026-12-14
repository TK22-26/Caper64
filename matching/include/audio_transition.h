#ifndef CAPER_AUDIO_TRANSITION_H
#define CAPER_AUDIO_TRANSITION_H

#include "common.h"

typedef struct {
    u32 start, end;
} SongEntry;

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

extern AudioTransition gAudioTransitions[8];
extern s32 gAudioTransitionWriteIndex;

void defer_music_start(void *data, s32 *destination);
void defer_voice_stop(s32 handle, s32 fade);
void retire_music_buffer(void *data, s32 handle, s32 fade);
s32 poll_audio_transitions(void);

void load_music_track(s32 track);
void stop_music_track(void);

extern void *gSongData;
extern s32 gSongHandle, gTitleMusicHandle;
extern SongEntry gSongTable[];

#endif
