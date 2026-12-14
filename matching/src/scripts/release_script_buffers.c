#include "room_script.h"

void release_script_buffers(void)
{
    resource_deallocate(gScriptVariables);
    resource_deallocate(gScriptFlags);
    resource_deallocate(gSavedScriptVariables);
    resource_deallocate(gSavedScriptFlags);
}
