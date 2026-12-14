#include "common.h"

u8 pak_page_crc(const u8 *data)
{
    u32 crc = 0;
    u32 bit;
    u32 count;

    for (count = 32; count; count--, data++) {
        for (bit = 0x80; bit; bit >>= 1) {
            crc <<= 1;
            if (*data & bit) {
                if (crc & 0x100) {
                    crc ^= 0x84;
                } else {
                    crc++;
                }
            } else if (crc & 0x100) {
                crc ^= 0x85;
            }
        }
    }
    for (count = 0; count < 8; count++) {
        crc <<= 1;
        if (crc & 0x100) {
            crc ^= 0x85;
        }
    }
    return crc;
}
