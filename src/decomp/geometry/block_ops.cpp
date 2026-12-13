#include "geometry.h"

namespace recovered {
using namespace geometry;
namespace {

// The copy cursor points at the first byte when moving forward, or one past
// the end when moving backward. Stage each burst before writing any of it.
struct CopyCursor {
    Memory mem;
    recomp_context& cpu;
    uint32_t source, destination, remaining;
    bool reverse;

    uint32_t offset(uint32_t width) const { return reverse ? 0u - width : 0; }
    void advance(uint32_t bytes) {
        source += reverse ? 0u - bytes : bytes;
        destination += reverse ? 0u - bytes : bytes;
        remaining -= bytes;
    }
    void bytes() {
        if (!remaining) return;
        cpu.r3 = extend(source + (reverse ? 0u - remaining - 1 : remaining));
        while (remaining) {
            const auto value = mem.u8(source + offset(1));
            mem.put8(destination + offset(1), value);
            advance(1);
        }
    }
    void align() {
        const auto padding = (reverse ? source : 0u - source) & 3;
        const auto byte = padding & 1, half = padding & 2;
        const auto half_offset = reverse ? 0u - padding : byte;
        uint8_t low = 0;
        int16_t pair = 0;
        if (byte) low = mem.u8(source + offset(1));
        if (half) pair = mem.s16(source + half_offset);
        if (padding == 3) cpu.r3 = extend(pair);
        if (byte) mem.put8(destination + offset(1), low);
        if (half) mem.put16(destination + half_offset, pair);
        advance(padding);
    }
    void words(unsigned count) {
        const auto distance = [this](unsigned i) { return reverse ? 0u - 4*(i+1) : 4*i; };
        uint32_t data[8];
        for (unsigned i = 0; i < count; ++i) data[i] = mem.u32(source + distance(i));
        if (count > 1) cpu.r3 = extend(data[1]);
        for (unsigned i = 0; i < count; ++i) mem.put32(destination + distance(i), data[i]);
        advance(4 * count);
    }
};

bool different_bytes(Memory mem, recomp_context& cpu, uint32_t a, uint32_t b, uint32_t count) {
    for (unsigned i = 0; i < count; ++i) {
        const auto left = mem.u8(a + i);
        cpu.r3 = mem.u8(b + i);
        if (left != cpu.r3) return true;
    }
    return false;
}

bool block_differs(Memory mem, recomp_context& cpu) {
    uint32_t a = cpu.r4, b = cpu.r5, size = cpu.r6;
    if (int32_t(size) <= 0) return false;
    if (size >= 16) {
        const bool paired = ((a ^ b) & 3) == 0;
        const auto prefix = (0u - b) & 3;
        if (prefix) {
            if (paired) {
                // Merge each partial prefix with the same low-order bits.
                const auto left = do_lwl(mem.ram, cpu.r3, 0, extend(a));
                cpu.r3 = do_lwl(mem.ram, cpu.r3, 0, extend(b));
                if (left != cpu.r3) return true;
            } else if (different_bytes(mem,cpu,a,b,prefix)) {
                return true;
            }
            a += prefix;
            b += prefix;
            size -= prefix;
        }
        while (size >= 4) {
            uint32_t word;
            if (paired) word = mem.u32(a);
            else {
                const auto high = do_lwl(mem.ram,0,0,extend(a));
                word = do_lwr(mem.ram,high,3,extend(a));
            }
            cpu.r3 = extend(mem.u32(b));
            if (word != uint32_t(cpu.r3)) return true;
            a += 4;
            b += 4;
            size -= 4;
        }
    }
    return different_bytes(mem,cpu,a,b,size);
}

} // namespace

void compare_memory_blocks(uint8_t* ram, recomp_context* ctx) {
    ctx->r2 = block_differs({ram, __func__}, *ctx);
}

void copy_memory_blocks(uint8_t* ram, recomp_context* ctx) {
    const uint32_t source = ctx->r4, destination = ctx->r5, size = ctx->r6;
    ctx->r2 = extend(destination);
    if (!size || source == destination) return;
    const bool backward = int32_t(destination) > int32_t(source)
                       && int32_t(destination) < int32_t(source + size);
    const auto end = backward ? size : 0;
    CopyCursor cursor{{ram, __func__}, *ctx, source + end, destination + end, size, backward};
    if (size >= 16 && ((source ^ destination) & 3) == 0) {
        ctx->r3 = cursor.destination & 3;
        cursor.align();
        while (cursor.remaining >= 32) cursor.words(8);
        if (cursor.remaining >= 16) cursor.words(4);
        while (cursor.remaining >= 4) cursor.words(1);
    }
    cursor.bytes();
}

} // namespace recovered
