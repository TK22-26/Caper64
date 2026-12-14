#include "heap.h"

typedef struct { u32 header; void *entries; } Catalog;
extern void resource_flush_catalog(Catalog *catalog);

void resource_close_catalog(Catalog *catalog)
{
    resource_flush_catalog(catalog);
    resource_deallocate(catalog->entries);
}
