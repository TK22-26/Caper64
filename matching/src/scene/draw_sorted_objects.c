#include "common.h"
#include "scene_query.h"
#include "catalog.h"
#include "enclosures.h"

void copy_with_translation(Vector3 *translation, u32 *src, RspMatrix *dest);
void emit_model_list(SceneNode *node, void *commands);

#define ENVIRONMENT(r, g, b) \
    EMIT(0xFB000000, ((u32)(r) << 24) | (((g) & 255) << 16) | (((b) & 255) << 8) | 255)
#define TINT(channel) (((u32)(channel) * light) >> 12)

#define BEGIN_OBJECT() { \
    u32 light = object->brightness; \
    if (light != 4096) { \
        r = D_800C15D0; \
        r = TINT(r); \
        g = D_800BAFEC; \
        g = TINT(g); \
        b = D_800BB0B1; \
        b = TINT(b); \
        ENVIRONMENT(r, g, b); \
        PIPE_SYNC(); \
    } \
}

#define DRAW_LAYER(slot) { \
    for (node = object->nodes; node; node = node->next) { \
        if ((node->flags & 0x10) && node->data->display[slot]) { \
            ModelList *list; \
            u32 orientation; \
            EMIT(0xDA380003, PHYSICAL(node->segmentBase)); \
            orientation = node->flags & 7; \
            if (orientation) { \
                EMIT(0xDA380001, PHYSICAL(facing + orientation)); \
            } \
            list = node->data->display[slot]; \
            drawn += list->header[0]; \
            emit_model_list(node, list->commands); \
        } \
    } \
    if (object->brightness != 4096) { \
        ENVIRONMENT(D_800C15D0, D_800BAFEC, D_800BB0B1); \
    } \
}

s32 draw_sorted_objects(void)
{
    Basis camera;
    Vector3 translation;
    RspMatrix *facing;
    SceneObject *object;
    SceneNode *node;
    s32 drawn = 0;
    s32 bucket;
    u32 i;
    u32 r, g, b;

    camera = D_800BB978;
    camera.row[3][0] = 0;
    camera.row[3][1] = 0;
    camera.row[3][2] = 0;
    pack_affine_matrix(&camera, D_800BBA20);
    EMIT(0xDA380005, PHYSICAL(D_800BBA20));
    D_800BBA20++;
    facing = D_800BBA20;
    for (i = 0; i < 8; i++) {
        pack_affine_matrix(&D_800BFBA0[i], D_800BBA20);
        D_800BBA20++;
    }

    /* Build the camera-relative matrices once in the first pass. Later
     * layers reuse the same slots even when walking in reverse order. */
    CLEAR_GEOMETRY(1);
    PIPE_SYNC();
    for (bucket = 47; bucket >= 0; bucket--) {
        for (object = D_800B31B8[bucket]; object; object = object->sortNext) {
            BEGIN_OBJECT();
            if (!object->transformsReady) {
                object_build_transforms(object);
            }
            for (node = object->nodes; node; node = node->next) {
                translation.x = node->transform.row[3][0] - D_800BB978.row[3][0];
                translation.y = node->transform.row[3][1] - D_800BB978.row[3][1];
                translation.z = node->transform.row[3][2] - D_800BB978.row[3][2];
                node->segmentBase = D_800BBA20;
                D_800BBA20++;
                copy_with_translation(&translation, node->packed, node->segmentBase);
            }
            DRAW_LAYER(2);
        }
    }
    SET_GEOMETRY(1);
    for (bucket = 0; bucket < 48; bucket++) {
        for (object = D_800B31B8[bucket]; object; object = object->sortNext) {
            BEGIN_OBJECT();
            DRAW_LAYER(0);
        }
    }

    if (D_8008FF00) {
        begin_enclosure_display();
        for (bucket = 0; bucket < 48; bucket++) {
            for (object = D_800B31B8[bucket]; object; object = object->sortNext) {
                object_update_motion(object);
                for (node = object->nodes; node; node = node->next) {
                    if (node->flags & 0x10) {
                        draw_node_enclosures(node);
                    }
                }
            }
        }
    }

    for (bucket = 0; bucket < 48; bucket++) {
        for (object = D_800B31B8[bucket]; object; object = object->sortNext) {
            BEGIN_OBJECT();
            DRAW_LAYER(1);
        }
    }
    for (bucket = 47; bucket >= 0; bucket--) {
        for (object = D_800B31B8[bucket]; object; object = object->sortNext) {
            BEGIN_OBJECT();
            DRAW_LAYER(3);
        }
    }
    return drawn;
}
