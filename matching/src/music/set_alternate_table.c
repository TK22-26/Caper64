#include "sequence/bank.h"

void set_alternate_table(SequenceTable *table)
{
    D_800B069C = table;
}
