#ifndef CAPER_ROOM_CONTACT_H
#define CAPER_ROOM_CONTACT_H

#include "room_script.h"
#include "room_motion.h"

/* Select the first body's motion vector and collision weight from the
 * scripted actor's floor state. Return success only if the contact resolves.
 * The plain block keeps GCC 2.7's register allocation for both callers. */
#define RETURN_ON_MOVING_CONTACT(floor, pointA, pointB, motionB, \
                                 groundedMotion, groundedWeight, freeMotion, freeWeight) \
    { \
        if (floor) { \
            if (contact_resolve_ground_motion(pointA, groundedMotion, pointB, \
                                              motionB, groundedWeight)) { \
                return 1; \
            } \
        } else if (contact_resolve_ground_motion(pointA, freeMotion, pointB, \
                                                  motionB, freeWeight)) { \
            return 1; \
        } \
    }

#endif
