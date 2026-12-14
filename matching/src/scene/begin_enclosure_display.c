#include "enclosures.h"

void begin_enclosure_display(void) {
    D_80095BF8 = D_80095C00[D_800BAF80];
    PIPE_SYNC();
    CYCLE_TYPE(0);
    TEXTURE_OFF();
    EMIT(0xFCFFFFFF, 0xFFFE793C);
    RENDER_MODE(0x552230);
    CLEAR_GEOMETRY(0x30000);
    SET_GEOMETRY(0x200405);
    PIPE_SYNC();
}
