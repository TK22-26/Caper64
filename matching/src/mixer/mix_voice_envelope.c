#include "common.h"
#include "sequence/mixer.h"

extern s16 gMixerGainTable[];

AudioCommand *mix_voice_envelope(PhysicalVoice *source, s16 *out, s16 *aux, s32 count,
                                 AudioCommand *commands)
{
    AudioCommand *cursor = commands;

    PhysicalVoice *voice = source;

    if ((voice->envelope.motion != 1) | (count == 0)) {
        return cursor;
    }
    cursor = resample_voice_block(voice, out, cursor);
    if (voice->envelope.first) {
        voice->envelope.first = 0;
        voice->envelope.leftTarget = (voice->envelope.volume * gMixerGainTable[voice->envelope.pan]) >> 15;
        voice->envelope.leftStep = compute_gain_step(
            voice->envelope.left, voice->envelope.leftTarget,
            voice->envelope.duration, &voice->envelope.leftFraction);
        voice->envelope.rightTarget = (voice->envelope.volume * gMixerGainTable[127 - voice->envelope.pan]) >> 15;
        voice->envelope.rightStep = compute_gain_step(
            voice->envelope.right, voice->envelope.rightTarget,
            voice->envelope.duration, &voice->envelope.rightFraction);

        {
            AudioCommand *channel = cursor++;
            channel->op = 0x09000000 | (u16)voice->envelope.leftTarget;
            channel->argument = ((u32)(u16)voice->envelope.leftStep << 16) | voice->envelope.leftFraction;
        }
        {
            AudioCommand *channel = cursor++;
            channel->op = 0x09060000 | (u16)voice->envelope.left;
            channel->argument = ((u32)(u16)voice->envelope.dry << 16) | (u16)voice->envelope.wet;
        }
        {
            AudioCommand *channel = cursor++;
            channel->op = 0x09040000 | (u16)voice->envelope.rightTarget;
            channel->argument = ((u32)(u16)voice->envelope.rightStep << 16) | voice->envelope.rightFraction;
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x03010000 | (u16)voice->envelope.right;
            cmd->argument = guest_physical_address(voice->envelope.state);
        }
    } else {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x03000000;
        cmd->argument = guest_physical_address(voice->envelope.state);
    }
    *out += MIXER_BLOCK * 2;
    voice->envelope.elapsed += MIXER_BLOCK;
    return cursor;
}
