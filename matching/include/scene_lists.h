#ifndef CAPER_SCENE_LISTS_H
#define CAPER_SCENE_LISTS_H

struct ObjectIndex;
struct RoomActor;
struct SceneObject;

/* Game routines pass the address of each list head to the object manager.
 * Room actors share the manager's object prefix. Rendering traverses that
 * prefix, while room logic handles the actor-specific data that follows. */
extern struct SceneObject *D_800BAFE4;
extern struct ObjectIndex *D_800B2FF0;
extern struct RoomActor *D_800BB09C;
extern struct RoomActor *D_800BB038[], *D_800BBB18[];
extern struct RoomActor *D_800C023C[], *D_800C026C[];

#endif
