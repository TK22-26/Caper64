#include "common.h"
#include "sdk/mixer.h"

void initialize_physical_voice(PhysicalVoice *voice, DmaFactory *factory, AudioHeap *heap)
{
    voice->decoder.state = allocate_audio_block(NULL, 0, heap, 1, 32);
    voice->decoder.loopState = allocate_audio_block(NULL, 0, heap, 1, 32);
    voice->decoder.dma = factory(&voice->decoder.dmaState);
    voice->decoder.lastSample = 0;
    voice->decoder.first = 1;
    voice->decoder.address = 0;

    voice->resampler.state = allocate_audio_block(NULL, 0, heap, 1, 32);
    voice->resampler.phase = 0;
    voice->resampler.first = 1;
    voice->resampler.unityPitch = 0;
    voice->resampler.ratio = 1.0f;

    voice->envelope.state = allocate_audio_block(NULL, 0, heap, 1, 80);
    voice->envelope.first = 1;
    voice->envelope.motion = 0;
    voice->envelope.volume = 1;
    voice->envelope.leftTarget = 1;
    voice->envelope.rightTarget = 1;
    voice->envelope.left = 1;
    voice->envelope.right = 1;
    voice->envelope.dry = 0;
    voice->envelope.wet = 0;
    voice->envelope.leftStep = 1;
    voice->envelope.leftFraction = 0;
    /* The cartridge initializes the left step twice and leaves the right
     * step to the first envelope calculation. */
    voice->envelope.leftStep = 1;
    voice->envelope.leftFraction = 0;
    voice->envelope.elapsed = 0;
    voice->envelope.duration = 0;
    voice->envelope.pan = 0;
    voice->envelope.head = NULL;
    voice->envelope.tail = NULL;
}
