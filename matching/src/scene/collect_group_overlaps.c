#include "scene_query.h"

SceneObject *collect_group_overlaps(u32 *groups, u32 count, Vector3 *point, u32 radius,
                                    SceneObject *head)
{
    u32 i;

    for (i = 0; i < count; i++) {
        head = object_query_secondary_list(gActorGroups[groups[i]], point, radius, head, 0);
    }
    return head;
}
