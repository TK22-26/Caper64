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
extern AudioHooks gGameAudioHooks, gDefaultAudioHooks;
void register_audio_queues(void *hooks);
void wait_audio_retraces(void);
void submit_audio_task(AudioJob *job);
void set_audio_config(AudioHooks *callbacks);
s32 music_initialize(WorkerConfig *config);

extern u8 gRspBootCode[], gRspBootCodeEnd[];
extern u8 gAudioMicrocode[], gAudioMicrocodeData[];
extern AudioFrame *gPendingAudioFrame;
extern AudioHooks *gAudioWorkerHooks;
extern u32 gAudioFrameSamples, gShortAudioFrameSamples, gLongAudioFrameSamples, gAudioReserveSamples;
extern s32 gFrameAdjustmentArmed;
extern AudioMixer gAudioWorkerMixer;
extern AudioFrame *gAudioFrames;
extern AudioCommand *gAudioCommandBuffer;
extern u8 *gAudioWorkerStack;
extern Thread gAudioWorkerThread;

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
void subscribe_audio_worker(void *hooks);
void wait_for_audio_frame(void);
void run_audio_task(AudioJob *job);

void create_audio_worker(WorkerConfig *config, u32 rate, u8 effect);
void set_audio_worker(void *worker);
void create_audio_queue(s32 capacity);

#endif
