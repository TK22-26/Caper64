#include "common.h"

u8 pak_address_crc(u16 address)
{
    u32 crc = 0;
    u32 bit;

    for (bit = 0x400; bit; bit >>= 1) {
        crc <<= 1;
        if (address & bit) {
            if (crc & 0x20) {
                crc ^= 0x14;
            } else {
                crc++;
            }
        } else if (crc & 0x20) {
            crc ^= 0x15;
        }
    }
    for (bit = 5; bit; bit--) {
        crc <<= 1;
        if (crc & 0x20) {
            crc ^= 0x15;
        }
    }
    return crc & 0x1F;
}
