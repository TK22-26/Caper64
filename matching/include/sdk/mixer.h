#ifndef CAPER64_SDK_MIXER_H
#define CAPER64_SDK_MIXER_H

#include "sdk/filters.h"

typedef struct MixerVoice MixerVoice;
typedef struct PhysicalVoice PhysicalVoice;
typedef struct DelayEffect DelayEffect;

typedef struct {
    s16 priority;
    s16 bus;
    u8 unityPitch;
} VoiceConfig;

struct MixerVoice {
    AudioLink link;
    PhysicalVoice *physical;
    void *wave;
    void *client;
    s16 state;
    s16 priority;
    s16 bus;
    s16 unityPitch;
};

typedef struct {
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
} VoiceDecoder;

typedef struct {
    void *state;
    f32 ratio;
    s32 unityPitch;
    f32 phase;
    s32 first;
} VoiceResampler;

typedef struct {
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
    s32 motion;
} VoiceEnvelope;

/* The microcode mixer keeps these three stages inline. The older signal
 * filters have independent headers and a different layout. */
struct PhysicalVoice {
    AudioLink link;
    MixerVoice *voice;
    VoiceDecoder decoder;
    VoiceResampler resampler;
    VoiceEnvelope envelope;
    s32 offset;
};

typedef char PhysicalVoiceSizeCheck[sizeof(PhysicalVoice) == 0x8C ? 1 : -1];

typedef AudioCommand *MixerPull(s32 time, AudioCommand *commands);

struct MixerMain {
    void *source;
    MixerPull *pull;
    void *set;
    s16 input;
    s16 output;
    s32 type;
};

struct MixerAux {
    struct MixerMain base;
    s32 count;
    s32 capacity;
    PhysicalVoice **sources;
    DelayEffect *effect;
    DelayEffect *effects[8];
};

enum {
    SET_UPDATE = 3,
    RESET_VOICE = 4,
    SET_WAVE = 5,
    SET_PITCH = 7,
    PLAY_VOICE = 9,
    SET_VOLUME = 11,
    SET_PAN = 12,
    START_VOICE = 14,
    STOP_VOICE = 15,
    SET_EFFECT_MIX = 16,
    MIXER_BLOCK = 184
};

s32 select_mixer_voice(PhysicalVoice **result, s16 priority);
void initialize_physical_voice(PhysicalVoice *voice, DmaFactory *factory, AudioHeap *heap);
s32 control_physical_voice(PhysicalVoice *voice, s32 command, void *parameter);
void configure_voice_decoder(PhysicalVoice *voice, s32 command, void *parameter);
AudioCommand *render_voice_updates(PhysicalVoice *voice, s32 offset, AudioCommand *commands);
AudioCommand *mix_voice_envelope(PhysicalVoice *voice, s16 *out, s16 *aux, s32 count,
                                 AudioCommand *commands);
AudioCommand *resample_voice_block(PhysicalVoice *voice, s16 *out, AudioCommand *commands);
AudioCommand *pull_adpcm_samples(PhysicalVoice *voice, s16 *out, s32 count, AudioCommand *commands);
AudioCommand *emit_adpcm_commands(AudioCommand *commands, PhysicalVoice *voice, s32 samples,
                                   s32 bytes, s16 output, s32 input, s32 flags);
s16 compute_gain_step(f64 start, f64 target, s32 samples, u16 *fraction);
AudioUpdate *reserve_mixer_update(void);
void recycle_mixer_voices(void);
void create_delay_effect(DelayEffect **effect, AudioConfig *config, AudioHeap *heap);
DelayEffect *create_bus_effect(s16 bus, AudioConfig *config, AudioHeap *heap);
MixerPull pull_aux_bus;
MixerPull mix_delay_sections;
MixerPull mix_output_channels;
MixerPull write_audio_buffer;

DelayEffect *allocate_bus_delay(s16 index, AudioConfig *config, AudioHeap *heap);
s32 allocate_mixer_voice(MixerVoice *voice, VoiceConfig *config);
void return_mixer_update(AudioUpdate *update);
void retire_mixer_voice(AudioLink *voice);
s16 step_voice_gain(s32 gain, s32 samples, s16 whole, u16 fraction);
void attach_mixer_player(AudioPlayer *player);

extern s16 gMixerGainTable[];

#endif
