#include "enclosures.h"

void draw_node_enclosures(SceneNode *node) {
    SphereEnclosure *sphere;
    TransformedSphere *worldSphere;
    BoxEnclosure *box;
    TransformedBox *worldBox;
    s32 i, count;

    count = node->data->counts.byShape.sphereCount;
    if (count) {
        sphere = node->data->spheres;
        worldSphere = node->spheres;
        for (i = 0; i < count; i++) {
            draw_sphere_enclosure(&worldSphere->center, sphere->radius, 128, 128, 128);
            sphere++;
            worldSphere++;
        }
    }
    count = node->data->counts.byShape.boxCount;
    if (count) {
        box = node->data->boxes;
        worldBox = node->boxes;
        for (i = 0; i < count; i++) {
            draw_box_enclosure(&box->extent, &worldBox->transform, 64, 64, 64);
            box++;
            worldBox++;
        }
    }
}
