#ifndef CAPER_SCENE_OBJECT_H
#define CAPER_SCENE_OBJECT_H

#include "heap.h"
#include "scene_lists.h"
#include "scene_types.h"

extern ObjectWatch gObjectUpdateWatch;
extern s32 gStopObjectUpdates;

/* The manager allocates variable-size objects with a shared SceneObject prefix. */
void *object_create(SceneObject **list, s32 type, SceneUpdate update, SceneContact contact,
                    SceneUpdate release, ScenePosition moveTo, u32 extraBytes);
void object_destroy(void *instance);

typedef void (*AnimationSound)(SceneObject *, u16);
void animation_apply_frame(SceneObject *actor, SceneNode **nodes, AnimationClip *clip,
                           u32 target, AnimationSound sound);
void animation_seek_frame(SceneNode **nodes, AnimationClip *clip, u32 target);

void scaled_rotation_q12(Vector3 *angles, Vector3 *scale, Basis *dest);
void diagonal_scale_basis(Vector3 *scale, Basis *dest);
void pack_basis(Basis *matrix, void *packed);
void node_build_transforms(SceneNode *first, Basis *parent, Basis *parentScale);
void object_build_transforms(SceneObject *object);
s32 node_allocate_buffers(SceneNode *node);
SceneNode *node_create(NodeData *data);
void node_insert_sibling(SceneObject *owner, SceneNode *after, SceneNode *node);
void node_attach_child(SceneObject *owner, SceneNode *parent, SceneNode *node);
void object_clear_nodes(SceneObject *object);
void node_clear_motion(SceneNode *node);
void node_expand_radius(SceneNode *node, u32 distance, u32 *radius);
void node_update_motion(SceneNode *node);
void object_update_motion(SceneObject *object);
void object_compute_radius(SceneObject *object);
void node_destroy_siblings(SceneNode *node);
void node_detach(SceneNode *node);
void node_release_buffers(SceneNode *node);
void node_destroy(SceneNode *node);
s32 object_sort_visible(SceneObject *first);
void object_watch(SceneObject *object, ObjectWatch *watch);
void object_unwatch(ObjectWatch *watch);
void object_watch_successor(SceneObject *object, ObjectWatch *watch);
void object_unparent(SceneObject *object);

void node_set_flag(SceneNode *node, s32 enabled);
void node_set_tree_flag(SceneNode *node, s32 enabled);
void object_destroy_all(SceneObject **head);
void object_pause_group(SceneObject *except, s32 group);
void object_resume_all(void);
void object_update_one(SceneObject *object);
void object_set_update(SceneObject *object, SceneUpdate update);

void object_update_all(void);
void emit_model_list(SceneNode *node, void *commands);

#endif
