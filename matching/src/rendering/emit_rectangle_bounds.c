#include "display_list.h"
#include "screen_text.h"

void emit_rectangle_bounds(TextClip *rect, u8 r, u8 g, u8 b, u8 a) {
    PIPE_SYNC();
    CLEAR_GEOMETRY(0x30601);
    if (a == 255) {
        CYCLE_TYPE(3);
        EMIT(0xFCFFFFFF, 0xFFFE793C);
        RENDER_MODE(0);
        FILL_COLOR(((r << 8) & 0xF800) | ((g << 3) & 0x7C0) | ((b >> 2) & 0x3E) | 1);
    } else {
        CYCLE_TYPE(0);
        PRIMITIVE_COLOR(r, g, b, a);
        EMIT(0xFCFFFFFF, 0xFFFDF6FB);
        RENDER_MODE(0x504240);
        FILL_COLOR(1);
    }
    TEXTURE_OFF();
    PIPE_SYNC();
    FILL_RECT(rect->x, rect->y, rect->width + rect->x, rect->height + rect->y);
    PIPE_SYNC();
}
