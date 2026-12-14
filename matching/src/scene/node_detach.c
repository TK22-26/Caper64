#include "common.h"
#include "scene_object.h"

void node_detach(SceneNode *node)
{
    SceneNode *current, *previous;

    while (node->children) {
        node_detach(node->children);
    }

    /* Remove this entry from the owner's flat list first. */
    if (node->previous) {
        node->previous->next = node->next;
    } else {
        node->owner->nodes = node->next;
    }
    if (node->next) {
        node->next->previous = node->previous;
    }

    /* The tree links are independent and singly linked. */
    if (node->parent) {
        current = node->parent->children;
    } else {
        current = node->owner->roots;
    }
    previous = NULL;
    while ((current != NULL) & (current != node)) {
        previous = current;
        current = previous->sibling;
    }
    if (current) {
        if (previous) {
            previous->sibling = node->sibling;
        } else if (node->parent) {
            node->parent->children = node->sibling;
        } else {
            node->owner->roots = node->sibling;
        }
    }
}
