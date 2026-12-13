#include "display.h"

namespace recovered {
using namespace geometry;
namespace {

constexpr auto disable_interrupts = revision(0x8007C320, 0x8007C380);
constexpr auto restore_interrupts = revision(0x8007C390, 0x8007C3F0);
constexpr auto next_context = global(0x80091CC4);
constexpr auto pi_handles = global(0x80090690);
constexpr auto pi_status = 0xA4600010u;

void select_domain(Memory mem, uint32_t handle) {
    while (mem.u32(pi_status) & 3) {} // Wait for both PI DMA and direct I/O.
    const auto domain = mem.u8(handle + 9);
    const auto cached = mem.u32(pi_handles + 4 * domain);
    const auto type = mem.u8(handle + 4);
    if (mem.u8(cached + 4) == type) return;
    constexpr unsigned timing[] = {0x14,0x1C,0x20,0x18}; // latency, page, release, pulse
    const uint32_t registers = domain ? 0xA4600010u : 0xA4600000u;
    for (unsigned i = 0; i < 4; ++i) {
        const auto previous = mem.u8(cached + 5 + i);
        const auto requested = mem.u8(handle + 5 + i);
        if (requested != previous) mem.put32(registers + timing[i], requested);
    }
    for (unsigned i = 4; i <= 8; ++i) mem.put8(cached + i, mem.u8(handle + i));
}

uint32_t peripheral_address(Memory mem, recomp_context& cpu) {
    select_domain(mem, cpu.r4);
    const auto base = mem.u32(cpu.r4 + 12);
    cpu.r3 = extend(0xA0000000);
    return 0xA0000000u | base | uint32_t(cpu.r5);
}

} // namespace

void vi_schedule_retrace(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 3};
    Calls os{mem,*ctx};
    const uint32_t queue = ctx->r4, message = ctx->r5;
    const uint16_t interval = ctx->r6;
    os.call(disable_interrupts);
    const auto next = mem.u32(next_context);
    ctx->r3 = extend(next);
    mem.put32(next + 16, queue);
    mem.put32(next + 20, message);
    mem.put16(next + 2, interval);
    os.call(restore_interrupts, ctx->r2);
}

void vi_select_mode(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 1};
    Calls os{mem,*ctx};
    const uint32_t mode = ctx->r4;
    os.call(disable_interrupts);
    const auto next = mem.u32(next_context);
    mem.put32(next + 8, mode);
    ctx->r5 = extend(mem.u32(next + 8));
    mem.put16(next, 1);
    ctx->r3 = extend(mem.u32(ctx->r5 + 4));
    mem.put32(next + 12, ctx->r3);
    os.call(restore_interrupts, ctx->r2);
}

void vi_set_features(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 1};
    Calls os{mem,*ctx};
    const uint32_t features = ctx->r4;
    os.call(disable_interrupts);
    ctx->r6 = ctx->r2;
    // Each feature has independent enable and disable flags. If both are
    // supplied, process them in order so the disable request wins.
    constexpr uint32_t bits[] = {8,4,16}; // gamma, gamma dither, divot
    unsigned flag = 1;
    for (auto bit : bits) {
        if (features & flag) {
            const auto next = mem.u32(next_context);
            mem.put32(next + 12, mem.u32(next + 12) | bit);
        }
        if (features & (flag << 1)) {
            const auto next = mem.u32(next_context);
            mem.put32(next + 12, mem.u32(next + 12) & ~bit);
        }
        flag <<= 2;
    }
    // The dither filter overrides the anti-alias mode until it is disabled.
    constexpr unsigned filter = 0x10000, antialias = 0x300;
    if (features & 0x40) {
        const auto next = mem.u32(next_context);
        mem.put32(next + 12, (mem.u32(next + 12) | filter) & ~antialias);
    }
    if (features & 0x80) {
        const auto next = mem.u32(next_context);
        const auto control = mem.u32(next + 12) & ~filter;
        ctx->r5 = extend(mem.u32(next + 8));
        mem.put32(next + 12, control);
        mem.put32(next + 12, control | (mem.u32(ctx->r5 + 4) & antialias));
    }
    const auto next = mem.u32(next_context);
    ctx->r3 = extend(next);
    mem.put16(next, mem.u16(next) | 8);
    os.call(restore_interrupts, ctx->r6);
}

void vi_set_vertical_scale(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 0, 24, 1};
    Calls os{mem,*ctx};
    const auto scale = ctx->f12.fl;
    os.call(disable_interrupts);
    const auto next = mem.u32(next_context);
    const auto flags = mem.u16(next);
    mem.putf(next + 36, scale);
    ctx->r3 = flags | 4;
    mem.put16(next, ctx->r3);
    os.call(restore_interrupts, ctx->r2);
}

void vi_queue_framebuffer(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 1};
    Calls os{mem,*ctx};
    const uint32_t framebuffer = ctx->r4;
    os.call(disable_interrupts);
    const auto next = mem.u32(next_context);
    const auto flags = mem.u16(next);
    mem.put32(next + 4, framebuffer);
    ctx->r3 = flags | 16;
    mem.put16(next, ctx->r3);
    os.call(restore_interrupts, ctx->r2);
}

void pi_handle_read_word(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const auto at = peripheral_address(mem,*ctx);
    mem.put32(ctx->r6, mem.u32(at));
    ctx->r2 = 0;
}

void pi_handle_write_word(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const auto at = peripheral_address(mem,*ctx);
    mem.put32(at, ctx->r6);
    ctx->r2 = 0;
}


} // namespace recovered
