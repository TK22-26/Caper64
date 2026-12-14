#include "common.h"
#include "sdk/filters.h"

s32 configure_sample_decoder(AudioFilter *filter, s32 command, void *parameter)
{
    AudioDecoder *decoder = (AudioDecoder *)filter;

    switch (command) {
    case 5:
        decoder->wave = parameter;
        decoder->address = decoder->wave->address;
        decoder->sample = 0;
        switch (decoder->wave->type) {
        case 0:
            filter->pull = pull_legacy_adpcm_samples;
            decoder->wave->length = decoder->wave->length / 9 * 9;
            decoder->bookSize = decoder->wave->book->order * 2 *
                decoder->wave->book->predictors * 8;
            if (decoder->wave->loop != NULL) {
                decoder->loopStart = decoder->wave->loop->start;
                decoder->loopEnd = decoder->wave->loop->end;
                decoder->loopCount = decoder->wave->loop->count;
                copy_audio_bytes((u8 *)decoder->wave->loop->state, decoder->loopState, 32);
            } else {
                decoder->loopCount = 0;
                decoder->loopEnd = 0;
                decoder->loopStart = 0;
            }
            break;
        case 1:
            filter->pull = pull_legacy_pcm_samples;
            if (decoder->wave->loop != NULL) {
                decoder->loopStart = decoder->wave->loop->start;
                decoder->loopEnd = decoder->wave->loop->end;
                decoder->loopCount = decoder->wave->loop->count;
            } else {
                decoder->loopCount = 0;
                decoder->loopEnd = 0;
                decoder->loopStart = 0;
            }
            break;
        }
        break;
    case 4:
        decoder->lastSample = 0;
        decoder->first = 1;
        decoder->sample = 0;
        if (decoder->wave != NULL) {
            decoder->address = decoder->wave->address;
            switch (decoder->wave->type) {
            case 0:
                if (decoder->wave->loop != NULL) {
                    decoder->loopCount = decoder->wave->loop->count;
                }
                break;
            case 1:
                if (decoder->wave->loop != NULL) {
                    decoder->loopCount = decoder->wave->loop->count;
                }
                break;
            }
        }
        break;
    }
    /* The common filter signature returns s32. Both retail builds leave v0
     * unspecified here. Synth setup and resampler forwarding ignore it. */
}
