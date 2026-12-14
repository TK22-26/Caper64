#include "pose.h"

void animation_seek_frame(SceneNode **nodes, AnimationClip *clip, u32 target)
{
    read_pose(NULL, nodes, clip, target, NULL, 1);
}
