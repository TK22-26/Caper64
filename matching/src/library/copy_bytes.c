#include "common.h"

void *copy_bytes(void *dst, const void *src, u32 size)
{
    u8 *out = dst;
    const u8 *in = src;

    while (size > 0) {
        *out++ = *in++;
        size--;
    }
    return dst;
}
