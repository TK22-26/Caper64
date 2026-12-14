#ifndef CAPER_SEQUENCE_MIXER_H
#define CAPER_SEQUENCE_MIXER_H

#include "common.h"
#include "sdk/effects.h"
#include "sdk/scheduler.h"
#include "sdk/devices.h"

typedef struct {
    s32 sections;
    s32 length;
} DelayPreset;

typedef struct SamplePage {
    struct SamplePage *previous, *next;
    s32 frames;
    u32 start;
    u8 *data;
} SamplePage;

extern SamplePage *gActiveSamplePages;
extern SamplePage *gFreeSamplePages;
extern SamplePage *gSamplePagePool;
extern DeviceMessage *gSampleDmaRequests;
extern void **gSampleDmaReplies;
extern u32 gSamplePageBytes;
extern s32 gSampleDmaRequestCount;
extern PiHandle *gSampleCartridgeHandle;
extern PiHandle *gAlternateSampleHandle;
extern u32 gAudioWorkerFlags;
extern MessageQueue gSampleDmaReplyQueue;

typedef struct {
    SchedulerClient client;
    MessageQueue frames;
    void *frameSlots[4];
    MessageQueue replies;
    void *replySlots[4];
} WorkerQueues;

extern AudioHeap gMixerHeap;
extern AudioMixer *gEffectMixer;
extern u8 gInitialDelayParameters[];
extern DelayPreset *gDelayPresets[];
extern s32 gDelayPresetCount;
extern WorkerQueues *gAudioWorkerQueues;

void initialize_audio_heap(AudioHeap *heap, u8 *base, s32 size);
void fill_mixer_bytes(u8 *dest, u8 value, u32 count);
void initialize_mixer_channels(AudioConfig *config);
void bind_audio_table(AudioConfig *config);
s32 largest_audio_first_field(void);
s32 largest_audio_second_field(void);
void allocate_effect_state(DelayEffect **slot, AudioConfig *config, AudioHeap *heap);
void load_delay_preset(DelayPreset *preset);
void add_scheduler_client(Scheduler *scheduler, SchedulerClient *client, MessageQueue *queue);
MessageQueue *scheduler_command_queue(Scheduler *scheduler);
PiHandle *pi_initialize_cartridge(void);
s32 pi_submit_request(PiHandle *handle, DeviceMessage *message, s32 direction);
SamplePage *find_sample_page(u32 address, u32 size);

extern Scheduler *gAudioWorkerScheduler;

#endif
