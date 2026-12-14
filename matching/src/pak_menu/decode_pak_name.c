#include "room_pak.h"

extern u8 D_80086EE4[];

u32 decode_pak_name(u8 *src, u8 *dst, u32 capacity, s32 mask)
{
    u32 written = 0;
    s32 masked = 0;
    u32 i;

    if (*src >= 66) {
        if (mask) {
            masked = 1;
            while (capacity) {
                *dst++ = '*';
                capacity--;
                written++;
            }
        }
    } else {
        while (capacity) {
            if (!*src) {
                *dst = ' ';
            } else {
                for (i = 0; ; i += 2) {
                    *dst = D_80086EE4[i];
                    if (!D_80086EE4[i] || *src == D_80086EE4[i + 1]) {
                        break;
                    }
                }
                if (!*src) {
                    break;
                }
            }
            dst++;
            src++;
            capacity--;
            written++;
        }
    }
    while (capacity) {
        *dst++ = ' ';
        capacity--;
    }
    return masked ? 0 : written;
}
