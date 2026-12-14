#include "sequence/worker.h"

void create_audio_worker(WorkerConfig *config, u32 rate, u8 effect)
{
    AudioConfig mixer;
    u32 samples;
    u32 i;

    mixer.virtualVoices = mixer.voices = config->voices;
    mixer.updates = config->updates;
    mixer.dma = initialize_sample_cache(config->pageCount, config->pageSize);
    mixer.effect = effect;
    mixer.sampleRate = configure_ai_frequency(config->sampleRate);
    mixer.heap = mixer_heap();
    initialize_effect_engine(&D_800C0270, &mixer);
    samples = configure_audio_frames(config->frames, mixer.sampleRate, rate, 15);
    D_800B08C8 = allocate_mixer_bytes(config->maxCommands * sizeof(AudioCommand));
    D_800B08C4 = allocate_mixer_bytes(AUDIO_BUFFERS * sizeof(AudioFrame));
    for (i = 0; i < AUDIO_BUFFERS; i++) {
        D_800B08C4[i].samples = allocate_mixer_bytes(samples * 4);
    }

    D_800B08C0 = allocate_mixer_bytes(AUDIO_STACK);
    initialize_thread(&D_800B0710, 3, audio_worker_loop, NULL, D_800B08C0 + AUDIO_STACK,
                      config->priority);
    start_thread(&D_800B0710);
}
