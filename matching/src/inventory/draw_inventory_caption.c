#include "room_inventory.h"
#include "room_text.h"
#include "screen_text.h"

extern void *gItemTextDirectory;
extern ScreenFont gGameFont;
extern const char gEmptyInventoryText[];

#define DRAW_CAPTION(rect, border, text) do {                                       \
    rect.height = measure_wrapped_height(&gGameFont, (text), rect.width);          \
    border.x = rect.x - 4;                                                          \
    border.y = rect.y - 4;                                                          \
    border.width = rect.width + 8;                                                  \
    border.height = rect.height + 8;                                                \
    emit_rectangle_bounds(&border, 0, 0, 112, 160);                                 \
    if (!gInventoryTurning) {                                                              \
        draw_wrapped_text(&gGameFont, (text), ALIGN_CENTER, rect.x,                \
                          rect.y + gGameFont.ascent,                               \
                          rect.width, &rect, 196, 196, 196, 255);                   \
    }                                                                               \
} while (0)

void draw_inventory_caption(void)
{
    TextClip rect, border;
    const char *caption;

    rect.x = 100;
    rect.y = 180;
    rect.width = 280;
    if (gCarouselCount) {
        caption = resolve_text_key(gItemTextDirectory, gCarouselEntries[gCarouselIndex].name);
        if (!caption) {
            return;
        }
        DRAW_CAPTION(rect, border, caption);
    } else {
        DRAW_CAPTION(rect, border, gEmptyInventoryText);
    }
}
