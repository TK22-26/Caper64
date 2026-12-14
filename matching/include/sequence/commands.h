#ifndef CAPER_AUDIO_COMMANDS_H
#define CAPER_AUDIO_COMMANDS_H

#include "common.h"

typedef struct {
    u8 type;
    u8 reserved[3];
    s32 value;
} VoiceCommand;

extern s32 gEffectMode;
extern s32 gVoiceCommandReadIndex;
extern s32 gVoiceCommandWriteIndex;
extern s32 gVoiceCommandCapacity;
extern VoiceCommand *gVoiceCommands;

enum { SET_VOICE_FLAG, CLEAR_VOICE_FLAG, CHANGE_EFFECT };

extern s32 gRequestedEffectPreset;
extern u16 gEffectsMasterVolume;
extern u16 gMusicMasterVolume;

s32 push_audio_command(VoiceCommand *command);
s32 select_effect_preset(s32 index);
void *allocate_mixer_bytes(s32 bytes);
void move_mixer_bytes(u8 *dest, u8 *src, u32 count);
s32 start_music_sequence(void *song);
void queue_clear_voice_flag(s32 handle);

void process_audio_command(VoiceCommand *command);
void queue_effect_change(s32 effect);
void reset_mixer_heap(u8 *buffer, s32 bytes);
s32 mixer_heap_usage(void);

#endif
