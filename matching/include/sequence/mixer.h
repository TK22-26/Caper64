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

extern SamplePage *D_800B06C0;
extern SamplePage *D_800B06C4;
extern SamplePage *D_800B06C8;
extern DeviceMessage *D_800B06CC;
extern void **D_800B06D0;
extern u32 D_800B06D4;
extern s32 D_800B06D8;
extern PiHandle *D_800B06F8;
extern PiHandle *D_800B5948;
extern u32 D_800BBB1C;
extern MessageQueue D_800B06E0;

typedef struct {
    SchedulerClient client;
    MessageQueue frames;
    void *frameSlots[4];
    MessageQueue replies;
    void *replySlots[4];
} WorkerQueues;

extern AudioHeap D_800B08D0;
extern AudioMixer *D_800C0BA8;
extern u8 D_800901E8[];
extern DelayPreset *D_80090374[];
extern s32 D_80090370;
extern WorkerQueues *D_800B0704;
extern void *D_800B0700;

void initialize_audio_heap(AudioHeap *heap, u8 *base, s32 size);
void *allocate_mixer_bytes(s32 bytes);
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
u32 guest_physical_address(void *address);

#endif
