#include "common.h"
#include "sdk/filters.h"

AudioCommand *pull_legacy_adpcm_samples(AudioFilter *filter, s16 *offset, s32 count, s32 time,
                                        AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    AudioDecoder *decoder = (AudioDecoder *)filter;
    s32 decoded = 0;
    s32 looping;
    s32 samples;
    s32 history;
    s32 needed;
    s32 blocks;
    s32 bytes;
    s32 overrun;
    s32 padding;
    s32 start;
    s32 output;
    s16 input;
    s32 scratch;
    s32 partial;

    if (!count) {
        return commands;
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0B000000 | (decoder->bookSize & 0xFFFFFF);
        cmd->argument = (u32)decoder->wave->book->coefficients & 0x1FFFFFFF;
    }

    /* An ADPCM block expands nine bytes into sixteen samples. */
    input = 0;
    looping = count + decoder->sample > decoder->loopEnd && decoder->loopCount != 0;
    samples = looping ? (s32)(decoder->loopEnd - decoder->sample) : count;
    history = decoder->lastSample ? 16 - decoder->lastSample : 0;
    needed = samples - history;
    if (needed < 0) {
        needed = 0;
    }
    blocks = (needed + 15) >> 4;
    bytes = blocks * 9;

    if (looping) {
        cursor = decode_adpcm_block(cursor, decoder, needed, bytes, *offset, input, decoder->first);
        if (decoder->lastSample) {
            *offset += decoder->lastSample * 2;
        } else {
            *offset += 32;
        }
        decoder->lastSample = decoder->loopStart & 15;
        decoder->address = decoder->wave->address + ((decoder->loopStart >> 4) + 1) * 9;
        decoder->sample = decoder->loopStart;
        output = *offset;
        while (samples < count) {
            scratch = (output + (blocks + 1) * 32) & ~31;
            output += samples * 2;
            count -= samples;
            if (decoder->loopCount != (u32)-1 && decoder->loopCount != 0) {
                decoder->loopCount--;
            }
            samples = (u32)count < decoder->loopEnd - decoder->loopStart ?
                count : (s32)(decoder->loopEnd - decoder->loopStart);
            partial = decoder->lastSample - 16;
            needed = samples + partial;
            if (needed < 0) {
                needed = 0;
            }
            blocks = (needed + 15) >> 4;
            cursor = decode_adpcm_block(cursor, decoder, needed, blocks * 9, scratch, input,
                                         decoder->first | 2);
            {
                AudioCommand *cmd = cursor++;
                cmd->op = 0x0A000000 | ((scratch + decoder->lastSample * 2) & 0xFFFFFF);
                cmd->argument = ((u32)(u16)output << 16) | (u16)(samples * 2);
            }
        }
        decoder->lastSample = (count + decoder->lastSample) & 15;
        decoder->sample += count;
        decoder->address += blocks * 9;
        return cursor;
    } else {
        overrun = decoder->address + bytes - (decoder->wave->address + decoder->wave->length);
        if (overrun < 0) {
            overrun = 0;
        }
        samples = blocks * 16;
        padding = overrun / 9 * 16;
        if (padding > samples + history) {
            padding = samples + history;
        }
        bytes -= overrun;
        if (padding - (padding & 15) < count) {
            decoded = 1;
            cursor = decode_adpcm_block(cursor, decoder, samples - padding, bytes,
                                        *offset, input, decoder->first);
            if (decoder->lastSample) {
                *offset += decoder->lastSample * 2;
            } else {
                *offset += 32;
            }
            decoder->lastSample = (count + decoder->lastSample) & 15;
            decoder->sample += count;
            decoder->address += blocks * 9;
        } else {
            decoder->lastSample = 0;
            decoder->address += blocks * 9;
        }
        if (padding) {
            AudioCommand *cmd;
            decoder->lastSample = 0;
            start = decoded ? (history + samples - padding) * 2 : 0;
            cmd = cursor++;
            cmd->op = 0x02000000 | ((start + *offset) & 0xFFFFFF);
            cmd->argument = padding * 2;
        }
    }
    return cursor;
}
