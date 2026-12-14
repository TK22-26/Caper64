#include "common.h"
#include "sdk/filters.h"

AudioCommand *audio_synth_frame(AudioCommand *start, s32 *length, s16 *samples, s32 count)
{
    AudioSynth *synth = AUDIO_SYNTH;
    AudioCommand *commands = start;
    s16 *destination = samples;
    AudioPlayer *player;
    s16 offset = 0;

    if (!synth->players) {
        *length = 0;
        return commands;
    }

    synth->nextTime = next_player_time(synth, &player);
    while (synth->nextTime - synth->time < count) {
        s32 micros;
        synth->nextTime &= ~15;
        micros = player->handler(player);
        player->time += duration_in_samples(synth, micros);
        synth->nextTime = next_player_time(synth, &player);
    }
    synth->nextTime &= ~15;

    while (count > 0) {
        AudioFilter *output;
        s32 size = synth->blockSize;
        if (count < size) {
            size = count;
        }
        commands->op = 0x07000000;
        commands->argument = 0;
        output = &synth->output->base;
        output->set(output, 6, destination);
        commands = output->pull(output, &offset, size, synth->time, commands + 1);
        synth->time += size;
        destination += size * 2;
        count -= size;
    }

    *length = commands - start;
    recycle_voices(synth);
    return commands;
}
