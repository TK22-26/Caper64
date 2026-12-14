#ifndef CAPER_ENCLOSURES_H
#define CAPER_ENCLOSURES_H

#include "frame_buffers.h"
#include "scene_object.h"
#include "scene_view.h"

typedef struct {
    s16 x, y, z;
    u16 flags;
    s16 s, t;
    u8 r, g, b, a;
} EnclosureVertex;

extern EnclosureVertex *gEnclosureVertexCursor, gEnclosureVertexBuffers[][3072];

void pack_affine_matrix(Basis *matrix, RspMatrix *packed);
void begin_enclosure_display(void);
void draw_sphere_enclosure(Vector3 *center, s32 radius, s32 red, s32 green, s32 blue);
void draw_box_enclosure(Vector3 *extent, Basis *transform, s32 red, s32 green, s32 blue);
void draw_node_enclosures(SceneNode *node);

#define ENCLOSURE_VERTEX(px, py, pz, red, green, blue) { \
    gEnclosureVertexCursor->x = (px); \
    gEnclosureVertexCursor->y = (py); \
    gEnclosureVertexCursor->z = (pz); \
    gEnclosureVertexCursor->flags = 0; \
    gEnclosureVertexCursor->s = gEnclosureVertexCursor->t = 0; \
    gEnclosureVertexCursor->r = (red); \
    gEnclosureVertexCursor->g = (green); \
    gEnclosureVertexCursor->b = (blue); \
    gEnclosureVertexCursor->a = 255; \
    gEnclosureVertexCursor++; \
}

/* The same twelve triangles are used for both types. */
#define ENCLOSURE_TRIANGLE(a, b, c) \
    EMIT(0x05000000 | ((a) << 17) | ((b) << 9) | ((c) << 1), 0)
#define SUBMIT_ENCLOSURE(first, transform) { \
    pack_affine_matrix((transform), gMatrixCursor); \
    EMIT(0xDA380003, PHYSICAL(gMatrixCursor)); \
    gMatrixCursor++; \
    PIPE_SYNC(); \
    EMIT(0x01008010, (u32)(first)); \
    ENCLOSURE_TRIANGLE(3, 1, 0); \
    ENCLOSURE_TRIANGLE(3, 0, 2); \
    ENCLOSURE_TRIANGLE(4, 5, 7); \
    ENCLOSURE_TRIANGLE(6, 4, 7); \
    ENCLOSURE_TRIANGLE(0, 1, 5); \
    ENCLOSURE_TRIANGLE(0, 5, 4); \
    ENCLOSURE_TRIANGLE(7, 3, 2); \
    ENCLOSURE_TRIANGLE(7, 2, 6); \
    ENCLOSURE_TRIANGLE(1, 3, 7); \
    ENCLOSURE_TRIANGLE(1, 7, 5); \
    ENCLOSURE_TRIANGLE(0, 4, 6); \
    ENCLOSURE_TRIANGLE(0, 6, 2); \
    PIPE_SYNC(); \
}

#endif
