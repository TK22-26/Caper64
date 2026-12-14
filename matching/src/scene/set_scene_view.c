#include "common.h"
#include "scene_view.h"

void set_scene_view(Basis *camera)
{
    u32 i;

    if (camera) {
        gCameraBasis = *camera;
    } else {
        resource_identity_matrix(&gCameraBasis);
    }
    transpose_basis(&gCameraBasis, &gViewBasis);
    gViewBasis.row[3][0] = gCameraBasis.row[3][0];
    gViewBasis.row[3][1] = gCameraBasis.row[3][1];
    gViewBasis.row[3][2] = gCameraBasis.row[3][2];

    /* Each combination of the three low node flags selects a basis.
     * Only the rotation is used for these camera-facing parts. */
    gCameraFacingBases[1] = gCameraBasis;
    gCameraFacingBases[1].row[0][0] = 4096;
    gCameraFacingBases[1].row[0][1] = 0;
    gCameraFacingBases[1].row[0][2] = 0;
    gCameraFacingBases[1].row[1][0] = 0;
    gCameraFacingBases[1].row[1][1] = gCameraBasis.row[1][1];
    gCameraFacingBases[1].row[1][2] = -gCameraBasis.row[2][1];
    gCameraFacingBases[1].row[2][0] = 0;
    gCameraFacingBases[1].row[2][1] = gCameraBasis.row[2][1];
    gCameraFacingBases[1].row[2][2] = gCameraBasis.row[1][1];

    gCameraFacingBases[2].row[0][0] = gCameraBasis.row[0][0];
    gCameraFacingBases[2].row[0][1] = 0;
    gCameraFacingBases[2].row[0][2] = gCameraBasis.row[0][2];
    gCameraFacingBases[2].row[1][0] = 0;
    gCameraFacingBases[2].row[1][1] = 4096;
    gCameraFacingBases[2].row[1][2] = 0;
    gCameraFacingBases[2].row[2][0] = -gCameraBasis.row[0][2];
    gCameraFacingBases[2].row[2][1] = 0;
    gCameraFacingBases[2].row[2][2] = gCameraBasis.row[0][0];
    gCameraFacingBases[3] = gCameraBasis;
    resource_identity_matrix(&gCameraFacingBases[4]);
    gCameraFacingBases[5] = gCameraFacingBases[1];
    gCameraFacingBases[6] = gCameraFacingBases[2];
    gCameraFacingBases[7] = gCameraFacingBases[3];
    for (i = 0; i < 8; i++) {
        gCameraFacingBases[i].row[3][0] = 0;
        gCameraFacingBases[i].row[3][1] = 0;
        gCameraFacingBases[i].row[3][2] = 0;
        gCameraFacingBases[i].row[0][3] = 0;
        gCameraFacingBases[i].row[1][3] = 0;
        gCameraFacingBases[i].row[2][3] = 0;
    }
}
