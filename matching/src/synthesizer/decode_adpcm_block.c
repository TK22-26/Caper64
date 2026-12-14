#include "common.h"
#include "sdk/filters.h"

AudioCommand *decode_adpcm_block(AudioCommand *commands, AudioDecoder *decoder, s32 samples,
                                 s32 bytes, s16 output, s32 input, s32 flags)
{
    s16 start = input;
    u32 address;
    s32 alignment;

    if (bytes > 0) {
        address = decoder->dma(decoder->address, bytes, decoder->dmaState);
        alignment = address & 7;
        bytes += alignment;
        {
            AudioCommand *cmd = commands++;
            cmd->op = 0x08000000 | (u16)input;
            cmd->argument = (u16)(bytes + (8 - (bytes & 7)));
        }
        {
            AudioCommand *cmd = commands++;
            cmd->op = 0x04000000;
            cmd->argument = address - alignment;
        }
    } else {
        alignment = 0;
    }
    if (flags & 2) {
        AudioCommand *cmd = commands++;
        cmd->op = 0x0F000000;
        cmd->argument = (u32)decoder->loopState & 0x1FFFFFFF;
    }
    {
        AudioCommand *cmd = commands++;
        cmd->op = 0x08000000 | ((start + alignment) & 0xFFFF);
        cmd->argument = ((u16)output << 16) | (u16)(samples * 2);
    }
    {
        AudioCommand *cmd = commands++;
        cmd->op = 0x01000000 | ((u8)flags << 16);
        cmd->argument = (u32)decoder->state & 0x1FFFFFFF;
    }
    decoder->first = 0;
    return commands;
}
