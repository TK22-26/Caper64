#include "geometry.h"

void oriented_camera_pose_q12(void *camera, Vector3 *eye, Vector3 *target, Vector3 *hint)
{
    Basis *output = camera;
    f32 dx = target->x - eye->x;
    f32 dy = target->y - eye->y;
    f32 dz = target->z - eye->z;
    f32 rx, ry, rz;
    f32 ux, uy, uz;
    f32 scale;

    scale = -1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
    dx *= scale;
    dy *= scale;
    dz *= scale;
    rx = hint->y * dz - hint->z * dy;
    ry = hint->z * dx - hint->x * dz;
    rz = hint->x * dy - hint->y * dx;
    scale = 1.0f / sqrtf(rx * rx + ry * ry + rz * rz);
    rx *= scale;
    ry *= scale;
    rz *= scale;
    ux = dy * rz - dz * ry;
    uy = dz * rx - dx * rz;
    uz = dx * ry - dy * rx;
    scale = 1.0f / sqrtf(ux * ux + uy * uy + uz * uz);
    ux *= scale;
    uy *= scale;
    uz *= scale;

    /* Retail adds a positive half-unit bias even to negative components. */
    output->row[0][0] = rx * 4096 + 0.5f;
    output->row[1][0] = ry * 4096 + 0.5f;
    output->row[2][0] = rz * 4096 + 0.5f;
    output->row[0][1] = ux * 4096 + 0.5f;
    output->row[1][1] = uy * 4096 + 0.5f;
    output->row[2][1] = uz * 4096 + 0.5f;
    output->row[0][2] = dx * 4096 + 0.5f;
    output->row[1][2] = dy * 4096 + 0.5f;
    output->row[2][2] = dz * 4096 + 0.5f;
    output->row[0][3] = 0;
    output->row[1][3] = 0;
    output->row[2][3] = 0;
    output->row[3][0] = eye->x << 12;
    output->row[3][1] = eye->y << 12;
    output->row[3][2] = eye->z << 12;
}
