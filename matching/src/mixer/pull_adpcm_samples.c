#include "common.h"
#include "sdk/mixer.h"

AudioCommand *pull_adpcm_samples(PhysicalVoice *voice, s16 *offset, s32 count, AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    s32 decoded = 0;
    PhysicalVoice *source = voice;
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
        return cursor;
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0B000000 | (source->decoder.bookSize & 0xFFFFFF);
        cmd->argument = (u32)source->decoder.wave->book->coefficients & 0x1FFFFFFF;
    }

    /* An ADPCM block expands nine bytes into sixteen samples. */
    input = 0;
    looping = count + source->decoder.sample > source->decoder.loopEnd &&
              source->decoder.loopCount != 0;
    samples = looping ? (s32)(source->decoder.loopEnd - source->decoder.sample) : count;
    history = source->decoder.lastSample ? 16 - source->decoder.lastSample : 0;
    needed = samples - history;
    if (needed < 0) {
        needed = 0;
    }
    blocks = (needed + 15) >> 4;
    bytes = blocks * 9;

    if (looping) {
        cursor = emit_adpcm_commands(cursor, source, needed, bytes, *offset, input, source->decoder.first);
        if (source->decoder.lastSample) {
            *offset += source->decoder.lastSample * 2;
        } else {
            *offset += 32;
        }
        source->decoder.lastSample = source->decoder.loopStart & 15;
        source->decoder.address = source->decoder.wave->address
                                + ((source->decoder.loopStart >> 4) + 1) * 9;
        source->decoder.sample = source->decoder.loopStart;
        output = *offset;
        while (samples < count) {
            /* Keep one history block before the loop restart buffer. */
            s32 end = output + (blocks + 1) * 32;

            scratch = (end + 16) & ~31;
            count -= samples;
            output += samples * 2;
            if (source->decoder.loopCount != (u32)-1 && source->decoder.loopCount != 0) {
                source->decoder.loopCount--;
            }
            samples = (u32)count < source->decoder.loopEnd - source->decoder.loopStart ?
                count : (s32)(source->decoder.loopEnd - source->decoder.loopStart);
            partial = source->decoder.lastSample - 16;
            needed = samples + partial;
            if (needed < 0) {
                needed = 0;
            }
            blocks = (needed + 15) >> 4;
            bytes = blocks * 9;
            cursor = emit_adpcm_commands(cursor, source, needed, bytes, scratch, input,
                                         source->decoder.first | 2);
            {
                AudioCommand *cmd = cursor++;
                cmd->op = 0x0A000000 | ((scratch + source->decoder.lastSample * 2) & 0xFFFFFF);
                cmd->argument = ((u32)(u16)output << 16) | (u16)(samples * 2);
            }
        }
        source->decoder.lastSample = (count + source->decoder.lastSample) & 15;
        source->decoder.sample += count;
        source->decoder.address += blocks * 9;
        return cursor;
    } else {
        /* The end of the sample can fall inside the requested block. */
        overrun = source->decoder.address + bytes
                - (source->decoder.wave->address + source->decoder.wave->length);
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
            cursor = emit_adpcm_commands(cursor, source, samples - padding, bytes,
                                        *offset, input, source->decoder.first);
            if (source->decoder.lastSample) {
                *offset += source->decoder.lastSample * 2;
            } else {
                *offset += 32;
            }
            source->decoder.lastSample = (count + source->decoder.lastSample) & 15;
            source->decoder.sample += count;
            source->decoder.address += blocks * 9;
        } else {
            source->decoder.lastSample = 0;
            source->decoder.address += blocks * 9;
        }
        if (padding) {
            AudioCommand *cmd;
            source->decoder.lastSample = 0;
            start = decoded ? (history + samples - padding) * 2 : 0;
            cmd = cursor++;
            cmd->op = 0x02000000 | ((start + *offset) & 0xFFFFFF);
            cmd->argument = padding * 2;
        }
    }
    return cursor;
}
