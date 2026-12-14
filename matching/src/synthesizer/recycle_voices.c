#include "common.h"
#include "sdk/audio.h"

void recycle_voices(AudioSynth *synth)
{
    AudioLink *voice;

    while ((voice = synth->retired.next) != NULL) {
        remove_audio_link(voice);
        insert_audio_link(voice, &synth->available);
    }
}
