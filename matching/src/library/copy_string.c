#include "common.h"
#include "game_strings.h"

char *copy_string(char *destination, const char *source)
{
    u8 *out = (u8 *)destination;
    const u8 *in = (const u8 *)source;
    u32 word;

    if (((u32)in - (u32)out) & 3) {
        while ((*out++ = *in++) != 0) {
        }
        return destination;
    }
    while ((u32)out & 3) {
        if (!(*out++ = *in++)) {
            return destination;
        }
    }
    for (;;) {
        word = *(const u32 *)in;
        in += 4;
        if (!(word & 0xFF000000)) {
            *out = 0;
            return destination;
        }
        if (!(word & 0x00FF0000)) {
            *(u16 *)out = word >> 16;
            return destination;
        }
        if (!(word & 0x0000FF00)) {
            *(u16 *)out = word >> 16;
            out[2] = 0;
            return destination;
        }
        *(u32 *)out = word;
        out += 4;
        if (!(word & 0xFF)) {
            return destination;
        }
    }
}
