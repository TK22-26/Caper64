#ifndef CAPER_SCREEN_TILES_H
#define CAPER_SCREEN_TILES_H

#include "display_list.h"
#include "screen_graphics.h"

#define FORMAT_BITS(format) (((format) & 7) << 21)
#define TILE_IMAGE(format, size, width, address) \
    EMIT(0xFD000000 | FORMAT_BITS(format) | ((size) << 19) | (((width) - 1) & 0xFFF), (u32)(address))
#define TILE_SETTINGS(format, size, words, style) \
    EMIT(0xF5000000 | FORMAT_BITS(format) | ((size) << 19) | (((words) & 0x1FF) << 9), (style))
#define TILE_RECT(opcode, index, s, t, right, bottom) \
    EMIT((opcode) | (((s) & 0xFFF) << 12) | ((t) & 0xFFF), \
         ((index) << 24) | (((right) & 0xFFF) << 12) | ((bottom) & 0xFFF))
#define LOAD_SYNC() EMIT(0xE6000000, 0)

#endif
