#include "common.h"
#include "sdk/audio.h"

u32 change_interrupt_mask(u32 mask);

void attach_mixer_player(AudioPlayer *player)
{
    u32 saved = change_interrupt_mask(1);

    player->time = AUDIO_MIXER->time;
    player->link.next = (AudioLink *)AUDIO_MIXER->players;
    AUDIO_MIXER->players = player;
    change_interrupt_mask(saved);
}
