#include "common.h"
#include "sdk/mixer.h"

AudioCommand *emit_adpcm_commands(AudioCommand *commands, PhysicalVoice *voice, s32 samples,
                                   s32 bytes, s16 output, s32 input, s32 flags)
{
    AudioCommand *cmd, *transfer;
    u32 address;
    s32 prefix;
    s32 excess;

    if (bytes > 0) {
        address = voice->decoder.dma(voice->decoder.address, bytes, voice->decoder.dmaState);
        prefix = address & 7;
        bytes += prefix;
        excess = (bytes & 7) - 8;
        transfer = commands++;
        transfer->op = 0x04000000 | (((bytes - excess) & 0xFFF) << 12) | (input & 0xFFF);
        transfer->argument = address - prefix;
    } else {
        prefix = 0;
    }
    if (flags & 2) {
        AudioCommand *loop = commands++;
        loop->op = 0x0F000000;
        loop->argument = (u32)voice->decoder.loopState & 0x1FFFFFFF;
    }
    cmd = commands++;
    cmd->op = 0x01000000 | ((u32)voice->decoder.state & 0xFFFFFF);
    cmd->argument = ((u32)flags << 28) | (((samples * 2) & 0xFFF) << 16) |
                    (prefix << 12) | (output & 0xFFF);
    voice->decoder.first = 0;
    return commands;
}
