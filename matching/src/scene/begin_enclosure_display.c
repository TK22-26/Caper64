#include "enclosures.h"

void begin_enclosure_display(void) {
    gEnclosureVertexCursor = gEnclosureVertexBuffers[gFrameBufferIndex];
    PIPE_SYNC();
    CYCLE_TYPE(0);
    TEXTURE_OFF();
    EMIT(0xFCFFFFFF, 0xFFFE793C);
    RENDER_MODE(0x552230);
    CLEAR_GEOMETRY(0x30000);
    SET_GEOMETRY(0x200405);
    PIPE_SYNC();
}
