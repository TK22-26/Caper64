#include "common.h"
#include "sdk/filters.h"

void audio_synth_initialize(AudioSynth *synth, AudioConfig *config)
{
    AudioHeap *heap = config->heap;
    OutputFilter *output;
    AudioFilter **inputs;
    AudioVoice *voices;
    AudioUpdate *updates;
    s32 i;

    synth->players = NULL;
    synth->voices = config->voices;
    synth->time = 0;
    synth->nextTime = 0;
    synth->sampleRate = config->sampleRate;
    synth->blockSize = 160;
    synth->dma = config->dma;

    output = allocate_audio_block(NULL, 0, heap, 1, sizeof(OutputFilter));
    create_output_filter(output);
    synth->output = output;

    synth->aux = allocate_audio_block(NULL, 0, heap, 1, sizeof(AudioAuxBus));
    synth->channels = 1;
    inputs = allocate_audio_block(NULL, 0, heap, config->voices, sizeof(*inputs));
    create_aux_filter(&synth->aux->bus, inputs, config->voices);

    synth->main = allocate_audio_block(NULL, 0, heap, 1, sizeof(AudioBus));
    inputs = allocate_audio_block(NULL, 0, heap, config->voices, sizeof(*inputs));
    create_main_filter(synth->main, inputs, config->voices);
    if (config->effect != 0) {
        create_effect_filter(synth, 0, config, heap);
    } else {
        connect_main_source(&synth->main->base, 2, synth->aux);
    }

    synth->available.next = NULL;
    synth->available.prev = NULL;
    synth->retired.next = NULL;
    synth->retired.prev = NULL;
    synth->used.next = NULL;
    synth->used.prev = NULL;

    voices = allocate_audio_block(NULL, 0, heap, config->voices, sizeof(AudioVoice));
    for (i = 0; i < config->voices; i++) {
        AudioVoice *voice = &voices[i];

        insert_audio_link(&voice->link, &synth->available);
        voice->voice = NULL;
        create_decoder_filter(&voice->decoder, synth->dma, heap);
        configure_sample_decoder(&voice->decoder.base, 1, NULL);
        create_resample_filter(&voice->resampler, heap);
        audio_resampler_set(&voice->resampler.base, 1, &voice->decoder);
        create_envelope_filter(&voice->envelope, heap);
        configure_legacy_envelope(&voice->envelope.base, 1, &voice->resampler);
        connect_aux_source(&synth->aux->bus.base, 2, &voice->envelope);
        voice->source = &voice->envelope.base;
    }
    set_filter_parameter(&output->base, 1, synth->main);

    updates = allocate_audio_block(NULL, 0, heap, config->updates, sizeof(AudioUpdate));
    synth->updates = NULL;
    for (i = 0; i < config->updates; i++) {
        updates[i].next = synth->updates;
        synth->updates = &updates[i];
    }
    synth->heap = heap;
}
