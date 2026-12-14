#include "common.h"
#include "sdk/mixer.h"

void configure_voice_decoder(PhysicalVoice *voice, s32 command, void *parameter)
{
    VoiceDecoder *decoder = &voice->decoder;

    switch (command) {
    case SET_WAVE:
        decoder->wave = parameter;
        decoder->address = decoder->wave->address;
        decoder->sample = 0;
        switch (decoder->wave->type) {
        case 0:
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
    case RESET_VOICE:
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
}
