#include "common.h"
#include "sequence/track.h"
#include "sequence/commands.h"
#include "sequence/worker.h"
#include "sequence/playback.h"

extern AudioPlayer gMusicPlayer;

s32 music_initialize(WorkerConfig *config)
{
    VoiceConfig voice;
    s32 i;

    gAlternateSampleHandle = config->cartridge;
    gAudioWorkerFlags = config->flags;
    gTrackCapacity = config->voices + 4;
    if (gVideoStandard == VIDEO_PAL) {
        gMusicTicksPerSecond = 50;
    } else {
        gMusicTicksPerSecond = 60;
    }
    gMusicTickMicroseconds = 1000000 / gMusicTicksPerSecond;
    reset_mixer_heap(config->heap, config->heapSize);
    set_audio_worker(config->worker);

    gSequenceVoices = allocate_mixer_bytes((gTrackCapacity - 4) * sizeof(SequenceVoice));
    gMusicTracks = allocate_mixer_bytes(gTrackCapacity * sizeof(MusicTrack));
    gFirstVoiceTrack = &gMusicTracks[4];
    create_audio_queue(config->commandCount);
    gPrimarySoundBank = NULL;
    gSecondarySoundBank = NULL;
    if (config->bank && config->samples) {
        init_sound_bank(config->bank, config->samples);
    }
    gAlternateSequenceTable = NULL;
    gSequenceTable = NULL;
    if (config->effects) {
        relocate_sequence_table(config->effects);
    }
    gSequenceCallback = NULL;
    gRequestedEffectPreset = 2;
    create_audio_worker(config, gMusicTicksPerSecond, 2);
    music_set_master_volume(3, 0x7FFF);

    gNextAudioHandle = 1;
    gTrackRandomState = 0x12345678;
    gMusicPlayer.link.next = NULL;
    gMusicPlayer.handler = music_tick;
    gMusicPlayer.link.prev = &gMusicPlayer.link;
    attach_mixer_player(&gMusicPlayer);

    /* The first four slots carry control tracks, with no physical sound. */
    for (i = 0; i < gTrackCapacity; i++) {
        gMusicTracks[i].active = 0;
        reset_track_state(&gMusicTracks[i]);
        voice.unityPitch = 0;
        voice.priority = config->priority;
        voice.bus = 0;
        if (i >= 4) {
            allocate_mixer_voice(&gSequenceVoices[i - 4], &voice);
        }
    }
    /* The caller treats nonzero heap use as successful initialization. */
    return mixer_heap_usage();
}
