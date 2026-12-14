#ifndef CAPER_CREDITS_H
#define CAPER_CREDITS_H

#include "screen_text.h"

typedef struct {
    u8 r, g, b, a;
} CreditColor;

void play_credit_roll(char **images, u32 count, const char *key, TextClip *clip,
                      CreditColor *ink, CreditColor *shade, u32 speed, s32 fadeOut);
void show_credits(s32 fadeOut);

#endif
