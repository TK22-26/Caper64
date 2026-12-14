#include "room_pak.h"
#include "scheduler.h"

#define PRESSED(button) ((current->buttons & (button)) && !(previous->buttons & (button)))

#define MOVE_SELECTION(direction) { \
    gMenuIdleRetraces = 0; \
    next = navigate_menu_page(id, (direction)); \
    if (next) { \
        clear_pak_selection(); \
        option = visible_pak_option(next); \
        if (option) { \
            option->selected = 1; \
            action = MENU_MOVE; \
        } \
    } \
}

s32 read_menu_input(PadInput *current, PadInput *previous)
{
    s32 action = 0;
    s32 id, next;
    PakOption *option;

    if (PRESSED(0x1000)) {
        gMenuIdleRetraces = 0;
        action = MENU_START;
        id = selected_pak_option();
        option = visible_pak_option(id);
        if (option && (option->flags & 1)) {
            action = id;
        }
    } else if (PRESSED(0x4000)) {
        gMenuIdleRetraces = 0;
        action = MENU_BACK;
    } else if (PRESSED(0x8000)) {
        gMenuIdleRetraces = 0;
        action = selected_pak_option();
        option = visible_pak_option(action);
        if (option && (option->flags & 0x81) == 1) {
            action = 0;
        }
    } else {
        id = selected_pak_option();
        option = visible_pak_option(id);
        if (option) {
            if (PRESSED(0x800) || (current->y > 64 && previous->y < 64)) {
                MOVE_SELECTION(MENU_UP);
            } else if (PRESSED(0x400) || (current->y < -64 && previous->y > -64)) {
                MOVE_SELECTION(MENU_DOWN);
            } else if (option->slider > 0) {
                /* Sliders repeat while held. The high bit marks a value change. */
                if ((current->buttons & 0x100) || current->x > 64) {
                    gMenuIdleRetraces = 0;
                    if (option->value < 100) {
                        option->value++;
                        action = selected_pak_option() - 0x80000000u;
                    }
                } else if ((current->buttons & 0x200) || current->x < -64) {
                    gMenuIdleRetraces = 0;
                    if (option->value > 0) {
                        option->value--;
                        action = selected_pak_option() - 0x80000000u;
                    }
                }
            } else if (PRESSED(0x100) || (current->x > 64 && previous->x < 64)) {
                MOVE_SELECTION(MENU_RIGHT);
            } else if (PRESSED(0x200) || (current->x < -64 && previous->x > -64)) {
                MOVE_SELECTION(MENU_LEFT);
            }
        }
    }
    if (!action && (gRetraceCounter & 3) == 3) {
        action = MENU_TICK;
    }
    return action;
}
