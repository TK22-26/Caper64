#include "enclosures.h"

void draw_sphere_enclosure(Vector3 *center, s32 radius, s32 red, s32 green, s32 blue) {
    EnclosureVertex *first = gEnclosureVertexCursor;
    Basis transform;
    u8 r = red;
    u8 b = blue;

    /* A sphere is shown as a cube with half-edges equal to the radius.
     * Two color channels advance once per corner and wrap at 256. */
#define SPHERE_CORNER(x, y, z) { \
    ENCLOSURE_VERTEX(x, y, z, r, green, b); \
    r += 16; \
    b += 32; \
}
    SPHERE_CORNER(-radius,  radius,  radius);
    SPHERE_CORNER( radius,  radius,  radius);
    SPHERE_CORNER(-radius, -radius,  radius);
    SPHERE_CORNER( radius, -radius,  radius);
    SPHERE_CORNER(-radius,  radius, -radius);
    SPHERE_CORNER( radius,  radius, -radius);
    SPHERE_CORNER(-radius, -radius, -radius);
    SPHERE_CORNER( radius, -radius, -radius);
#undef SPHERE_CORNER

    resource_identity_matrix(&transform);
    transform.row[3][0] = (center->x << 12) - gViewBasis.row[3][0];
    transform.row[3][1] = (center->y << 12) - gViewBasis.row[3][1];
    transform.row[3][2] = (center->z << 12) - gViewBasis.row[3][2];
    SUBMIT_ENCLOSURE(first, &transform);
}
