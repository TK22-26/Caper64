#include "room_inventory.h"

void restore_inventory_snapshot(void)
{
    D_800C0BA4 = D_800BB770;
    D_800B3310 = D_800BB4EC;
    if (D_800B595C) {
        resource_copy_bytes(D_800B587C, D_800B595C, D_800B3310);
    }
}
