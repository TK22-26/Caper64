#include "geometry.h"
#include "game_strings.h"

MeshRecord108 *find_mesh_record_108(MeshIndex *index, const char *name)
{
    s32 found = 0;
    MeshRecord108 *result = NULL;
    u32 i = 0;
    MeshRecord108 *entry = index->records108;

    for (; !found && i < index->count108; entry++, i++) {
        if (!compare_strings(entry->name, name)) {
            found = 1;
            result = entry;
        }
    }
    return result;
}
