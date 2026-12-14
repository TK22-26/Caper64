#include "common.h"
#include "catalog.h"

void resource_relocate_display_list(ResourceCatalog *catalog, NodeData *node, DisplayCommand *command)
{
    s32 finished = 0;
    u32 texture = 0;

    while (!finished) {
        switch (*(u8 *)command) {
        case 0x01:  /* vertex buffer */
            command->second += (u32)node & MODEL_OFFSET;
            break;
        case 0xDF:  /* end display list */
            finished = 1;
            break;
        case 0xFD:  /* texture image */
            if (!(node->flags & 8)) {
                if (command->second & 0x80000000u) {
                    command->second = texture + (command->second & 0x7FFFFFFF);
                } else {
                    ResourceRecord *entry = (ResourceRecord *)((u8 *)catalog->secondaryRecords + command->second);
                    texture = ((u32)resource_load_secondary_record(catalog, entry) & MODEL_OFFSET) + 8;
                    command->second = texture;
                }
            }
            break;
        }
        command++;
    }
}
