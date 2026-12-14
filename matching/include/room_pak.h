#ifndef CAPER_ROOM_PAK_H
#define CAPER_ROOM_PAK_H

#include "game_controller.h"
#include "resources.h"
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

extern PakPanel *gMenuPanels;
extern u32 gMenuPanelCount;
extern PakOption *gMenuOptions;
extern u32 gMenuOptionCount;
extern s32 gCachedPakStatus;
extern s32 gMenuPreviewMusicHandle;
extern void *gMenuPreviewSong;
extern Pak gMenuPak[];

PakPanel *find_pak_panel(s32 id);
PakOption *find_pak_option(s32 id, PakOption *options, u32 count, s32 visibility);
PakOption *visible_pak_option(s32 id);
PakOption *hidden_pak_option(s32 id);
s32 selected_pak_option(void);
s32 clear_pak_selection(void);
s32 pak_option_value(s32 id);
s32 initialize_pak_status(void);
s32 poll_pak_status(void);
s32 controller_detect_accessory(s32 port, s32 accessory);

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

extern u16 gGameNoteCompanyCode;
extern u32 gGameNoteGameCode;
extern u8 gGameNoteName[], gGameNoteExtension[];
extern s32 gPakManagerForced;
extern s32 gMenuPage, gMenuMode, gMenuPendingFrames;
extern s32 gPakAccessInterrupted, gMenuBlackFrames, gLastKnownPakOpenStatus;
extern PakHeader gGameNoteHeader;
extern s32 gPakManagerCanceled, gMenuIdleRetraces, gStartupPakCheckComplete;

enum {
    MENU_START = -1, MENU_BACK = -2, MENU_MOVE = -3, MENU_TICK = -4,
    MENU_UP = 0, MENU_DOWN, MENU_LEFT, MENU_RIGHT
};

s32 navigate_menu_page(s32 start, s32 direction);
s32 read_menu_input(PadInput *current, PadInput *previous);
extern PakFileInfo gPakDirectoryFiles[16];
extern char gPakDirectoryNames[16][30], gPakDirectoryRows[16][44];
extern s32 gPakFreePages;
extern PakOption gPakDirectoryOptions[];
extern u32 gPakDirectoryOptionCount;

s32 refresh_pak_directory(void);

extern s32 gPakSaveReady;
extern s32 gPakSlotSize, gPakSlotStride, gPakSlotCount;
extern Pak gSavePak;
extern u16 gPakNoteCompanyCode;
extern u32 gPakNoteGameCode;
extern u8 gPakNoteName[16], gPakNoteExtension[4];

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
void startup_pak_check(void);
s32 open_pak_manager(s32 force);
s32 open_title_menu(void);
void open_options_menu(void);
s32 run_menu_pages(s32 mode);
s32 initialize_menu_page(void);
void release_menu_page(void);
void draw_menu_page(void);
s32 handle_menu_action(s32 action);

#define OPEN_GAME_NOTE(write, create) \
    pak_open((write), (create), gGameNoteCompanyCode, gGameNoteGameCode, gGameNoteName, gGameNoteExtension, \
             PAK_SLOT_BYTES, PAK_SLOT_COUNT, &gGameNoteHeader)

void load_pak_font(void);

u32 decode_pak_name(u8 *src, u8 *dst, u32 capacity, s32 mask);

extern void *gPakFontTexture;
extern const char gPakYes[], gPakSkipSaveLoad[], gPakSkipSave[], gPakSkipLoad[], gPakReturnToOptions[];
extern s32 gMenuPreviewEffectHandle;

#endif
