#include "sequence/mixer.h"

void move_mixer_bytes(u8 *dest, u8 *src, u32 count)
{
    if (src < dest) {
        dest += count;
        src += count;
        while (count--) {
            *--dest = *--src;
        }
    } else {
        while (count--) {
            *dest++ = *src++;
        }
    }
}
