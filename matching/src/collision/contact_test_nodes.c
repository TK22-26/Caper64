#include "common.h"
#include "contact.h"

#define BOX_CENTER(point, box) {                        \
    (point).x = (box)->transform.row[3][0] / 4096;      \
    (point).y = (box)->transform.row[3][1] / 4096;      \
    (point).z = (box)->transform.row[3][2] / 4096;      \
}

s32 contact_test_nodes(Vector3 *velocity, SceneNode *first, SceneNode *second, s32 *found,
                       Vector3 *a, Vector3 *b, Vector3 *motionA, Vector3 *motionB)
{
    Vector3 centerA, centerB, predicted;
    s32 countA, countB;
    TransformedSphere *sphereA, *sphereB;
    SphereEnclosure *shapeA, *shapeB;
    TransformedBox *boxA, *boxB;
    BoxEnclosure *boundsA, *boundsB;

    /* Stop at the first moving enclosure that hits. Compare every enclosure
     * of the second node to pick its nearest contact on that pass. */
    countA = first->data->counts.byShape.sphereCount;
    if (countA) {
        sphereA = first->spheres;
        shapeA = first->data->spheres;
        while (countA && !*found) {
            predicted.x = sphereA->center.x + sphereA->velocity.x / 4096;
            predicted.y = sphereA->center.y + sphereA->velocity.y / 4096;
            predicted.z = sphereA->center.z + sphereA->velocity.z / 4096;

            countB = second->data->counts.byShape.sphereCount;
            if (countB) {
                sphereB = second->spheres;
                shapeB = second->data->spheres;
                while (countB) {
                    if (contact_test_spheres(&predicted, &sphereB->center, shapeA->radius, shapeB->radius) &&
                        contact_nearest_sphere(&sphereA->center, &sphereB->center, shapeB->radius, found, a, b)) {
                        *motionA = sphereA->velocity;
                        *motionB = sphereB->velocity;
                    }
                    shapeB++;
                    sphereB++;
                    countB--;
                }
            }

            countB = second->data->counts.byShape.boxCount;
            if (countB) {
                boxB = second->boxes;
                boundsB = second->data->boxes;
                while (countB) {
                    BOX_CENTER(centerB, boxB);
                    if (contact_test_sphere_box(&predicted, &centerB, shapeA->radius,
                                                &boundsB->extent, &boxB->transform) &&
                        contact_nearest_box(&sphereA->center, &centerB, &boundsB->extent,
                                            &boxB->transform, found, a, b)) {
                        *motionA = sphereA->velocity;
                        *motionB = boxB->velocity;
                    }
                    boundsB++;
                    boxB++;
                    countB--;
                }
            }
            shapeA++;
            sphereA++;
            countA--;
        }
    }

    countA = first->data->counts.byShape.boxCount;
    if (countA) {
        boxA = first->boxes;
        boundsA = first->data->boxes;
        while (countA && !*found) {
            predicted.x = (boxA->transform.row[3][0] + boxA->velocity.x) / 4096;
            predicted.y = (boxA->transform.row[3][1] + boxA->velocity.y) / 4096;
            predicted.z = (boxA->transform.row[3][2] + boxA->velocity.z) / 4096;

            countB = second->data->counts.byShape.sphereCount;
            if (countB) {
                sphereB = second->spheres;
                shapeB = second->data->spheres;
                while (countB) {
                    if (contact_test_sphere_box(&sphereB->center, &predicted, shapeB->radius,
                                                &boundsA->extent, &boxA->transform)) {
                        BOX_CENTER(centerA, boxA);
                        if (contact_nearest_sphere(&centerA, &sphereB->center, shapeB->radius, found, a, b)) {
                            *motionA = boxA->velocity;
                            *motionB = sphereB->velocity;
                        }
                    }
                    shapeB++;
                    sphereB++;
                    countB--;
                }
            }

            countB = second->data->counts.byShape.boxCount;
            if (countB) {
                boxB = second->boxes;
                boundsB = second->data->boxes;
                while (countB) {
                    BOX_CENTER(centerB, boxB);
                    if (contact_test_boxes(&predicted, &centerB, &boundsA->extent, &boundsB->extent,
                                           &boxA->transform, &boxB->transform)) {
                        BOX_CENTER(centerA, boxA);
                        if (contact_nearest_box(&centerA, &centerB, &boundsB->extent,
                                                &boxB->transform, found, a, b)) {
                            *motionA = boxA->velocity;
                            *motionB = boxB->velocity;
                        }
                    }
                    boundsB++;
                    boxB++;
                    countB--;
                }
            }
            boundsA++;
            boxA++;
            countA--;
        }
    }
    return *found;
}
