#include "room_pak.h"
#include "screen_graphics.h"
#include "screen_text.h"

extern ScreenFont D_80085704, D_80084F80, D_8008660C;
void emit_rectangle_bounds(TextClip *rect, u8 r, u8 g, u8 b, u8 a);

#define DRAW_PANEL(panel, x, y, r, g, b, a) \
    draw_tinted_sprite((panel)->resource, (x), (y), 1024, 1024, \
                       ((panel)->flags & 2) ? 1 : 0, ((panel)->flags & 1) ? 1 : 0, 0, \
                       (r), (g), (b), (a))

#define OPTION (D_80086EB4[i])

void draw_menu_page(void)
{
    TextClip rect;
    u32 i;
    s32 pass;
    PakPanel *image, *background;
    s32 x, y, oldX, oldY;
    s32 tint;
    const char *label;
    ScreenFont *font;
    u32 length, timer, alpha;
    u8 red, green, blue;

    if (D_80086ECC) {
        rect.x = rect.y = 0;
        rect.width = 480;
        rect.height = 240;
        emit_rectangle_bounds(&rect, 0, 0, 0, 255);
        D_80086ECC--;
        return;
    }
    if (!D_80086EAC || !D_80086EB4) {
        return;
    }
    /* Draw selected and highlighted options last. */
    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < D_80086EB8; i++) {
            if (!OPTION.visible || !((pass == 0 && !OPTION.selected && !OPTION.highlighted) ||
                                     (pass == 1 && (OPTION.selected || OPTION.highlighted)))) {
                continue;
            }
            background = NULL;
            alpha = 255;
            red = green = blue = 255;
            if (OPTION.flags & 8) {
                if (OPTION.timer < 255) {
                    OPTION.timer += 2;
                    if (OPTION.timer > 255) {
                        OPTION.timer = 255;
                    }
                }
                alpha = OPTION.timer;
            } else if ((OPTION.flags & 2) || ((OPTION.flags & 4) && OPTION.selected)) {
                if (D_800C02D0 & 32) {
                    alpha = 80 + ((D_800C02D0 * 4) & 120);
                } else {
                    alpha = 200 - ((D_800C02D0 * 4) & 120);
                }
            } else if (OPTION.flags & 16) {
                timer = OPTION.timer;
                if (timer) {
                    if (timer & 0x80000000u) {
                        timer += 30;
                        if (timer > 0x800000FFu) {
                            timer = 255;
                        }
                    } else if (timer >= 30) {
                        timer -= 30;
                    } else {
                        timer = 0;
                    }
                    OPTION.timer = timer;
                }
                alpha = OPTION.timer & 0x7FFFFFFF;
            }
            if ((OPTION.flags & 4) && !OPTION.selected) {
                OPTION.timer = 0;
                alpha = 255;
            }

            label = NULL;
            tint = 0;
            image = find_pak_panel(OPTION.panel);
            if (image) {
                label = image->label;
                if (label) {
                    image = NULL;
                }
            }
            x = OPTION.x;
            y = OPTION.y;
            oldX = x;
            oldY = y;
            if (OPTION.selected || OPTION.highlighted) {
                if (OPTION.focusPanel == -1) {
                    tint = 1;
                } else if (!label && OPTION.focusPanel) {
                    background = image;
                    oldX = x;
                    oldY = y;
                    image = find_pak_panel(OPTION.focusPanel);
                    x = OPTION.focusX;
                    y = OPTION.focusY;
                }
            }
            if (background) {
                DRAW_PANEL(background, oldX, oldY, 255, 255, 255, 255);
            }
            if (OPTION.flags & 0x100) {
                red /= 3;
                green /= 3;
                blue /= 3;
            }
            if (image) {
                if (tint) {
                    if (OPTION.flags & 0x200) {
                        red = green = 90;
                    } else if (OPTION.flags & 0x400) {
                        red = blue = 90;
                    } else {
                        green = blue = 0;
                    }
                }
                DRAW_PANEL(image, x, y, red, green, blue, alpha);
            }

            image = find_pak_panel(OPTION.slider);
            if (image) {
                if (OPTION.selected || OPTION.highlighted) {
                    background = find_pak_panel(OPTION.focusSlider);
                    if (background) {
                        image = background;
                    }
                }
                x = OPTION.sliderStart + (OPTION.sliderEnd - OPTION.sliderStart) * OPTION.value / 100;
                DRAW_PANEL(image, x, OPTION.sliderY, 255, 255, 255, alpha);
            }
            if (label) {
                length = string_length(label);
                font = &D_80085704;
                if (OPTION.flags & 0x20) {
                    font = &D_80084F80;
                }
                if (OPTION.flags & 0x40) {
                    font = &D_8008660C;
                }
                if (tint) {
                    if (OPTION.flags & 0x200) {
                        red = green = 90;
                    } else if (OPTION.flags & 0x400) {
                        red = blue = 90;
                    } else {
                        blue = 0;
                    }
                }
                draw_font_span(font, x, y, label, length, red, green, blue, alpha);
            }
        }
    }
}
