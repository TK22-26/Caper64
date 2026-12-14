#ifndef CAPER_SCREEN_CLIP_H
#define CAPER_SCREEN_CLIP_H

#include "common.h"

typedef struct {
    u32 first, second;
} DisplayCommand;

extern DisplayCommand *gDisplayListCursor;

/* The scissor corners are packed as unsigned 10.2 fixed-point pixels. */
#define SCISSOR_COORD(x) ((s32)((x) * 4.0f) & 0xFFF)
#define SCISSOR_CORNER(x, y) ((SCISSOR_COORD(x) << 12) | SCISSOR_COORD(y))
#define SET_CLIP(left, top, right, bottom) { \
    DisplayCommand *packet = gDisplayListCursor++; \
    packet->first = (0xEDu << 24) | (SCISSOR_COORD(left) << 12) | SCISSOR_COORD(top); \
    packet->second = SCISSOR_CORNER((right), (bottom)); \
}
#define RESET_CLIP() SET_CLIP(0, 0, 480, 240)

#endif
