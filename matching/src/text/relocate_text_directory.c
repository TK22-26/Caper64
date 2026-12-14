#include "room_text.h"

void relocate_text_directory(RoomTextDirectory *directory)
{
    RoomTextIndex *index;
    RoomTextEntry *entries;
    u32 i;

    index = directory->index = (RoomTextIndex *)((u32)directory->index + (u32)directory);
    entries = index->entries = (RoomTextEntry *)((u32)index->entries + (u32)directory);
    for (i = 0; i < index->count; i++) {
        entries->key = (const char *)((u32)entries->key + (u32)directory);
        entries++;
    }
}
