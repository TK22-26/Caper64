#ifndef CAPER_AUDIO_COMMANDS_H
#define CAPER_AUDIO_COMMANDS_H

#include "common.h"

typedef struct {
    u8 type;
    u8 reserved[3];
    s32 value;
} VoiceCommand;

extern s32 D_800B0690;
extern s32 D_800B06A4;
extern s32 D_800B06A8;
extern s32 D_800B06AC;
extern VoiceCommand *D_800B06B0;

enum { SET_VOICE_FLAG, CLEAR_VOICE_FLAG, CHANGE_EFFECT };

extern s32 D_800B0694;
extern u16 D_800B067C;
extern u16 D_800B067E;

s32 push_audio_command(VoiceCommand *command);
s32 select_effect_preset(s32 index);
void *allocate_mixer_bytes(s32 bytes);
void move_mixer_bytes(u8 *dest, u8 *src, u32 count);
s32 start_music_sequence(void *song);
void queue_clear_voice_flag(s32 handle);

#endif
