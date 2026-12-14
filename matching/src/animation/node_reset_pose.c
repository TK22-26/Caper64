#include "scene_object.h"

void node_reset_pose(SceneNode **nodes, u32 count)
{
    u32 i;

    for (i = 0; i < count; i++, nodes++) {
        (*nodes)->rotation.x = 0;
        (*nodes)->rotation.y = 0;
        (*nodes)->rotation.z = 0;
        (*nodes)->translation.x = 0;
        (*nodes)->translation.y = 0;
        (*nodes)->translation.z = 0;
        (*nodes)->scale.x = 0x1000;
        (*nodes)->scale.y = 0x1000;
        (*nodes)->scale.z = 0x1000;
    }
}
