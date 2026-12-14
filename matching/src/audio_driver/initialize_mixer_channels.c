#include "common.h"
#include "sequence/mixer.h"

DelayEffect *allocate_bus_delay(s16 index, AudioConfig *config, AudioHeap *heap);

void initialize_mixer_channels(AudioConfig *config)
{
    AudioHeap *heap = config->heap;
    PhysicalVoice *voices;
    AudioUpdate *updates;
    s32 i;

    AUDIO_MIXER->players = NULL;
    AUDIO_MIXER->voices = config->voices;
    AUDIO_MIXER->time = 0;
    AUDIO_MIXER->nextTime = 0;
    AUDIO_MIXER->sampleRate = config->sampleRate;
    AUDIO_MIXER->blockSize = MIXER_BLOCK;
    AUDIO_MIXER->dma = config->dma;
    AUDIO_MIXER->first = 1;
    AUDIO_MIXER->destination = NULL;

    AUDIO_MIXER->aux = allocate_audio_block(NULL, 0, heap, 1, sizeof(struct MixerAux));
    AUDIO_MIXER->aux->count = 0;
    AUDIO_MIXER->aux->capacity = config->voices;
    AUDIO_MIXER->aux->sources = allocate_audio_block(NULL, 0, heap, config->voices,
                                                     sizeof(PhysicalVoice *));
    AUDIO_MIXER->main = allocate_audio_block(NULL, 0, heap, 1, sizeof(struct MixerMain));
    if (config->effect != 0) {
        AUDIO_MIXER->aux->effect = allocate_bus_delay(0, config, heap);
        AUDIO_MIXER->main->pull = mix_delay_sections;
    } else {
        AUDIO_MIXER->main->pull = pull_aux_bus;
    }

    AUDIO_MIXER->available.next = NULL;
    AUDIO_MIXER->available.prev = NULL;
    AUDIO_MIXER->retired.next = NULL;
    AUDIO_MIXER->retired.prev = NULL;
    AUDIO_MIXER->used.next = NULL;
    AUDIO_MIXER->used.prev = NULL;

    voices = allocate_audio_block(NULL, 0, heap, config->voices, sizeof(PhysicalVoice));
    for (i = 0; i < config->voices; i++) {
        PhysicalVoice *voice = &voices[i];

        insert_audio_link(&voice->link, &AUDIO_MIXER->available);
        voice->voice = NULL;
        initialize_physical_voice(voice, AUDIO_MIXER->dma, heap);
        AUDIO_MIXER->aux->sources[AUDIO_MIXER->aux->count++] = voice;
    }

    updates = allocate_audio_block(NULL, 0, heap, config->updates, sizeof(AudioUpdate));
    AUDIO_MIXER->updates = NULL;
    for (i = 0; i < config->updates; i++) {
        updates[i].next = AUDIO_MIXER->updates;
        AUDIO_MIXER->updates = &updates[i];
    }
    AUDIO_MIXER->heap = heap;
}
