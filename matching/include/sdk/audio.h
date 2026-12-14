#ifndef CAPER64_SDK_AUDIO_H
#define CAPER64_SDK_AUDIO_H

typedef struct AudioLink AudioLink;
struct AudioLink {
    AudioLink *next;
    AudioLink *prev;
};

typedef struct {
    u8 *base;
    u8 *next;
    s32 size;
    s32 count;
} AudioHeap;

typedef struct {
    s32 virtualVoices;
    s32 voices;
    s32 updates;
    s32 auxBuses;
    void *dma;
    AudioHeap *heap;
    s32 sampleRate;
    u8 effect;
    void *parameters;
} AudioConfig;

typedef struct AudioPlayer AudioPlayer;
struct AudioPlayer {
    AudioLink link;
    s32 (*handler)(AudioPlayer *);
    void *state;
    s32 time;
};

typedef struct AudioUpdate AudioUpdate;
struct AudioUpdate {
    AudioUpdate *next;
    s32 time;
    s16 type;
    s16 unityPitch;
    union {
        s32 number;
        f32 ratio;
        void *wave;
    } value;
    s32 duration;
    s32 extra[2];
};

typedef struct {
    u32 op;
    u32 argument;
} AudioCommand;

typedef struct AudioFilter AudioFilter;
typedef AudioCommand *AudioPull(AudioFilter *, s16 *, s32, s32, AudioCommand *);
typedef s32 AudioSet(AudioFilter *, s32, void *);
struct AudioFilter {
    AudioFilter *source;
    AudioPull *pull;
    AudioSet *set;
    s16 input;
    s16 output;
    s32 type;
};

typedef struct {
    AudioFilter base;
    s32 count;
    s32 capacity;
    AudioFilter **sources;
} AudioBus;

typedef struct {
    AudioFilter base;
    void *destination;
    s32 first;
} OutputFilter;

typedef struct {
    AudioBus bus;
    u8 effect[44];
} AudioAuxBus;

typedef struct {
    AudioPlayer *players;
    AudioLink available;
    AudioLink used;
    AudioLink retired;
    s32 nextTime;
    s32 time;
    void *dma;
    AudioHeap *heap;
    AudioUpdate *updates;
    AudioBus *main;
    AudioAuxBus *aux;
    OutputFilter *output;
    s32 voices;
    s32 channels;
    s32 sampleRate;
    s32 blockSize;
} AudioSynth;

typedef struct {
    AudioPlayer *players;
    AudioLink available;
    AudioLink used;
    AudioLink retired;
    s32 nextTime;
    s32 time;
    void *dma;
    AudioHeap *heap;
    AudioUpdate *updates;
    struct MixerMain *main;
    struct MixerAux *aux;
    s32 voices;
    s32 channels;
    s32 sampleRate;
    s32 blockSize;
    void *destination;
    s32 first;
} AudioMixer;

extern AudioMixer *D_80090660;
extern AudioMixer *D_80090664;
extern AudioSynth *D_80090980;

#define AUDIO_MIXER D_80090664
#define AUDIO_SYNTH D_80090980

void insert_audio_link(AudioLink *node, AudioLink *after);
void remove_audio_link(AudioLink *node);
void *allocate_audio_block(const char *file, s32 line, AudioHeap *heap, s32 count, s32 size);
void clear_mixer_players(void);
void create_mixer_driver(AudioConfig *config);
void audio_synth_initialize(AudioSynth *synth, AudioConfig *config);
void clear_audio_players(AudioSynth *synth);
void recycle_voices(AudioSynth *synth);
s32 next_player_time(AudioSynth *synth, AudioPlayer **player);
s32 duration_in_samples(AudioSynth *synth, s32 micros);
s32 mixer_samples(s32 micros);
s32 aligned_mixer_samples(s32 micros);

#endif
