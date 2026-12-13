#include "pak.h"

namespace recovered {
using namespace pak;
namespace {

constexpr auto title = global(0x8008717C);
constexpr auto yes = global(0x800872CC);
constexpr auto read_save = revision(0x80057378,0x800573C8);
constexpr auto saved_game = global(0x800C09A0);
constexpr auto time_text = global(0x80095558);
constexpr auto mode = global(0x80086ED8);
constexpr auto saved_mode = global(0x80095290);
constexpr auto effects = global(0x80086EDC);
constexpr auto music = global(0x80086EE0);
constexpr auto saved_effects = global(0x80095288);
constexpr auto saved_music = global(0x8009528C);
constexpr auto set_volume = revision(0x80069B64,0x80069BB4);
constexpr auto playing = revision(0x8006A1A8,0x8006A1F8);
constexpr auto select_sound = 0xD1, back_sound = 0xD2;

struct Actions : Menu {
    uint32_t page;

    void play(unsigned sound) const { call(play_sound, 0, sound, 0, unit); }
    uint32_t transition(uint32_t next, unsigned sound) const {
        play(sound);
        return next;
    }

    // These dialog captions are copied into the shared, mutable menu buffer.
    void caption(uint32_t source, unsigned size) const {
        unsigned i = 0;
        for (; i + 4 <= size; i += 4) {
            const auto word = mem.u32(source + i);
            if (i == 36) cpu.r3 = extend(word);
            mem.put32(title + i, word);
        }
        if (i + 2 <= size) {
            const auto half = mem.s16(source + i);
            if (size == 46) cpu.r5 = extend(half);
            else cpu.r3 = extend(half);
            mem.put16(title + i, half);
            i += 2;
        }
        if (i < size) {
            const auto last = mem.s8(source + i);
            if (size == 31) cpu.r3 = extend(last);
            mem.put8(title + i, last);
        }
    }

    uint32_t directory_input(int event) const {
        cpu.r3 = extend(uint32_t(event) + 4);
        if (event == -3) return page;
        if (event == -4) {
            call(0x8004D858);
            if (!cpu.r2) return page;
            call(0x800510EC, 3);
            cpu.r3 = extend(cancel);
            if (int32_t(cpu.r2) == cancel) {
                mem.put32(menu_result, 1);
                return 0;
            }
            if (mem.u32(force_menu)) return 0;
            call(0x8004D8F4);
            return page;
        }
        if (event < 4 || event > 19) return 0;
        call(0x8004D670, event);
        const uint32_t selected = cpu.r2;
        if (!selected) return page;

        mem.put32(error_seen, 0);
        caption(global(0x80093720), 23);
        play(select_sound);
        const auto choice = prompt(10);
        call(0x800510EC, 7);
        const int32_t status = ctx_result();
        if (status || mem.u32(error_seen)) {
            play(back_sound);
            if (status == cancel) mem.put32(menu_result, 1);
            return 0;
        }
        if (choice != yes) return transition(page, back_sound);
        cpu.r4 = 0;
        cpu.r5 = back_sound;
        cpu.r6 = 0;
        call(acquire);
        const auto note = directory + mem.u32(selected + 64) * 32;
        const auto maker = mem.u16(note + 8);
        const auto id = mem.u32(note + 4);
        cpu.r3 = extend(directory + 10);
        mem.put32(stack + 16, note + 10);
        call(revision(0x80079580,0x800795E0), handle, maker, id, note + 14);
        const auto deleted = !cpu.r2;
        call(release);
        if (!deleted) return transition(page, back_sound);
        play(select_sound);
        call(0x8004D8F4);
        return page;
    }

    int32_t ctx_result() const { return int32_t(cpu.r2); }

    void start_game(bool restore) const {
        mem.put32(global(0x800BB0B4), restore);
        mem.put32(global(0x800BFB88), 1);
        mem.put32(global(0x800BBB0C), 1);
        if (!restore) mem.put32(global(0x800BB0E8), 1);
    }

