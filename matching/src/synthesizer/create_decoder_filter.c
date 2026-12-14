#include "common.h"
#include "sdk/filters.h"

void create_decoder_filter(AudioDecoder *decoder, DmaFactory *newDma, AudioHeap *heap)
{
    initialize_signal_filter(&decoder->base, pull_legacy_adpcm_samples, configure_sample_decoder, 0);
    decoder->state = allocate_audio_block(NULL, 0, heap, 1, 32);
    decoder->loopState = allocate_audio_block(NULL, 0, heap, 1, 32);
    decoder->dma = newDma(&decoder->dmaState);
    decoder->lastSample = 0;
    decoder->first = 1;
    decoder->address = 0;
}
