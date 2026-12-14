#include "common.h"
#include "sdk/audio.h"
#include "sdk/interrupts.h"
#include "sdk/mixer.h"

void attach_mixer_player(AudioPlayer *player)
{
    u32 saved = change_interrupt_mask(1);

    player->time = gAudioMixer->time;
    player->link.next = (AudioLink *)gAudioMixer->players;
    gAudioMixer->players = player;
    change_interrupt_mask(saved);
}