    uint32_t main_input(int event) const {
        const bool paused = page == 5;
        cpu.r4 = extend(uint32_t(event) + 4);
        switch (event) {
        case -4: return page;
        case -3:
            call(0x8004D670,62);
            if (cpu.r2) mem.put32(cpu.r2 + 88, 0x80000000);
            return page;
        case 57:
            if (paused) {
                call(0x800510EC,4);
                return transition(cpu.r2 ? page : 7, select_sound);
            }
            call(0x800511E4);
            return cpu.r2 ? transition(page, back_sound) : transition(6, select_sound);
        case 58: {
            play(select_sound);
            const auto fx = mem.u32(effects);
            cpu.r3 = extend(mem.u32(music));
            mem.put32(saved_effects, fx);
            mem.put32(saved_music, cpu.r3);
            return 8;
        }
        case 59: {
            const auto next = mem.u32(mode) + 9;
            play(select_sound);
            mem.put32(saved_mode, mem.u32(mode));
            return next;
        }
        case 60:
            mem.put32(global(0x800BB004),1);
            return transition(0, select_sound);
        case 61:
            if (paused) {
                play(select_sound);
                caption(global(0x80093738),31);
                call(dialog,10,0);
                cpu.r3 = extend(yes);
                if (uint32_t(cpu.r2) != yes) return transition(page, back_sound);
                play(select_sound);
                start_game(false);
                return 0;
            }
            break;
        }
        return transition(paused ? 0 : 3, back_sound);
    }

    void set_header() const {
        mem.put16(save_header,0x8246);
        mem.put8(save_header + 2,3);
        mem.put16(save_header + 4,170);
        mem.put32(save_header + 8,0);
    }

    void show_slot(bool saving) const {
        call(0x8004D6C8);
        const auto index = uint32_t(cpu.r2) - 84;
        if (saving) cpu.r3 = extend(index);
        int slot = -2;
        if (index < 6 && (saving || !(index & 1))) {
            const auto bit = index / 2;
            if (mem.u8(save_header + 3) & (1u << bit)) slot = int(bit);
        }
        call(read_save, save_header, slot, stack + 24);
        int chapter = -1;
        if (!cpu.r2) {
            const auto minutes = mem.u32(stack + 28) / 60;
            chapter = mem.s32(stack + 24);
            cpu.r3 = extend(0x88888889);
            call(format_text, time_text, global(0x80093758), minutes / 60, minutes % 60);
        } else {
            mem.put8(time_text, 0);
        }
        for (int i = 0; i < 4; ++i) {
            call(0x8004D670,90+i);
            if (cpu.r2) mem.put32(cpu.r2 + 12,i == chapter);
        }
    }

    uint32_t check_directory(bool saving) const {
        call(0x8004D858);
        if (!cpu.r2) return page;
        if (saving) call(0x800510EC,4);
        else call(0x800511E4);
        cpu.r3 = extend(cancel);
        if (ctx_result() == cancel) return saving ? 5 : 4;
        call(0x8004D7B0);
        show_slot(saving);
        return page;
    }

    uint32_t report_failure(int status, bool write) const {
        play(back_sound);
        if (status == changed) {
            prompt(write ? 13 : 14);
            return transition(page,back_sound);
        }
        call(0x800510EC,0);
        cpu.r3 = extend(cancel);
        return ctx_result() == cancel ? page - 2 : page;
    }

    uint32_t load_slot(unsigned slot, bool saving, int status) const {
        if (!mem.u32(error_seen)) {
            call(read_save, save_header, slot, saved_game);
            cpu.r4 = 0;
            if (!cpu.r2) {
                if (saving) {
                    play(select_sound);
                    const bool failed = mem.u32(error_seen) != 0;
                    cpu.r6 = extend(global(0x80093764));
                    caption(cpu.r6,31);
                    if (failed) return transition(page, back_sound);
                    const auto answer = prompt(10);
                    cpu.r3 = extend(yes);
                    if (answer != yes) return transition(page,back_sound);
                    if (mem.u32(error_seen)) return report_failure(status,false);
                    call(read_save, save_header, slot, saved_game);
                    cpu.r4 = 0;
                    if (cpu.r2) return report_failure(ctx_result(),false);
                }
                call(0x8003EE00);
                start_game(true);
                return transition(0,select_sound);
            }
            status = ctx_result();
        }
        if (saving) {
            play(back_sound);
            call(0x800510EC,0);
            return page;
        }
        return report_failure(status,false);
    }

    uint32_t write_slot(unsigned slot) const {
        call(read_save, save_header, slot, saved_game);
        int status = ctx_result();
        if (!status) play(select_sound);
        constexpr auto message = global(0x80093784);
        caption(message,46);
        cpu.r6 = extend(message + 32);
        cpu.r7 = extend(title + 32);
        if (mem.u32(error_seen)) return transition(page,back_sound);
        cpu.r4 = 10;
        if (!status) {
            const auto answer = prompt(10);
            cpu.r3 = extend(yes);
            cpu.r4 = 0;
            if (answer != yes) return transition(page,back_sound);
        }
        call(0x8003F020);
        cpu.r3 = extend(mem.u32(error_seen));
        if (!cpu.r3) {
            call(transfer, save_header, slot, cpu.r2);
            status = ctx_result();
            if (!status) return transition(5, select_sound);
        }
        return report_failure(status,true);
    }

