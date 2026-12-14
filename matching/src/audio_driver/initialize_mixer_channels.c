#include "common.h"
#include "sequence/mixer.h"

void initialize_mixer_channels(AudioConfig *config)
{
    AudioHeap *heap = config->heap;
    PhysicalVoice *voices;
    AudioUpdate *updates;
    s32 i;

    gAudioMixer->players = NULL;
    gAudioMixer->voices = config->voices;
    gAudioMixer->time = 0;
    gAudioMixer->nextTime = 0;
    gAudioMixer->sampleRate = config->sampleRate;
    gAudioMixer->blockSize = MIXER_BLOCK;
    gAudioMixer->dma = config->dma;
    gAudioMixer->first = 1;
    gAudioMixer->destination = NULL;

    gAudioMixer->aux = allocate_audio_block(NULL, 0, heap, 1, sizeof(struct MixerAux));
    gAudioMixer->aux->count = 0;
    gAudioMixer->aux->capacity = config->voices;
    gAudioMixer->aux->sources = allocate_audio_block(NULL, 0, heap, config->voices,
                                                     sizeof(PhysicalVoice *));
    gAudioMixer->main = allocate_audio_block(NULL, 0, heap, 1, sizeof(struct MixerMain));
    if (config->effect != 0) {
        gAudioMixer->aux->effect = allocate_bus_delay(0, config, heap);
        gAudioMixer->main->pull = mix_delay_sections;
    } else {
        gAudioMixer->main->pull = pull_aux_bus;
    }

    gAudioMixer->available.next = NULL;
    gAudioMixer->available.prev = NULL;
    gAudioMixer->retired.next = NULL;
    gAudioMixer->retired.prev = NULL;
    gAudioMixer->used.next = NULL;
    gAudioMixer->used.prev = NULL;

    voices = allocate_audio_block(NULL, 0, heap, config->voices, sizeof(PhysicalVoice));
    for (i = 0; i < config->voices; i++) {
        PhysicalVoice *voice = &voices[i];

        insert_audio_link(&voice->link, &gAudioMixer->available);
        voice->voice = NULL;
        initialize_physical_voice(voice, gAudioMixer->dma, heap);
        gAudioMixer->aux->sources[gAudioMixer->aux->count++] = voice;
    }

    updates = allocate_audio_block(NULL, 0, heap, config->updates, sizeof(AudioUpdate));
    gAudioMixer->updates = NULL;
    for (i = 0; i < config->updates; i++) {
        updates[i].next = gAudioMixer->updates;
        gAudioMixer->updates = &updates[i];
    }
    gAudioMixer->heap = heap;
}
