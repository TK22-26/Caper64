#ifndef CAPER_SEQUENCE_WORKER_H
#define CAPER_SEQUENCE_WORKER_H

#include "sequence/mixer.h"
#include "sequence/bank.h"

typedef struct {
    AudioCommand *commands;
    u32 bytes;
    void *code;
    void *codeData;
} AudioJob;

typedef struct {
    s16 *samples;
    u32 count;
} AudioFrame;

typedef struct {
    u32 flags;
    s32 voices;
    void *worker;
    s32 priority;
    u8 *heap;
    s32 heapSize;
    SoundBank *bank;
    void *samples;
    SequenceTable *effects;
    s32 commandCount;
    s32 updates;
    s32 sampleRate;
    s32 maxCommands;
    s32 frames;
    s32 pageCount, pageSize;
    PiHandle *cartridge;
} WorkerConfig;

enum { FRAME_SAMPLES = 184, AUDIO_BUFFERS = 3, AUDIO_STACK = 0x2000 };

typedef struct {
    void (*setup)(void *hooks);
    void (*wait)(void);
    void (*submit)(AudioJob *job);
} AudioHooks;

/* Both revisions point this callback table at the game's scheduler bridge. */
extern AudioHooks D_80084980;
void register_audio_queues(void *hooks);
void wait_audio_retraces(void);
void submit_audio_task(AudioJob *job);
void set_audio_config(void *callbacks);
s32 music_initialize(WorkerConfig *config);

extern u8 D_80080040[], D_80080110[];
extern u8 D_800839F0[], D_80092A30[];
extern AudioFrame *D_800903A0;
extern void *D_8009039C;
extern u32 D_800B08E0, D_800B08E4, D_800B08E8, D_800B08EC;
extern s32 D_800903B0;
extern AudioMixer D_800C0270;
extern AudioFrame *D_800B08C4;
extern AudioCommand *D_800B08C8;
extern u8 *D_800B08C0;
extern Thread D_800B0710;

AudioHeap *mixer_heap(void);
void initialize_effect_engine(AudioMixer *mixer, AudioConfig *config);
void *initialize_sample_cache(s32 count, s32 bytes);
s32 configure_ai_frequency(u32 frequency);
u32 ai_status(void);
u32 ai_buffer_length(void);
s32 queue_ai_buffer(u8 *buffer, u32 size);
AudioCommand *build_mixer_frame(AudioCommand *commands, s32 *count, u32 address, s32 samples);
u32 configure_audio_frames(u32 frames, u32 frequency, u32 rate, u32 percent);
u32 choose_audio_frame(u32 queued);
void audio_worker_loop(void *argument);
void age_sample_cache(void);
void subscribe_audio_worker(void);
void wait_for_audio_frame(void);
void run_audio_task(AudioJob *job);

#endif
