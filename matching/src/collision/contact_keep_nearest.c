#include "common.h"
#include "contact.h"

s32 contact_keep_nearest(Vector3 *a, Vector3 *b, Vector3 *candidateA, Vector3 *candidateB)
{
    Vector3 current, candidate;

    current.x = b->x - a->x;
    current.y = b->y - a->y;
    current.z = b->z - a->z;
    candidate.x = candidateB->x - candidateA->x;
    candidate.y = candidateB->y - candidateA->y;
    candidate.z = candidateB->z - candidateA->z;
    square_components(&current, &current);
    square_components(&candidate, &candidate);
    if (candidate.x + candidate.y + candidate.z < current.x + current.y + current.z) {
        *a = *candidateA;
        *b = *candidateB;
        return 1;
    }
    return 0;
}
