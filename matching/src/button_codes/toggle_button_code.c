#include "game_controller.h"

void toggle_button_code(u32 index)
{
    gButtonCodeFlags[index] = !gButtonCodeFlags[index];
}
