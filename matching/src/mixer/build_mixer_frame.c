#include "common.h"
#include "sdk/mixer.h"

AudioCommand *build_mixer_frame(AudioCommand *commands, s32 *count, u32 address, s32 samples)
{
    AudioCommand *cursor = commands;
    s16 *output = (s16 *)address;
    AudioPlayer *player;
    s32 block;

    if (!gAudioMixer->players) {
        *count = 0;
        return commands;
    }

    player = gAudioMixer->players;
    while (player->time - gAudioMixer->time < samples) {
        gAudioMixer->nextTime = player->time & ~15;
        player->time += mixer_samples(player->handler(player));
    }

    gAudioMixer->nextTime &= ~15;
    while (samples > 0) {
        block = gAudioMixer->blockSize;
        if (samples < block) {
            block = samples;
        }
        gAudioMixer->destination = output;
        cursor = write_audio_buffer(gAudioMixer->time, cursor);
        samples -= block;
        output += 2 * block;
        gAudioMixer->time += block;
    }
    *count = cursor - commands;
    recycle_mixer_voices();
    return cursor;
}
