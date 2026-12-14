#ifndef CAPER64_SDK_PFS_H
#define CAPER64_SDK_PFS_H

#include "sdk/controllers.h"

typedef struct {
    u32 repaired;
    u32 random;
    u64 serial[2];
    u16 device;
    u8 banks;
    u8 version;
    u16 checksum;
    u16 inverse;
} PakId;

typedef struct {
    s32 status;
    MessageQueue *queue;
    s32 port;
    u8 id[32];
    u8 label[32];
    s32 version;
    s32 entries;
    s32 table;
    s32 mirror;
    s32 directory;
    s32 firstPage;
    u8 banks;
    u8 bank;
} Pak;

typedef union {
    u16 code;
    struct {
        u8 bank;
        u8 page;
    } index;
} PakPage;

typedef struct {
    u32 game;
    u16 company;
    PakPage first;
    u8 status;
    u8 reserved;
    u16 checksum;
    u8 extension[4];
    u8 name[16];
} PakDirectoryEntry;

typedef struct {
    s32 size;
    u32 game;
    u16 company;
    u8 extension[4];
    u8 name[16];
} PakFileInfo;

typedef struct {
    PakPage pages[128];
} PakTable;

typedef struct {
    PakTable table;
    u8 bank;
    u8 groups[256];
} PakIndex;

typedef struct {
    u8 tx;
    u8 rx;
    u8 command;
    u8 typeLow;
    u8 typeHigh;
    u8 status;
} PakQuery;

enum {
    PAK_INITIALIZED = 1,
    PAK_CORRUPTED = 2,
    PAK_INVALID_ID = 4
};

enum {
    PAK_MISSING = 1,
    PAK_CHANGED = 2,
    PAK_INCONSISTENT = 3,
    PAK_TRANSFER_ERROR = 4,
    PAK_INVALID = 5,
    PAK_BAD_DATA = 6,
    PAK_FULL = 7,
    PAK_DIRECTORY_FULL = 8,
    PAK_FILE_EXISTS = 9,
    PAK_ID_ERROR = 10,
    PAK_WRONG_DEVICE = 11
};

enum {
    PAK_END = 1,
    PAK_FREE = 3,
    PAK_BLOCK_SIZE = 32,
    PAK_BLOCKS_PER_PAGE = 8,
    PAK_PAGE_SIZE = 256,
    PAK_PAGES_PER_BANK = 128,
    PAK_BANK_SELECT = 1024
};

extern PifBuffer D_800C0D90;
extern u8 D_80091BA4;
extern s32 D_80091BB0;

#define PAK_BUFFER D_800C0D90
#define PAK_PORT D_80091BB0
#define INODE_CACHE_BANK D_80091BA4

#define PAK_TRY(operation)        \
    do {                          \
        s32 error = (operation);  \
        if (error) {              \
            return error;         \
        }                         \
    } while (0)

static __inline__ void calculate_id_checksum(u16 *sum, u16 *inverse, const u16 *id)
{
    const u16 *end = id + 14;

    *sum = *inverse = 0;
    do {
        u16 word = *id++;
        *sum += word;
        *inverse += ~word;
    } while (id < end);
}

s32 compare_memory_blocks(const void *a, const void *b, s32 count);
void copy_memory_blocks(const void *src, void *dst, s32 count);

void prepare_controller_query(u8 command);
void parse_controller_reply(u8 *connected, PadStatus *status);
s32 pfs_read_block(MessageQueue *queue, s32 port, u16 address, void *block);
s32 pfs_write_block(MessageQueue *queue, s32 port, u16 address, const void *block, s32 force);
s32 pfs_select_bank(Pak *pak, u8 bank);
s32 pfs_probe_writable(Pak *pak);
s32 pfs_status(MessageQueue *queue, s32 port);
void pfs_pack_status(s32 port, u8 command);
void pfs_unpack_status(s32 port, PadStatus *status);
s32 pfs_load_id(Pak *pak);
s32 pfs_check_id(Pak *pak);
s32 pfs_id_checksum(const u16 *id, u16 *sum, u16 *inverse);
u16 pfs_sum(const u8 *bytes, s32 length);
s32 pfs_restore_id(Pak *pak, PakId *id);
s32 pfs_rebuild_id(Pak *pak, PakId *original, PakId *result);
s32 pfs_access_inode(Pak *pak, PakTable *table, u8 write, u8 bank);
s32 pfs_index_links(Pak *pak, PakIndex *index);
s32 pfs_count_links(Pak *pak, PakPage page, PakIndex *index);
s32 pfs_check_files(Pak *pak);
s32 pfs_find_file(Pak *pak, u16 company, u32 game, const u8 *name,
                  const u8 *extension, s32 *number);
s32 pfs_allocate_pages(Pak *pak, PakTable *table, s32 wanted, s32 *first, u8 bank,
                       s32 *allocated, s32 *last);
s32 pfs_release_pages(Pak *pak, PakTable *table, u8 page, u8 bank, PakPage *next);
s32 pfs_free_bytes(Pak *pak, s32 *available);
s32 pfs_allocate_file(Pak *pak, u16 company, u32 game, const u8 *name,
                      const u8 *extension, s32 size, s32 *number);
s32 pfs_file_count(Pak *pak, s32 *capacity, s32 *used);
s32 pfs_access_file(Pak *pak, s32 number, u8 write, s32 offset, s32 size, u8 *data);
s32 pfs_refresh(Pak *pak);
s32 pfs_initialize(MessageQueue *queue, Pak *pak, s32 port);
s32 rumble_initialize(MessageQueue *queue, Pak *pak, s32 port);
s32 transfer_pak_initialize(MessageQueue *queue, Pak *pak, s32 port);

#endif
