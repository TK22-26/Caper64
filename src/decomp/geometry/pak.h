#pragma once
#include "display.h"

namespace recovered::pak {
using namespace geometry;

constexpr auto font = global(0x8008661C);
constexpr auto company = global(0x80086E80);
constexpr auto game = global(0x80086E84);
constexpr auto game_name = global(0x80086E88);
constexpr auto extension = global(0x80086E98);
constexpr auto force_menu = global(0x80086EA8);
constexpr auto panels = global(0x80086EAC);
constexpr auto panel_count = global(0x80086EB0);
constexpr auto options = global(0x80086EB4);
constexpr auto option_count = global(0x80086EB8);
constexpr auto active_menu = global(0x80086EBC);
constexpr auto music_data = global(0x80086EA4);
constexpr auto music_handle = global(0x80086EA0);
constexpr auto frames_queued = global(0x80086EC4);
constexpr auto idle_ticks = global(0x80095280);
constexpr auto clock_ticks = global(0x800C02D0);
constexpr auto events = global(0x800C07C8);
constexpr auto viewport = global(0x800BFDB0);
constexpr auto assets = global(0x800C0D88);
constexpr auto previous_menu = global(0x80086EC0);
constexpr auto error_seen = global(0x80086EC8);
constexpr auto menu_mode = global(0x80086ECC);
constexpr auto last_error = global(0x80086ED0);
constexpr auto status_code = global(0x80086ED4);
constexpr auto save_header = global(0x80094E20);
constexpr auto handle = global(0x80094E30);
constexpr auto directory = global(0x80094E98);
constexpr auto filenames = global(0x80095098);
constexpr auto free_pages = global(0x80095278);
constexpr auto menu_result = global(0x8009527C);
constexpr auto startup_done = global(0x80095284);
constexpr auto input = global(0x800BFB50);
constexpr auto old_input = global(0x800BAFC0);

constexpr auto acquire = revision(0x80055A70,0x80055AC0);
constexpr auto release = revision(0x80055AD4,0x80055B24);
constexpr auto controller_queue = revision(0x80055958,0x800559A8);
constexpr auto connected = revision(0x80055964,0x800559B4);
constexpr auto pfs_init = revision(0x8007A150,0x8007A1B0);
constexpr auto pfs_free_bytes = revision(0x80079F40,0x80079FA0);
constexpr auto format_text = revision(0x800764D0,0x80076520);
constexpr auto read_pad = revision(0x800556FC,0x8005574C);
constexpr auto open_save = revision(0x80056FAC,0x80056FFC);
constexpr auto transfer = revision(0x800574B8,0x80057508);
constexpr auto play_sound = 0x80039E98;
constexpr auto dialog = 0x800502C8;
constexpr auto cancel = -6, changed = -8;
constexpr unsigned panel_stride = 32, option_stride = 92;

struct Menu : Calls {
    uint32_t stack;

    uint32_t init() const {
        call(controller_queue);
        call(pfs_init, cpu.r2, handle, 0);
        return cpu.r2;
    }

    void finish_probe(uint32_t result) const {
        call(release);
        call(connected, 0, 1);
        if (cpu.r2) mem.put32(status_code, result);
        else result = mem.u32(status_code);
        cpu.r2 = extend(result);
    }

    int32_t probe(uint32_t write, uint32_t create) const {
        const auto maker = mem.u16(company);
        const auto id = mem.u32(game);
        mem.put32(stack + 16, game_name);
        mem.put32(stack + 20, extension);
        mem.put32(stack + 24, 170);
        mem.put32(stack + 28, 3);
        mem.put32(stack + 32, save_header);
        call(open_save, write, create, maker, id);
        return int32_t(cpu.r2);
    }

    uint32_t prompt(unsigned id) const {
        call(dialog, id, 1);
        return cpu.r2;
    }
};

} // namespace recovered::pak
