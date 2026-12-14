#include "screen_perspective.h"

s32 perspective_q12(Basis *projection, s32 fieldOfView, s32 aspect, s32 nearClip, s32 farClip)
{
    u8 reserved[8];
    s32 halfAngle = (fieldOfView & 0xFFE) >> 1;
    s32 cotangent = (gSinCosTableQ12[halfAngle].cosine << 12) / gSinCosTableQ12[halfAngle].sine;
    s32 sum = nearClip + farClip;
    u16 normalization;

    /* Same scratch space as the fixed point projection callers. */
    (void)reserved;
    projection->row[0][0] = (cotangent << 12) / aspect;
    projection->row[0][1] = 0;
    projection->row[0][2] = 0;
    projection->row[1][0] = 0;
    projection->row[0][3] = 0;
    projection->row[1][1] = cotangent;
    projection->row[1][2] = 0;
    projection->row[2][0] = 0;
    projection->row[2][1] = 0;
    projection->row[1][3] = 0;
    projection->row[2][2] = (sum << 12) / (nearClip - farClip);
    projection->row[2][3] = -4096;
    projection->row[3][0] = 0;
    projection->row[3][1] = 0;
    projection->row[3][2] = (nearClip * (farClip << 5) / (nearClip - farClip)) << 8;
    projection->row[3][3] = 0;

    if (sum <= 2) {
        normalization = 0xFFFF;
    } else {
        normalization = 131072 / sum;
        if (!normalization) {
            normalization = 1;
        }
    }
    return normalization;
}
