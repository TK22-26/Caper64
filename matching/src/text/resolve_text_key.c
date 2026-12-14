#include "room_text.h"
#include "game_strings.h"
#include "resources.h"

void *resolve_text_key(RoomTextDirectory *directory, const char *name)
{
    u8 hash = resource_name_hash(name);
    s32 found = 0;
    RoomTextIndex *index = directory->index;
    u16 first = index->buckets[hash].first;
    u32 count = index->buckets[hash].count;
    RoomTextEntry *entries = index->entries;
    void *result = NULL;

    if (count) {
        RoomTextEntry *entry = (RoomTextEntry *)(first * sizeof(*entry) + (u32)entries);
        do {
            if (!compare_strings(entry->key, name)) {
                found = 1;
                result = (u8 *)directory + entry->offset;
            } else {
                entry++;
                count--;
            }
        } while (!found && count);
    }
    return result;
}
