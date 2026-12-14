#include "room_script.h"

s32 allocate_script_buffers(void)
{
    gScriptFlags = resource_allocate_clear(16);
    if (gScriptFlags) {
        gSavedScriptFlags = resource_allocate_clear(16);
        if (gSavedScriptFlags) {
            gScriptVariables = resource_allocate_clear(32);
            if (gScriptVariables) {
                gSavedScriptVariables = resource_allocate_clear(32);
                if (gSavedScriptVariables) {
                    return 1;
                }
            }
        }
    }
    return 0;
}
