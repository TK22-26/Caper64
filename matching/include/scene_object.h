#ifndef CAPER_SCENE_OBJECT_H
#define CAPER_SCENE_OBJECT_H

#include "heap.h"
#include "scene_lists.h"
#include "basis.h"

typedef struct SceneObject SceneObject;
typedef struct ObjectWatch ObjectWatch;
typedef struct SceneNode SceneNode;
typedef void (*SceneUpdate)(SceneObject *);
typedef s32 (*SceneContact)(SceneObject *, SceneObject *);
typedef void (*ScenePosition)(SceneObject *, Vector3 *);

struct ObjectWatch {
    SceneObject *target;
    void (*notify)(SceneObject *, ObjectWatch *);
    ObjectWatch *previous;
    ObjectWatch *next;
};

struct SceneObject {
    u32 attributes;
    s32 type;
    s32 id;
    Vector3 position;
    Vector3 velocity;
    Vector3 angles;
    Vector3 scale;
    u32 radius;
    s32 hidden;
    u32 transformsReady;
    u32 moving;
    s32 paused;
    SceneNode *roots;
    SceneNode *nodes;
    SceneObject **list;
    SceneObject *listPrevious;
    SceneObject *listNext;
    SceneObject *groupPrevious;
    SceneObject *groupNext;
    SceneObject *parent;
    SceneObject *previousSibling;
    SceneObject *nextSibling;
    SceneObject *children;
    SceneObject *previous;
    SceneObject *next;
    u32 flags;
    SceneObject *sortNext;
    SceneUpdate update;
    SceneContact contact;
    SceneUpdate release;
    ScenePosition moveTo;
    ObjectWatch *watchers;
    s32 brightness;
};

typedef struct {
    Vector3 center;
    s32 radius;
} SphereEnclosure;

typedef struct {
    Vector3 center, extent;
    Basis axes;
} BoxEnclosure;

typedef struct {
    Vector3 center;
    Vector3 velocity;
} TransformedSphere;

typedef struct {
    Basis transform;
    Vector3 velocity;
} TransformedBox;

/* The motion pass tests both counts together with a single word load.
 * The enclosure renderer reads the two halfwords independently. */
typedef union {
    struct {
        u16 sphereCount, boxCount;
    } byShape;
    u32 packed;
} EnclosureCounts;

typedef struct ModelList ModelList;

typedef struct {
    ModelList *display[4];
    SphereEnclosure *spheres;
    BoxEnclosure *boxes;
    Vector3 offset;
    u32 flags;
    EnclosureCounts counts;
    u32 radius;
    u16 segmentCount, reserved32;
    void *segments[0];
} NodeData;

struct SceneNode {
    u32 packed[16];
    void *segmentBase;
    void **segment;
    SceneObject *owner;
    SceneNode *parent;
    SceneNode *sibling;
    SceneNode *children;
    SceneNode *previous;
    SceneNode *next;
    Vector3 translation;
    Vector3 rotation;
    Vector3 scale;
    u32 flags;
    NodeData *data;
    void **buffer;
    u32 reserved90;
    Basis transform;
    TransformedSphere *spheres;
    TransformedBox *boxes;
    u32 reservedDC;
};

extern ObjectWatch D_80095BE8;
extern s32 D_800BFDA8;
extern SceneObject *D_800BBA70[];

void scaled_rotation_q12(Vector3 *angles, Vector3 *scale, Basis *dest);
void diagonal_scale_basis(Vector3 *scale, Basis *dest);
void pack_basis(Basis *matrix, void *packed);
u32 length_int3(Vector3 *point);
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
void object_destroy(SceneObject *object);
void object_unparent(SceneObject *object);

#endif
