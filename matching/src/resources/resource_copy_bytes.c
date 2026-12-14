#include "common.h"
#include "heap.h"

void resource_copy_bytes(const void *source, void *destination, u32 size)
{
    const u8 *src = source;
    u8 *dst = destination;
    u32 words;

    if (size == 0) {
        return;
    }
    if (((u32)src - (u32)dst) & 3) {
        while (size-- > 0) {
            *dst++ = *src++;
        }
        return;
    }

    /* Advance to a common word boundary before copying the bulk of the block. */
    if ((u32)dst & 1) {
        *dst++ = *src++;
        size--;
    }
    if (size >= 2 && ((u32)dst & 2)) {
        *(u16 *)dst = *(const u16 *)src;
        src += 2;
        dst += 2;
        size -= 2;
    }
    words = size >> 2;
    while (words-- > 0) {
        *(u32 *)dst = *(const u32 *)src;
        src += 4;
        dst += 4;
    }
    if (size & 2) {
        *(u16 *)dst = *(const u16 *)src;
        src += 2;
        dst += 2;
    }
    if (size & 1) {
        *dst = *src;
    }
}
