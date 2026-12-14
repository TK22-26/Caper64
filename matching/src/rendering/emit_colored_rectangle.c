#include "display_list.h"
#include "screen_graphics.h"

void emit_colored_rectangle(s32 x, s32 y, s32 width, s32 height, u8 r, u8 g, u8 b, u8 a) {
    PIPE_SYNC();
    CYCLE_TYPE(0);
    PRIMITIVE_COLOR(r, g, b, a);
    RENDER_MODE(0x504340);
    EMIT(0xFCFFFFFF, 0xFFFDF6FB);
    TEXTURE_OFF();
    PIPE_SYNC();
    FILL_COLOR(1);
    FILL_RECT(x, y, width + x, height + y);
    PIPE_SYNC();
}
