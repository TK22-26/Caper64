#include "common.h"
#include "sdk/audio.h"

s32 next_player_time(AudioSynth *synth, AudioPlayer **player)
{
    AudioPlayer *current;
    s32 delta = 0x7FFFFFFF;

    *player = NULL;
    for (current = synth->players; current != NULL; current = (AudioPlayer *)current->link.next) {
        if (current->time - synth->time < delta) {
            *player = current;
            delta = current->time - synth->time;
        }
    }
    return (*player)->time;
}
