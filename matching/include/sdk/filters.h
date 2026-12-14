#ifndef CAPER64_SDK_FILTERS_H
#define CAPER64_SDK_FILTERS_H

#include "sdk/audio.h"

typedef struct {
    u32 start;
    u32 end;
    s32 count;
    s16 state[16];
} WaveLoop;

typedef struct {
    s32 order;
    s32 predictors;
    s16 coefficients[1];
} WaveBook;

typedef struct {
    u32 address;
    s32 length;
    u8 type;
    u8 flags;
    WaveLoop *loop;
    WaveBook *book;
} WaveTable;

typedef u32 SampleDma(u32 address, s32 size, void *state);

typedef struct {
    AudioFilter base;
    void *state;
    void *loopState;
    u32 loopStart;
    u32 loopEnd;
    u32 loopCount;
    WaveTable *wave;
    u32 bookSize;
    SampleDma *dma;
    void *dmaState;
    u32 sample;
    s32 lastSample;
    s32 first;
    u32 address;
} AudioDecoder;

typedef struct {
    AudioFilter base;
    void *state;
    union {
        f32 ratio;
        void *parameter;
    } pitch;
    s32 unityPitch;
    f32 phase;
    s32 first;
    s32 inputSamples;
    s32 outputSamples;
    s32 control;
} AudioResampler;

typedef struct {
    AudioFilter base;
    void *state;
    s16 pan;
    s16 volume;
    s16 left;
    s16 right;
    s16 dry;
    s16 wet;
    u16 leftFraction;
    s16 leftStep;
    s16 leftTarget;
    u16 rightFraction;
    s16 rightStep;
    s16 rightTarget;
    s32 elapsed;
    s32 duration;
    s32 first;
    AudioUpdate *head;
    AudioUpdate *tail;
    s32 offset;
    s32 motion;
} AudioEnvelope;

typedef struct {
    AudioLink link;
    void *voice;
    AudioFilter *source;
    AudioDecoder decoder;
    AudioResampler resampler;
    AudioEnvelope envelope;
    s32 offset;
} AudioVoice;

typedef SampleDma *DmaFactory(void **state);

void initialize_signal_filter(AudioFilter *filter, AudioPull *pull, AudioSet *set, s32 type);
void create_decoder_filter(AudioDecoder *decoder, DmaFactory *newDma, AudioHeap *heap);
void create_resample_filter(AudioResampler *resampler, AudioHeap *heap);
void create_envelope_filter(AudioEnvelope *env, AudioHeap *heap);
void create_aux_filter(AudioBus *bus, AudioFilter **sources, s32 capacity);
void create_main_filter(AudioBus *bus, AudioFilter **sources, s32 capacity);
void create_output_filter(OutputFilter *output);
AudioFilter *create_effect_filter(AudioSynth *synth, s16 index, AudioConfig *config, AudioHeap *heap);

void copy_audio_bytes(const u8 *src, u8 *dst, s32 size);
AudioCommand *decode_adpcm_block(AudioCommand *commands, AudioDecoder *decoder, s32 samples,
                                 s32 bytes, s16 output, s32 input, s32 flags);

AudioPull pull_legacy_adpcm_samples;
AudioPull pull_legacy_pcm_samples;
AudioPull audio_resampler_pull;
AudioPull pull_legacy_envelope;
AudioPull pull_audio_bus;
AudioPull audio_aux_bus_pull;
AudioPull emit_output_commands;

AudioSet configure_sample_decoder;
AudioSet audio_resampler_set;
AudioSet configure_legacy_envelope;
AudioSet connect_aux_source;
AudioSet connect_main_source;
AudioSet connect_effect_source;
AudioSet set_filter_parameter;

#endif
