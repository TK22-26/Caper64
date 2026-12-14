#include "geometry.h"
#include "game_strings.h"

MeshRecord52 *find_mesh_record_52(MeshIndex *index, const char *name)
{
    s32 found = 0;
    MeshRecord52 *result = NULL;
    u32 i = 0;
    MeshRecord52 *entry = index->records52;

    for (; !found && i < index->count52; entry++, i++) {
        if (!compare_strings(entry->name, name)) {
            found = 1;
            result = entry;
        }
    }
    return result;
}
