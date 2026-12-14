#include "scene_object.h"

void node_set_flag(SceneNode *node, s32 enabled)
{
    if (enabled) {
        node->flags |= 0x10;
    } else {
        node->flags &= ~0x10;
    }
}
