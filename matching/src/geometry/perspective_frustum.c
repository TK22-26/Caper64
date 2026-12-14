#include "common.h"

void pack_fixed_matrix(f32 matrix[4][4], void *dest);

s32 perspective_frustum(void *dest, f32 left, f32 right, f32 bottom, f32 top,
                        f32 nearClip, f32 farClip, f32 scale)
{
    f32 m[4][4];
    s32 i, j;
    u16 normalization;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (i == j) {
                m[i][j] = 1;
            } else {
                m[i][j] = 0;
            }
        }
    }
    m[0][0] = 2 * nearClip / (right - left);
    m[1][1] = 2 * nearClip / (top - bottom);
    m[2][0] = (right + left) / (right - left);
    m[2][1] = (top + bottom) / (top - bottom);
    m[2][2] = -(farClip + nearClip) / (farClip - nearClip);
    m[2][3] = -1;
    m[3][2] = -2 * farClip * nearClip / (farClip - nearClip);
    m[3][3] = 0;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            m[i][j] *= scale;
        }
    }
    pack_fixed_matrix(m, dest);
    if (nearClip + farClip <= 2.0) {
        normalization = 0xFFFF;
    } else {
        normalization = 131072.0 / (nearClip + farClip);
        if (!normalization) {
            normalization = 1;
        }
    }
    return normalization;
}
