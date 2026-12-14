#ifndef CAPER_ROOM_PAK_H
#define CAPER_ROOM_PAK_H

#include "game_controller.h"
#include "sdk/pfs.h"

typedef struct {
    s32 id;
    u32 flags;
    char name[16];
    void *resource;
    const char *label;
} PakPanel;

typedef struct {
    s32 visible, enabled, selected, highlighted;
    s32 id;
    s32 panel, x, y;
    s32 focusPanel, focusX, focusY;
    s32 slider, focusSlider, sliderY, sliderStart, sliderEnd;
    s32 value;
    s32 up, down, left, right;
    u32 flags;
    u32 timer;
} PakOption;

enum { PAK_HIDDEN = -1, PAK_VISIBLE = 0, PAK_ANY = 1 };
enum { PAK_RETRY = PAK_CHANGED, PAK_NEW = PAK_INVALID };

extern PakPanel *D_80086EAC;
extern u32 D_80086EB0;
extern PakOption *D_80086EB4;
extern u32 D_80086EB8;
extern s32 D_80086ED4;
extern s32 D_80086EA0;
extern void *D_80086EA4;
extern void *D_800C0D88;
extern Pak D_80094E30[];

PakPanel *find_pak_panel(s32 id);
PakOption *find_pak_option(s32 id, PakOption *options, u32 count, s32 visibility);
PakOption *visible_pak_option(s32 id);
PakOption *hidden_pak_option(s32 id);
s32 selected_pak_option(void);
s32 clear_pak_selection(void);
s32 pak_option_value(s32 id);
s32 initialize_pak_status(void);
s32 poll_pak_status(void);
void controller_lock_serial(void);
void controller_unlock_serial(void);
MessageQueue *controller_serial_queue(void);
s32 controller_detect_accessory(s32 port, s32 accessory);
s32 pfs_initialize(MessageQueue *queue, Pak *handle, s32 channel);

typedef struct {
    u16 magic;
    u8 slots, occupied;
    u16 slotSize, reserved06;
    u32 checksum;
} PakHeader;

enum {
    PAK_NO_DEVICE = -1, PAK_NO_ENTRIES = -2, PAK_CREATE_NOTE = -3,
    PAK_NEEDS_REPAIR = -4, PAK_NOTE_ERROR = -5, PAK_CANCEL = -6,
    PAK_NO_SPACE = -7, PAK_NOTE_CHANGED = -8, PAK_UNKNOWN_DEVICE = -9,
    PAK_OTHER_DEVICE = -10, PAK_UNSUPPORTED = -11, PAK_MAGIC = 0x8246,
    PAK_SLOT_BYTES = 170, PAK_SLOT_COUNT = 3
};

extern u16 D_80086E80;
extern u32 D_80086E84;
extern u8 D_80086E88[], D_80086E98[];
extern s32 D_80086EA8;
extern s32 D_80086EBC, D_80086EC0, D_80086EC4;
extern s32 D_80086EC8, D_80086ECC, D_80086ED0;
extern PakHeader D_80094E20;
extern s32 D_8009527C, D_80095280, D_80095284;
extern s32 D_800C02D0;

enum {
    MENU_START = -1, MENU_BACK = -2, MENU_MOVE = -3, MENU_TICK = -4,
    MENU_UP = 0, MENU_DOWN, MENU_LEFT, MENU_RIGHT
};

s32 navigate_menu_page(s32 start, s32 direction);
s32 read_menu_input(PadInput *current, PadInput *previous);
extern PakFileInfo D_80094E98[16];
extern char D_80095098[16][30], D_80095298[16][44];
extern s32 D_80095278;
extern PakOption D_800879C4[];
extern u32 D_80088150;

s32 refresh_pak_directory(void);
s32 format_to_string(char *destination, const char *format, ...);

extern s32 D_8008FEF0;
extern s32 D_80095B40, D_80095B44, D_80095B48;
extern Pak D_80095B50;
extern u16 D_80095BB8;
extern u32 D_80095BBC;
extern u8 D_80095BC0[16], D_80095BD0[4];

void resource_copy_bytes(const void *src, void *dst, u32 size);
s32 pak_find_file(s32 *used);
s32 pak_read_header(PakHeader *header);
s32 pak_read_slot(PakHeader *header, u32 slot, void *data);
void pak_check_filesystem(void);
s32 pak_open(s32 write, s32 create, u16 company, u32 game, u8 *name, u8 *extension,
             s32 slotSize, s32 count, PakHeader *header);
s32 pak_write_slot(PakHeader *header, s32 slot, void *data);
s32 resolve_pak_status(s32 status, s32 write, s32 create);
const char *show_pak_dialog(s32 dialog, s32 selection);
s32 request_pak_access(s32 flags);
s32 require_pak_save(void);
s32 open_pak_manager(s32 force);
s32 run_menu_pages(s32 mode);
s32 initialize_menu_page(void);
void release_menu_page(void);
void draw_menu_page(void);
s32 handle_menu_action(s32 action);

extern MessageQueue D_800C07C8;

#define OPEN_GAME_NOTE(write, create) \
    pak_open((write), (create), D_80086E80, D_80086E84, D_80086E88, D_80086E98, \
             PAK_SLOT_BYTES, PAK_SLOT_COUNT, &D_80094E20)

#endif
