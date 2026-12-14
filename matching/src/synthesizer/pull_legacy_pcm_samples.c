#include "common.h"
#include "sdk/filters.h"

AudioCommand *pull_legacy_pcm_samples(AudioFilter *filter, s16 *offset, s32 count, s32 time,
                                      AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    AudioDecoder *decoder = (AudioDecoder *)filter;
    s32 samples;
    s32 bytes;
    s32 padding;
    s32 alignment;
    s32 gap;
    s32 output;
    u32 address;

    if (!count) {
        return commands;
    }
    if (count + decoder->sample > decoder->loopEnd && decoder->loopCount != 0) {
        samples = decoder->loopEnd - decoder->sample;
        bytes = samples * 2;
        if (samples > 0) {
            address = decoder->dma(decoder->address, bytes, decoder->dmaState);
            alignment = address & 7;
            bytes += alignment;
            {
                AudioCommand *cmd = cursor++;
                cmd->op = 0x08000000 | (u16)*offset;
                cmd->argument = (u16)(bytes + (8 - (bytes & 7)));
            }
            {
                AudioCommand *cmd = cursor++;
                cmd->op = 0x04000000;
                cmd->argument = address - alignment;
            }
        } else {
            alignment = 0;
        }
        *offset += alignment;
        decoder->address = decoder->wave->address + decoder->loopStart * 2;
        decoder->sample = decoder->loopStart;

        /* Loop starts may be unaligned in both sample memory and RSP memory. */
        output = *offset;
        while (samples < count) {
            output += samples * 2;
            count -= samples;
            if (decoder->loopCount != (u32)-1 && decoder->loopCount != 0) {
                decoder->loopCount--;
            }
            samples = (u32)count < decoder->loopEnd - decoder->loopStart ?
                count : (s32)(decoder->loopEnd - decoder->loopStart);
            bytes = samples * 2;
            address = decoder->dma(decoder->address, bytes, decoder->dmaState);
            alignment = address & 7;
            bytes += alignment;
            gap = (output & 7) ? 8 - (output & 7) : 0;
            {
                AudioCommand *cmd = cursor++;
                cmd->op = 0x08000000 | (u16)(output + gap);
                cmd->argument = (u16)(bytes + (8 - (bytes & 7)));
            }
            {
                AudioCommand *cmd = cursor++;
                cmd->op = 0x04000000;
                cmd->argument = address - alignment;
            }
            if (alignment || gap) {
                AudioCommand *cmd = cursor++;
                cmd->op = 0x0A000000 | ((output + alignment + gap) & 0xFFFFFF);
                cmd->argument = ((u32)(u16)output << 16) | (u16)(samples * 2);
            }
        }
        decoder->sample += count;
        decoder->address += count * 2;
        return cursor;
    } else {
        bytes = count * 2;
        padding = decoder->address + bytes - (decoder->wave->address + decoder->wave->length);
        if (padding < 0) {
            padding = 0;
        }
        if (padding > bytes) {
            padding = bytes;
        }
        if (padding < bytes) {
            bytes -= padding;
            if (count > 0) {
                address = decoder->dma(decoder->address, bytes, decoder->dmaState);
                alignment = address & 7;
                bytes += alignment;
                {
                    AudioCommand *cmd = cursor++;
                    cmd->op = 0x08000000 | (u16)*offset;
                    cmd->argument = (u16)(bytes + (8 - (bytes & 7)));
                }
                {
                    AudioCommand *cmd = cursor++;
                    cmd->op = 0x04000000;
                    cmd->argument = address - alignment;
                }
            } else {
                alignment = 0;
            }
            *offset += alignment;
            decoder->sample += count;
            decoder->address += count * 2;
        } else {
            decoder->address += count * 2;
        }
        if (padding != 0) {
            s32 end = count * 2 - padding;
            AudioCommand *cmd;

            if (end < 0) {
                end = 0;
            }
            cmd = cursor++;
            cmd->op = 0x02000000 | ((end + *offset) & 0xFFFFFF);
            cmd->argument = padding;
        }
    }
    return cursor;
}
