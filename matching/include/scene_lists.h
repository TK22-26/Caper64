#ifndef CAPER_SCENE_LISTS_H
#define CAPER_SCENE_LISTS_H

struct ObjectIndex;
struct SceneObject;

/* Game routines pass the address of each list head to the object manager.
 * Room actors share the manager's object prefix. Rendering traverses that
 * prefix, while room logic handles the actor-specific data that follows. */
extern struct SceneObject *gObjectUpdateHead;
extern struct SceneObject *gActorGroups[18];
extern struct SceneObject *gItemPreview;
extern struct ObjectIndex *gRoomObjectIndex;
extern struct SceneObject *gInventoryModelList;
extern struct SceneObject *gItemPreviewList[], *gRoomActorList[];
extern struct SceneObject *gCutsceneDirectors[], *gRoomProps[];

struct ObjectIndex *object_create_index(struct SceneObject *first);
void object_release_index(struct ObjectIndex *index);

#endif
