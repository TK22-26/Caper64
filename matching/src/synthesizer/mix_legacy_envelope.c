#include "common.h"
#include "sdk/envelope.h"
#include "sdk/hardware.h"

AudioCommand *mix_legacy_envelope(AudioEnvelope *envelope, s16 *input, s16 *offset, s32 count,
                                  s32 time, AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    AudioEnvelope *env = envelope;
    AudioFilter *source = env->base.source;

    if (env->motion != 1 || count == 0) {
        return commands;
    }
    cursor = source->pull(source, input, count, time, cursor);
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x08000000 | (u16)*input;
        cmd->argument = ((*offset + 0x440) << 16) | (u16)(count * 2);
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x08080000 | ((*offset + 0x580) & 0xFFFF);
        cmd->argument = ((*offset + 0x6C0) << 16) | ((*offset + 0x800) & 0xFFFF);
    }
    if (env->first) {
        env->first = 0;
        env->leftTarget = (env->volume * gLegacyPanGain[env->pan]) >> 15;
        env->leftStep = compute_envelope_rate(env->left, env->leftTarget, env->duration,
                                              &env->leftFraction);
        env->rightTarget = (env->volume * gLegacyPanGain[127 - env->pan]) >> 15;
        env->rightStep = compute_envelope_rate(env->right, env->rightTarget, env->duration,
                                               &env->rightFraction);
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x09060000 | (u16)env->left;
            cmd->argument = 0;
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x09040000 | (u16)env->right;
            cmd->argument = 0;
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x09020000 | (u16)env->leftTarget;
            cmd->argument = ((u16)env->leftStep << 16) | env->leftFraction;
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x09000000 | (u16)env->rightTarget;
            cmd->argument = ((u16)env->rightStep << 16) | env->rightFraction;
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x09080000 | (u16)env->dry;
            cmd->argument = (u16)env->wet;
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x03090000;
            cmd->argument = guest_physical_address(env->state);
        }
    } else {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x03080000;
        cmd->argument = guest_physical_address(env->state);
    }
    *input += count * 2;
    env->elapsed += count;
    return cursor;
}
