#include "room_inventory.h"

extern void *D_800C02CC;
extern void *D_800BB4C0;
extern void *D_800B344C;

void release_inventory_art(void)
{
    if (D_800C02CC) {
        resource_deallocate(D_800C02CC);
        D_800C02CC = NULL;
    }
    if (D_800BB4C0) {
        resource_deallocate(D_800BB4C0);
        D_800BB4C0 = NULL;
    }
    if (D_800B344C) {
        resource_deallocate(D_800B344C);
        D_800B344C = NULL;
    }
}
