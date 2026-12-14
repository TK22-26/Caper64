#include "pose.h"

void animation_apply_frame(SceneObject *actor, SceneNode **nodes, AnimationClip *clip,
                           u32 target, AnimationSound sound)
{
    read_pose(actor, nodes, clip, target, sound, 0);
}