    uint32_t file_input(int event, bool saving) const {
        mem.put32(error_seen, 0);
        int status = 0;
        if (event >= 84 && event <= 89 && (saving || !(event & 1))) {
            if (saving) call(0x800510EC,4);
            else call(0x800511E4);
            status = ctx_result();
            if (status) event = status == cancel ? -2 : -3;
        }
        set_header();
        if (saving) cpu.r4 = extend(uint32_t(event) + 4);
        if (event == -4) return check_directory(saving);
        if (event == -3) {
            show_slot(saving);
            return page;
        }
        if (event == -2) return transition(page - 2, back_sound);
        if (event < 84 || event > 89) return saving ? transition(0,back_sound) : page;
        const unsigned slot = (event - 84) / 2;
        if (event & 1) return saving ? write_slot(slot) : page;
        return load_slot(slot,saving,status);
    }

    uint32_t parent_page() const {
        return mem.u32(previous_menu) == 1 ? 4 : 5;
    }

    void restore_volume() const {
        const auto score = mem.u32(saved_music);
        cpu.r3 = extend(mem.u32(saved_effects));
        mem.put32(effects, cpu.r3);
        mem.put32(music, score);
        call(set_volume, 2, score * 327);
        call(set_volume, 1, mem.u32(effects) * 327);
    }

    uint32_t audio_input(int event) const {
        constexpr auto sound_channel = global(0x80086E9C);
        constexpr auto song_channel = global(0x80086EA0);
        constexpr auto sample = global(0x80086EA4);
        switch (uint32_t(event)) {
        case -1u:
            cpu.r3 = extend(mem.u32(previous_menu));
            if (cpu.r3 == 1) return page;
            restore_volume();
            return transition(0, back_sound);
        case -2u:
            restore_volume();
            return transition(parent_page(),back_sound);
        case 76: case 77:
            return transition(parent_page(),back_sound);
        case 0x8000004C: {
            call(0x8004D76C,76);
            const uint32_t level = cpu.r2;
            mem.put32(music,level);
            call(set_volume,2,level * 327);
            if (mem.u32(sample)) {
                call(playing,mem.u32(song_channel));
                if (!cpu.r2) {
                    call(revision(0x80069B90,0x80069BE0),mem.u32(sample));
                    mem.put32(song_channel,cpu.r2);
                }
            }
            return page;
        }
        case 0x8000004D: {
            call(0x8004D76C,77);
            const uint32_t level = cpu.r2;
            mem.put32(effects,level);
            call(set_volume,1,level * 327);
            call(playing,mem.u32(sound_channel));
            if (!cpu.r2) {
                play(0x72);
                mem.put32(sound_channel,cpu.r2);
            }
            return page;
        }
        default: return page;
        }
    }

    uint32_t mode_input(int event) const {
        if (event == -4) return page;
        if (event == -3) {
            call(0x8004D6C8);
            const int option = ctx_result();
            if (option != 108 && option != 109) return page;
            const int32_t next = mem.u32(mode) + (option == 108 ? 1 : -1);
            mem.put32(mode,next);
            if (option == 108 && next >= 2) mem.put32(mode,0);
            if (option == 109 && next < 0) mem.put32(mode,1);
            call(0x8004D71C);
            return mem.u32(mode) + 9;
        }
        if (event == -2) {
            const auto next = parent_page();
            cpu.r3 = extend(mem.u32(saved_mode));
            mem.put32(mode,cpu.r3);
            return transition(next, back_sound);
        }
        if (event >= 107 && event <= 109) return transition(parent_page(),select_sound);
        cpu.r3 = extend(mem.u32(previous_menu));
        if (cpu.r3 == 1) return page;
        mem.put32(mode,mem.u32(saved_mode));
        return transition(0,back_sound);
    }

    uint32_t respond(int event) const {
        cpu.r3 = extend(page - 1);
        switch (page) {
        case 1: return directory_input(event);
        case 2: return event == 47 ? transition(3,select_sound) : page;
        case 3:
            if (event == 44) return transition(4, select_sound);
            if (event == 45) {
                play(select_sound);
                mem.put32(global(0x800B327C),1);
                return 0;
            }
            return page;
        case 4: case 5: return main_input(event);
        case 6: case 7: return file_input(event,page == 7);
        case 8: return audio_input(event);
        case 9: case 10: return mode_input(event);
        default: return 0;
        }
    }
};

} // namespace

void handle_menu_action(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem,*ctx,560,536,5};
    Actions action{{{mem,*ctx},frame.base},mem.u32(active_menu)};
    ctx->r2 = extend(action.respond(int32_t(ctx->r4)));
}

} // namespace recovered
