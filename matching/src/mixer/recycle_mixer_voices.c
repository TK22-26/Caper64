#include "common.h"
#include "sdk/audio.h"

void recycle_mixer_voices(void)
{
    AudioLink *voice;

    while ((voice = gAudioMixer->retired.next) != NULL) {
        remove_audio_link(voice);
        insert_audio_link(voice, &gAudioMixer->available);
    }
}
