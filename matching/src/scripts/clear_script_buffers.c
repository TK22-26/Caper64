#include "room_script.h"

void clear_script_buffers(void)
{
    heap_fill(gScriptFlags, 16, 0);
    heap_fill(gSavedScriptFlags, 16, 0);
    heap_fill(gScriptVariables, 32, 0);
    heap_fill(gSavedScriptVariables, 32, 0);
    gScriptMusicTrack = -1;
}
