#include "common.h"
#include "sequence/track.h"
#include "sequence/commands.h"
#include "sequence/worker.h"

extern AudioPlayer D_800B0650;

void reset_mixer_heap(u8 *buffer, s32 bytes);
void set_audio_worker(void *worker);
void create_audio_queue(s32 capacity);
void create_audio_worker(WorkerConfig *config, u32 rate, u8 effect);
void music_set_master_volume(u32 channels, s32 volume);
s32 music_tick(AudioPlayer *player);
void attach_mixer_player(AudioPlayer *player);
s32 allocate_mixer_voice(MixerVoice *voice, VoiceConfig *config);
s32 mixer_heap_usage(void);

s32 music_initialize(WorkerConfig *config)
{
    VoiceConfig voice;
    s32 i;

    D_800B5948 = config->cartridge;
    D_800BBB1C = config->flags;
    D_800B0664 = config->voices + 4;
    if (VIDEO_STANDARD == VIDEO_PAL) {
        D_800B0674 = 50;
    } else {
        D_800B0674 = 60;
    }
    D_800B0678 = 1000000 / D_800B0674;
    reset_mixer_heap(config->heap, config->heapSize);
    set_audio_worker(config->worker);

    D_800B0668 = allocate_mixer_bytes((D_800B0664 - 4) * sizeof(SequenceVoice));
    D_800B066C = allocate_mixer_bytes(D_800B0664 * sizeof(MusicTrack));
    D_800B0670 = &D_800B066C[4];
    create_audio_queue(config->commandCount);
    D_800B0688 = NULL;
    D_800B068C = NULL;
    if (config->bank && config->samples) {
        init_sound_bank(config->bank, config->samples);
    }
    D_800B069C = NULL;
    D_800B0698 = NULL;
    if (config->effects) {
        relocate_sequence_table(config->effects);
    }
    D_800B06A0 = NULL;
    D_800B0694 = 2;
    create_audio_worker(config, D_800B0674, 2);
    music_set_master_volume(3, 0x7FFF);

    D_800B0680 = 1;
    D_800B0684 = 0x12345678;
    D_800B0650.link.next = NULL;
    D_800B0650.handler = music_tick;
    D_800B0650.link.prev = &D_800B0650.link;
    attach_mixer_player(&D_800B0650);

    /* The first four slots carry control tracks, with no physical sound. */
    for (i = 0; i < D_800B0664; i++) {
        D_800B066C[i].active = 0;
        reset_track_state(&D_800B066C[i]);
        voice.unityPitch = 0;
        voice.priority = config->priority;
        voice.bus = 0;
        if (i >= 4) {
            allocate_mixer_voice(&D_800B0668[i - 4], &voice);
        }
    }
    /* The caller treats nonzero heap use as successful initialization. */
    return mixer_heap_usage();
}
