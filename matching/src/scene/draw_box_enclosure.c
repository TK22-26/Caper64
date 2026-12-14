#include "enclosures.h"

void draw_box_enclosure(Vector3 *extent, Basis *transform, s32 red, s32 green, s32 blue) {
    EnclosureVertex *first = D_80095BF8;
    Basis local;

    /* Box corners always use the same colors, regardless of the supplied tint. */
    (void)red;
    (void)green;
    (void)blue;

    ENCLOSURE_VERTEX(-extent->x,  extent->y,  extent->z, 192,   0,   0);
    ENCLOSURE_VERTEX( extent->x,  extent->y,  extent->z, 192, 192,   0);
    ENCLOSURE_VERTEX(-extent->x, -extent->y,  extent->z, 192, 192,   0);
    ENCLOSURE_VERTEX( extent->x, -extent->y,  extent->z,   0, 192,   0);
    ENCLOSURE_VERTEX(-extent->x,  extent->y, -extent->z,   0,   0, 192);
    ENCLOSURE_VERTEX( extent->x,  extent->y, -extent->z,   0,   0, 192);
    ENCLOSURE_VERTEX(-extent->x, -extent->y, -extent->z,   0,   0, 192);
    ENCLOSURE_VERTEX( extent->x, -extent->y, -extent->z,   0,   0, 192);

    local = *transform;
    local.row[3][0] -= D_800BB978.row[3][0];
    local.row[3][1] -= D_800BB978.row[3][1];
    local.row[3][2] -= D_800BB978.row[3][2];
    SUBMIT_ENCLOSURE(first, &local);
}
