#include "common.h"
#include "sequence/bank.h"

void relocate_sequence_table(SequenceTable *source)
{
    s32 i;
    SequenceTable *table = source;
    u32 base = (u32)table;

    if (table->relocated & 1) {
        return;
    }
    if (!D_800B0698) {
        D_800B0698 = table;
    }
    table->relocated = 1;
    table->data = NULL;
    table->detail = (void *)(base + (u32)table->detail);
    for (i = 0; i < table->count; i++) {
        table->entries[i].stream = (u8 *)(base + (u32)table->entries[i].stream);
    }
}
