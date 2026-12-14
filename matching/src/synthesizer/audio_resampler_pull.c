#include "common.h"
#include "sdk/filters.h"
#include "sdk/hardware.h"

AudioCommand *audio_resampler_pull(AudioFilter *filter, s16 *offset, s32 count, s32 time,
                                   AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    AudioResampler *resampler = (AudioResampler *)filter;
    AudioFilter *source = filter->source;
    s16 input = 0x140;
    f32 needed;
    s32 samples;
    u16 pitch;

    if (!count) {
        return cursor;
    }
    if (resampler->unityPitch) {
        cursor = source->pull(source, &input, count, time, cursor);
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x0A000000 | (input & 0xFFFFFF);
            cmd->argument = ((u16)*offset << 16) | (u16)(count * 2);
        }
    } else {
        if (resampler->pitch.ratio > 1.99996) {
            resampler->pitch.ratio = 1.99996f;
        }
        /* Round the step to the same 15 fractional bits used by the RSP. */
        resampler->pitch.ratio = (s32)(resampler->pitch.ratio * 32768.0f) / 32768.0f;
        needed = resampler->phase + resampler->pitch.ratio * count;
        samples = (s32)needed;
        resampler->phase = needed - samples;

        cursor = source->pull(source, &input, samples, time, cursor);
        pitch = (s32)(resampler->pitch.ratio * 32768.0f);
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x08000000 | (u16)input;
            cmd->argument = ((u16)*offset << 16) | (u16)(count * 2);
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x05000000 | ((u8)resampler->first << 16) | pitch;
            cmd->argument = guest_physical_address(resampler->state);
        }
        resampler->first = 0;
    }
    return cursor;
}
