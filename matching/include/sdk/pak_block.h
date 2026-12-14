#ifndef CAPER64_SDK_PAK_BLOCK_H
#define CAPER64_SDK_PAK_BLOCK_H

#include "sdk/pfs.h"

typedef struct {
    u8 dummy;
    u8 tx;
    u8 rx;
    u8 command;
    u8 addressHigh;
    u8 addressLow;
    u8 data[PAK_BLOCK_SIZE];
    u8 crc;
} PakBlock;

extern PifBuffer D_800B2D40[4];

#define RUMBLE_BUFFERS D_800B2D40
#define PAK_REQUEST(data) ((PakBlock *)(data))

#endif
