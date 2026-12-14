#ifndef CAPER_SCENE_TYPES_H
#define CAPER_SCENE_TYPES_H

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
    u32 creationSerial;
    s32 type;
    s32 id;
    Vector3 position;
    Vector3 velocity;
    Vector3 angles;
    Vector3 scale;
    u32 radius;
    s32 hidden;
    u32 transformsReady;
    u32 motionReady;
    s32 paused;
    SceneNode *roots;
    SceneNode *nodes;
    /* Ownership, group membership and updates have independent links. */
    SceneObject **list;
    SceneObject *listPrevious;
    SceneObject *listNext;
    SceneObject *groupPrevious;
    SceneObject *groupNext;
    SceneObject *parent;
    SceneObject *previousSibling;
    SceneObject *nextSibling;
    SceneObject *children;
    SceneObject *updatePrevious;
    SceneObject *updateNext;
    /* A script search can build a temporary chain independently of sorting. */
    SceneObject *matchNext;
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
    /* Row three holds the joint position in world space, in Q12 units. */
    Basis transform;
    TransformedSphere *spheres;
    TransformedBox *boxes;
    u32 reservedDC;
};

typedef struct {
    u32 jointCount;
    s32 joints[0];
} ModelTree;

typedef struct {
    u16 count, size;
    u8 data[0];
} FrameCommands;

typedef struct {
    u32 frameCount, reserved;
    FrameCommands frames[0];
} AnimationClip;

typedef char SceneObjectSizeCheck[sizeof(SceneObject) == 0xA4 ? 1 : -1];
typedef char SceneNodeSizeCheck[sizeof(SceneNode) == 0xE0 ? 1 : -1];

#endif
