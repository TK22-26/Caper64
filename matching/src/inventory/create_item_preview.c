#include "room_inventory.h"

ItemPreview *create_item_preview(void)
{
    ItemPreview *preview = object_create(gItemPreviewList, 13, (RoomUpdate)spin_selected_item,
                                         NULL, NULL, NULL, sizeof(ItemPreview) - sizeof(RoomActor));
    if (preview) {
        preview->item = -1;
        preview->actor.position.z = -70;
        preview->actor.angles.x = 512;
        preview->actor.angles.y = 0;
        preview->actor.angles.z = 19;
        return preview;
    }
    return NULL;
}
