#ifndef CAPER_DISPLAY_LIST_H
#define CAPER_DISPLAY_LIST_H

#include "screen_clip.h"

/* Each RDP or RSP command occupies a pair of 32-bit words. */
#define EMIT(op, value) { \
    DisplayCommand *packet = gDisplayListCursor++; \
    packet->first = (op); \
    packet->second = (value); \
}

#define PHYSICAL(address) ((u32)(address) - 0x80000000u)
#define PIPE_SYNC() EMIT(0xE7000000, 0)
#define CYCLE_TYPE(type) EMIT(0xE3000A01, (type) << 20)
#define RENDER_MODE(mode) EMIT(0xE200001C, (mode))
#define CLEAR_GEOMETRY(flags) EMIT(0xD9000000 | (~(flags) & 0xFFFFFF), 0)
#define SET_GEOMETRY(flags) EMIT(0xD9FFFFFF, (flags))
#define TEXTURE_OFF() EMIT(0xD7000000, 0)
#define PRIMITIVE_COLOR(r, g, b, a) \
    EMIT(0xFA000000, ((u32)(r) << 24) | (((g) & 255) << 16) | (((b) & 255) << 8) | ((a) & 255))
#define FILL_COLOR(color) EMIT(0xF7000000, ((u32)(color) << 16) | (color))
#define RECT_CORNER(x, y) ((((x) & 0x3FF) << 14) | (((y) & 0x3FF) << 2))
#define FILL_RECT(left, top, right, bottom) \
    EMIT(0xF6000000 | (((right) & 0x3FF) << 14) | (((bottom) & 0x3FF) << 2), RECT_CORNER((left), (top)))
#define LOAD_LIGHT(light, index) \
    EMIT(0xDC08000A | ((((index) * 3 + 3) & 255) << 8), PHYSICAL(light))

#endif
