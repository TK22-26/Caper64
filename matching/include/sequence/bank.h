#ifndef CAPER_SEQUENCE_BANK_H
#define CAPER_SEQUENCE_BANK_H

#include "common.h"

typedef struct {
    u8 *stream;
    u32 flags;
} SampleEntry;

typedef struct {
    s32 count;
    void *header;
    u32 flags;
    u32 relocated;
    u8 *data;
    u16 *detail;
    SampleEntry entries[0];
} SequenceTable;

typedef struct {
    u32 address;
    u32 size;
    u8 type;
    u8 relocated;
    u16 reserved0A;
    void *loop;
    void *book;
} WaveSample;

typedef struct {
    u32 reserved00[4];
    s32 state;
    u8 reserved14[12];
    s32 count;
    u8 *notes;
    f32 *tuning;
    WaveSample **waves;
} SoundBank;

typedef u32 (*SampleResolver)(u32 address, u32 size);
extern SoundBank *gPrimarySoundBank;
extern SoundBank *gSecondarySoundBank;
extern SequenceTable *gSequenceTable;
extern SequenceTable *gAlternateSequenceTable;
extern void *gSequenceCallback;
extern void *gAudioWorkerHooks;
extern void *gAudioWorkerScheduler;
void init_sound_bank(SoundBank *bank, void *samples);
void relocate_sample_bank(SoundBank *bank, void *samples);
void relocate_sequence_table(SequenceTable *table);
void set_table_data(SequenceTable *table, u8 *data);
u32 resolve_sample_address(u32 address, u32 size);

SampleResolver audio_callback_address(void);
void relocate_pointer_array(u32 *words, u32 base, s32 count);

#endif
