#include "common.h"
#include "sequence/mixer.h"

AudioCommand *resample_voice_block(PhysicalVoice *voice, s16 *out, AudioCommand *commands)
{
    s16 input = 2 * MIXER_BLOCK;
    AudioCommand *cmd;
    f32 samples;
    s32 count;
    u16 pitch;

    if (voice->resampler.unityPitch) {
        commands = pull_adpcm_samples(voice, &input, MIXER_BLOCK, commands);
        cmd = commands++;
        cmd->op = 0x0A000000 | (input & 0xFFFFFF);
        cmd->argument = ((u32)(u16)*out << 16) | (MIXER_BLOCK * 2);
    } else {
        if (voice->resampler.ratio > 1.99996) {
            voice->resampler.ratio = 1.99996;
        }
        /* Round to the pitch precision the signal processor will actually use. */
        voice->resampler.ratio = (s32)(voice->resampler.ratio * 32768.0f) / 32768.0f;
        samples = voice->resampler.phase + voice->resampler.ratio * MIXER_BLOCK;
        count = samples;
        voice->resampler.phase = samples - count;
        commands = pull_adpcm_samples(voice, &input, count, commands);

        pitch = (s32)(voice->resampler.ratio * 32768.0f);
        cmd = commands++;
        cmd->op = 0x05000000 | (guest_physical_address(voice->resampler.state) & 0xFFFFFF);
        cmd->argument = ((u32)voice->resampler.first << 30) | (pitch << 14) |
                        ((input & 0xFFF) << 2);
        voice->resampler.first = 0;
    }
    return commands;
}
