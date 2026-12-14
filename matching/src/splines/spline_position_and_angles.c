#include "geometry.h"
#include "room_motion.h"

s16 heading_float(f32 x1, f32 z1, f32 x2, f32 z2);

void spline_position_and_angles(SplineCursor *cursor, Float3 *position, Vector3 *angles)
{
    Float3 ahead;
    Basis rotation;
    Vector3 delta;
    f32 t;

    sample_cubic_spline(cursor->spline, cursor->segment, cursor->parameter, position);
    if (angles) {
        /* Look ahead along a slow path to avoid unstable angles near a stop. */
        if (cursor->speed < 1.0) {
            t = cursor->direction > 0 ? cursor->parameter + 0.05f : cursor->parameter - 0.05f;
            sample_cubic_spline(cursor->spline, cursor->segment, t, &ahead);
        } else {
            ahead = *position;
        }
        angles->x = 0;
        angles->y = 0;
        angles->z = 0;
        if (cursor->yaw) {
            angles->y = -heading_float(-cursor->previous.z, cursor->previous.x, -ahead.z, ahead.x);
            if (cursor->yaw < 0) {
                angles->y += 2048;
            }
        }
        if (cursor->pitch) {
            delta.x = 0;
            delta.y = angles->y;
            delta.z = 0;
            euler_rotation_q12(&delta, &rotation);
            delta.x = (ahead.x - cursor->previous.x) * 4096;
            delta.y = (ahead.y - cursor->previous.y) * 4096;
            delta.z = (ahead.z - cursor->previous.z) * 4096;
            transform_wide_q12(&rotation, &delta, &delta);
            angles->x = -heading_integer(0, 0, delta.z, -delta.y);
            if (cursor->pitch < 0) {
                angles->x += 2048;
            }
        }
    }
    cursor->previous = *position;
}
