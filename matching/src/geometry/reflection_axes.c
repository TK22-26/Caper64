#include "geometry.h"
#include "frame_buffers.h"

typedef struct {
    u8 color[4], copy[4];
    s8 x, y, z;
    u8 reserved[5];
} LookAtAxis;

/* Signed bytes can represent -1 exactly, but +1 saturates at 127. */
#define DIRECTION(v) ((v) * 128 < 127 ? (s32)((v) * 128) : 127)

void reflection_axes(void *dest, f32 eyeX, f32 eyeY, f32 eyeZ,
                     f32 atX, f32 atY, f32 atZ, f32 upX, f32 upY, f32 upZ)
{
    LookAtAxis *axes = dest;
    f32 dx = atX - eyeX;
    f32 dy = atY - eyeY;
    f32 dz = atZ - eyeZ;
    f32 rx, ry, rz;
    f32 scale;

    scale = -1.0 / sqrtf(dx * dx + dy * dy + dz * dz);
    dx *= scale;
    dy *= scale;
    dz *= scale;
    rx = upY * dz - upZ * dy;
    ry = upZ * dx - upX * dz;
    rz = upX * dy - upY * dx;
    scale = 1.0 / sqrtf(rx * rx + ry * ry + rz * rz);
    rx *= scale;
    ry *= scale;
    rz *= scale;
    upX = dy * rz - dz * ry;
    upY = dz * rx - dx * rz;
    upZ = dx * ry - dy * rx;
    scale = 1.0 / sqrtf(upX * upX + upY * upY + upZ * upZ);
    upX *= scale;
    upY *= scale;
    upZ *= scale;

    axes[0].x = DIRECTION(rx);
    axes[0].y = DIRECTION(ry);
    axes[0].z = DIRECTION(rz);
    axes[1].x = DIRECTION(upX);
    axes[1].y = DIRECTION(upY);
    axes[1].z = DIRECTION(upZ);

    axes[0].color[0] = 0;
    axes[0].color[1] = 0;
    axes[0].color[2] = 0;
    axes[0].color[3] = 0;
    axes[0].copy[0] = 0;
    axes[0].copy[1] = 0;
    axes[0].copy[2] = 0;
    axes[0].copy[3] = 0;
    axes[1].color[0] = 0;
    axes[1].color[1] = 128;
    axes[1].color[2] = 0;
    axes[1].color[3] = 0;
    axes[1].copy[0] = 0;
    axes[1].copy[1] = 128;
    axes[1].copy[2] = 0;
    axes[1].copy[3] = 0;
}
