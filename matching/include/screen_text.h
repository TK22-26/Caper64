#ifndef CAPER_SCREEN_TEXT_H
#define CAPER_SCREEN_TEXT_H

#include "common.h"

typedef struct {
    u32 ascent, descent, width;
    u32 s, t;
} ScreenGlyph;

typedef struct {
    u8 first, last;
    u16 reserved02;
    u32 ascent, descent, reserved0C;
    void *texture;
    ScreenGlyph *glyphs;
} ScreenFont;

typedef struct {
    s16 x, y, width, height;
} TextClip;

typedef enum {
    ALIGN_LEFT,
    ALIGN_CENTER,
    ALIGN_RIGHT
} TextAlign;

void emit_rectangle_bounds(TextClip *rect, u8 r, u8 g, u8 b, u8 a);
void draw_font_line(ScreenFont *font, s32 x, s32 y, const char *text,
                    u8 r, u8 g, u8 b, u8 a);
void load_glyph_tile(ScreenFont *font, u8 index);
extern u32 glyph_width(ScreenFont *font, u8 character);
extern u32 text_span_width(ScreenFont *font, const char *text, u32 length);
extern void draw_font_span(ScreenFont *font, s32 x, s32 y, const char *text, u32 length,
                           u8 r, u8 g, u8 b, u8 a);

u32 count_leading_spaces(const char *text, u32 length);
u32 measure_line_break(ScreenFont *font, const char *text, u32 length, u16 limit);
u32 measure_wrapped_height(ScreenFont *font, const char *text, s32 width);
void draw_wrapped_span(ScreenFont *font, const char *text, u32 length, TextAlign align,
                       s32 left, s32 baseline, s32 width, TextClip *clip,
                       u8 r, u8 g, u8 b, u8 a);
void draw_wrapped_text(ScreenFont *font, const char *text, TextAlign align,
                       s32 left, s32 baseline, s32 width, TextClip *clip,
                       u8 r, u8 g, u8 b, u8 a);
void draw_text_line(ScreenFont *font, const char *text, u32 length, TextAlign align,
                    s32 left, s32 baseline, s32 width, s32 height,
                    u8 r, u8 g, u8 b, u8 a);

s32 bind_font_textures(void);
u32 text_line_width(ScreenFont *font, const char *text);

extern ScreenFont gGameFont, gCreditsFont, gPakFont, gSystemFont;

#endif
