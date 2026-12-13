#include "pak.h"

namespace recovered {
using namespace pak;
namespace {

// This UI identifies button labels by the addresses of shared strings.
constexpr auto retry = global(0x800871CC);
constexpr auto accept = global(0x800871D4);
constexpr auto manage = global(0x800871F4);
constexpr auto decline = global(0x80087218);
constexpr auto leave = global(0x8008723C);
constexpr auto dismiss = global(0x80087270);
constexpr auto again = global(0x8008728C);
constexpr auto repair = global(0x800872B0);
constexpr auto initialize = global(0x800872CC);
constexpr auto abort_load = global(0x800872F8);

bool needs_file(int status) {
    return status == -2 || status == -3 || status == -7;
}

struct Recovery : Menu {
    int32_t status;
    uint32_t write, create;

    int32_t report_change(int32_t result) const {
        if (result == changed) prompt(12);
        return result;
    }

    int32_t directory_prompt() const {
        const auto choice = prompt(status == -7 ? 1 : 0);
        cpu.r3 = extend(choice);
        if (choice == retry || choice == dismiss) return status;
        if (choice == leave) return cancel;
        if (choice != manage) return 0;

        const auto result = probe(write,create);
        if (result && !needs_file(result)) return result;
        call(0x8005138C, 1);
        cpu.r3 = 1;
        return cpu.r2 == 1 ? cancel : status;
    }

    int32_t repair_prompt() const {
        const auto choice = prompt(status == -4 ? 5 : 2);
        cpu.r3 = extend(choice);
        if (choice == decline) return cancel;
        if (choice != repair) return choice == again ? status : 0;

        mem.put32(stack + 556, status == -5);
        for (;;) {
            call(acquire);
            const auto result = init();
            if (mem.u32(stack + 556) && result == 10)
                call(revision(0x8007A420,0x8007A480), handle);
            call(release);
            int current = result == 2 ? changed : probe(write,0);
            if (!current) {
                prompt(3);
                current = probe(write,create);
            } else if (current == status) {
                const auto action = prompt(4);
                cpu.r3 = extend(action);
                if (action == dismiss) return current;
                if (action == decline) current = cancel;
            }
            report_change(current);
            if (current != status) return current;
        }
    }

    int32_t initialize_prompt() const {
        const auto choice = prompt(6);
        cpu.r3 = extend(choice);
        if (choice != initialize) return choice == again ? status : cancel;
        const auto pages = stack + 40;
        call(revision(0x80059830,0x80059880), pages, 512, 0);
        mem.put16(save_header, 0x8246);
        mem.put8(save_header + 2, 3);
        mem.put16(save_header + 4, 170);
        mem.put32(save_header + 8, 0);
        call(transfer, save_header, -1, pages);
        return report_change(int32_t(cpu.r2));
    }

    int32_t handle_result() const {
        if (status) mem.put32(error_seen, 1);
        if (status != -9) mem.put32(last_error, status);
        cpu.r3 = extend(uint32_t(status) + 11);
        switch (status) {
        case 0: return probe(write, create);
        case -9: return mem.s32(last_error);
        case -1: case -10: case -11: {
            const auto choice = prompt(status == -1 ? 8 : 7);
            cpu.r3 = extend(accept);
            return choice == accept ? report_change(probe(write,create)) : cancel;
        }
        case -2: case -7: return directory_prompt();
        case -4: case -5: return repair_prompt();
        case -3: return initialize_prompt();
        case changed: return status;
        default: return 0;
        }
    }
};

} // namespace

void resolve_pak_status(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 600, 560, 9};
    Recovery request{{{mem,*ctx},frame.base}, int32_t(ctx->r4), uint32_t(ctx->r5), uint32_t(ctx->r6)};
    ctx->r2 = extend(request.handle_result());
}

void request_pak_access(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 80, 40, 9};
    Menu menu{{mem,*ctx}, frame.base};
    const bool write = ctx->r4 & 4, create = !(ctx->r4 & 2), single = ctx->r4 & 1;
    for (;;) {
        const auto status = menu.probe(write,create);
        menu.call(0x80050B88, status, write, create);
        if (single) return;
        ctx->r3 = ctx->r2 && int32_t(ctx->r2) != cancel;
        if (!ctx->r3) return;
    }
}

void require_pak_save(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 72, 40, 6};
    Menu menu{{mem,*ctx}, frame.base};
    int32_t status;
    do {
        status = menu.probe(1,1);
        if (!status && !(mem.u8(save_header + 3) & 7)) status = -3;
        if (needs_file(status)) {
            if (menu.prompt(11) == abort_load) status = cancel;
        } else if (status) {
            menu.call(0x80050B88,status,1,1);
            status = int32_t(ctx->r2) == cancel ? cancel : -3;
        }
        ctx->r3 = status && status != cancel;
    } while (ctx->r3);
    ctx->r2 = extend(status);
}

void startup_pak_check(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 1};
    Menu menu{{mem,*ctx}, frame.base};
    menu.call(0x8003D5C4);
    menu.call(0x8004D460);
    mem.put32(startup_done,0);
    menu.call(connected,0,1);
    if (!ctx->r2) {
        menu.call(dialog,9,0);
        return;
    }
    menu.call(0x8005138C,0);
    if (ctx->r2 != 1) menu.call(0x800510EC,4);
    mem.put32(startup_done,1);
}

void open_pak_manager(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 2};
    Menu menu{{mem,*ctx}, frame.base};
    const uint32_t force = ctx->r4;
    // The six-byte pad record has a packed first word and a signed trailer.
    const auto first = do_lwl(ram, ctx->r2, 0, extend(input));
    const auto word = do_lwr(ram, first, 3, extend(input));
    ctx->r3 = extend(mem.s16(input + 4));
    do_swl(ram, 0, extend(old_input), word);
    do_swr(ram, 3, extend(old_input), word);
    mem.put16(old_input + 4, ctx->r3);
    menu.call(read_pad, input, old_input);
    mem.put32(menu_result, 0);
    menu.call(0x8004D7B0);
    if (force || (mem.u16(input) & 0x1000)) {
        const auto saved_menu = mem.u32(active_menu);
        mem.put32(force_menu, force);
        const auto saved_previous = mem.u32(previous_menu);
        mem.put32(menu_mode, 2);
        menu.call(0x8004FEF4, 2);
        if (saved_menu) {
            mem.put32(active_menu, saved_menu);
            mem.put32(previous_menu, saved_previous);
            menu.call(0x8004ECD8);
        }
    }
    ctx->r2 = extend(mem.u32(menu_result));
}

} // namespace recovered
