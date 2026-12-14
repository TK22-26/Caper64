#include "room_inventory.h"
#include "room_text.h"
#include "screen_text.h"

extern void *D_800B344C;
extern ScreenFont D_80085704;
extern const char D_80093534[];

#define DRAW_CAPTION(rect, border, text) do {                                       \
    rect.height = measure_wrapped_height(&D_80085704, (text), rect.width);          \
    border.x = rect.x - 4;                                                          \
    border.y = rect.y - 4;                                                          \
    border.width = rect.width + 8;                                                  \
    border.height = rect.height + 8;                                                \
    emit_rectangle_bounds(&border, 0, 0, 112, 160);                                 \
    if (!D_80094DD8) {                                                              \
        draw_wrapped_text(&D_80085704, (text), ALIGN_CENTER, rect.x,                \
                          rect.y + D_80085704.ascent,                               \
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
    if (D_80094DC8) {
        caption = resolve_text_key(D_800B344C, D_80094DC4[D_80094DD4].name);
        if (!caption) {
            return;
        }
        DRAW_CAPTION(rect, border, caption);
    } else {
        DRAW_CAPTION(rect, border, D_80093534);
    }
}
