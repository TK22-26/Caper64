#include "common.h"
#include "scene_view.h"

void set_scene_view(Basis *camera)
{
    u32 i;

    if (camera) {
        D_800C0960 = *camera;
    } else {
        resource_identity_matrix(&D_800C0960);
    }
    transpose_basis(&D_800C0960, &D_800BB978);
    D_800BB978.row[3][0] = D_800C0960.row[3][0];
    D_800BB978.row[3][1] = D_800C0960.row[3][1];
    D_800BB978.row[3][2] = D_800C0960.row[3][2];

    /* Each combination of the three low node flags selects a basis.
     * Only the rotation is used for these camera-facing parts. */
    D_800BFBA0[1] = D_800C0960;
    D_800BFBA0[1].row[0][0] = 4096;
    D_800BFBA0[1].row[0][1] = 0;
    D_800BFBA0[1].row[0][2] = 0;
    D_800BFBA0[1].row[1][0] = 0;
    D_800BFBA0[1].row[1][1] = D_800C0960.row[1][1];
    D_800BFBA0[1].row[1][2] = -D_800C0960.row[2][1];
    D_800BFBA0[1].row[2][0] = 0;
    D_800BFBA0[1].row[2][1] = D_800C0960.row[2][1];
    D_800BFBA0[1].row[2][2] = D_800C0960.row[1][1];

    D_800BFBA0[2].row[0][0] = D_800C0960.row[0][0];
    D_800BFBA0[2].row[0][1] = 0;
    D_800BFBA0[2].row[0][2] = D_800C0960.row[0][2];
    D_800BFBA0[2].row[1][0] = 0;
    D_800BFBA0[2].row[1][1] = 4096;
    D_800BFBA0[2].row[1][2] = 0;
    D_800BFBA0[2].row[2][0] = -D_800C0960.row[0][2];
    D_800BFBA0[2].row[2][1] = 0;
    D_800BFBA0[2].row[2][2] = D_800C0960.row[0][0];
    D_800BFBA0[3] = D_800C0960;
    resource_identity_matrix(&D_800BFBA0[4]);
    D_800BFBA0[5] = D_800BFBA0[1];
    D_800BFBA0[6] = D_800BFBA0[2];
    D_800BFBA0[7] = D_800BFBA0[3];
    for (i = 0; i < 8; i++) {
        D_800BFBA0[i].row[3][0] = 0;
        D_800BFBA0[i].row[3][1] = 0;
        D_800BFBA0[i].row[3][2] = 0;
        D_800BFBA0[i].row[0][3] = 0;
        D_800BFBA0[i].row[1][3] = 0;
        D_800BFBA0[i].row[2][3] = 0;
    }
}
