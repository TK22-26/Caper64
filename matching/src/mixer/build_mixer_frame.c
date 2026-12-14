#include "common.h"
#include "sdk/mixer.h"

AudioCommand *build_mixer_frame(AudioCommand *commands, s32 *count, u32 address, s32 samples)
{
    AudioCommand *cursor = commands;
    s16 *output = (s16 *)address;
    AudioPlayer *player;
    s32 block;

    if (!AUDIO_MIXER->players) {
        *count = 0;
        return commands;
    }

    player = AUDIO_MIXER->players;
    while (player->time - AUDIO_MIXER->time < samples) {
        AUDIO_MIXER->nextTime = player->time & ~15;
        player->time += mixer_samples(player->handler(player));
    }

    AUDIO_MIXER->nextTime &= ~15;
    while (samples > 0) {
        block = AUDIO_MIXER->blockSize;
        if (samples < block) {
            block = samples;
        }
        AUDIO_MIXER->destination = output;
        cursor = write_audio_buffer(AUDIO_MIXER->time, cursor);
        samples -= block;
        output += 2 * block;
        AUDIO_MIXER->time += block;
    }
    *count = cursor - commands;
    recycle_mixer_voices();
    return cursor;
}
