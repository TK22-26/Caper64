#include "sequence/mixer.h"

void fill_mixer_bytes(u8 *dest, u8 value, u32 count)
{
    u32 i = count;

    while (i--) {
        *dest++ = value;
    }
}
