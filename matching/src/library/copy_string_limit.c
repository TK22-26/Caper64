#include "common.h"
#include "game_strings.h"

char *copy_string_limit(char *destination, const char *source, u32 count)
{
    u8 *out = (u8 *)destination;
    const u8 *in = (const u8 *)source;
    u32 word;
    u32 words;

    if (((u32)in - (u32)out) & 3) {
    copy_tail:
        while (count-- && (*out++ = *in++)) {
        }
        return destination;
    }
    while ((u32)out & 3) {
        if (!count-- || !(*out++ = *in++)) {
            return destination;
        }
    }
    words = count >> 2;
    while (words--) {
        word = *(const u32 *)in;
        in += 4;
        if (!(word & 0xFF000000)) {
            goto one_byte;
        }
        if (!(word & 0x00FF0000)) {
            goto two_bytes;
        }
        if (!(word & 0x0000FF00)) {
            goto three_bytes;
        }
        *(u32 *)out = word;
        out += 4;
        if (!(word & 0xFF)) {
            return destination;
        }
    }
    count &= 3;
    goto copy_tail;

one_byte:
    *out = 0;
    return destination;
two_bytes:
    *(u16 *)out = word >> 16;
    return destination;
three_bytes:
    *(u16 *)out = word >> 16;
    out[2] = 0;
    return destination;
}
