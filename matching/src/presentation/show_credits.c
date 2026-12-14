#include "credits.h"

extern char *gCreditImageNames[];
extern char gCreditTextKey[];

void show_credits(s32 fadeOut) {
    TextClip clip;
    CreditColor shade, ink;

    bind_font_textures();
    ink.r = 224;
    ink.g = 224;
    ink.b = 224;
    ink.a = 255;
    shade.r = 128;
    shade.g = 128;
    shade.b = 128;
    shade.a = 255;
    clip.x = 40;
    clip.y = 0;
    clip.width = 400;
    clip.height = 240;
    play_credit_roll(gCreditImageNames, 1, gCreditTextKey, &clip, &ink, &shade, 4096, fadeOut);
}
