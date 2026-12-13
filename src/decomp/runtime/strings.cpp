#include "bridge.hpp"

namespace recovered {
namespace {
// Strings are big-endian. The fast path reads four bytes at a time only
// when both pointers can reach a word boundary together.
unsigned prefix_length(uint32_t word) {
    for (unsigned i = 0; i < 4; ++i)
        if ((word & (0xff000000u >> (8*i))) == 0) return i;
    return 4;
}

void copy(Memory mem, recomp_context& state, bool limited) {
    uint32_t dest = state.r4, src = state.r5;
    uint32_t room = limited ? uint32_t(state.r6) : UINT32_MAX;
    state.r2 = extend(dest);
    const bool sameAlignment = ((src ^ dest) & 3) == 0;
    while (!sameAlignment || (dest & 3)) {
        if (limited) state.r3 = extend(-1u);
        if (!room--) return;
        const auto ch = mem.u8(src++);
        mem.put8(dest++,ch);
        if (!ch) return;
    }
    // A bounded copy stops at the terminator. It never pads the remainder.
    while (room >= 4) {
        const auto word = mem.u32(src);
        state.r3 = extend(word);
        switch (prefix_length(word)) {
            case 0: mem.put8(dest,0); return;
            case 1: mem.put16(dest,word >> 16); return;
            case 2: mem.put16(dest,word >> 16); mem.put8(dest+2,0); return;
            case 3: mem.put32(dest,word); return;
            default: mem.put32(dest,word); break;
        }
        src += 4;
        dest += 4;
        room -= 4;
    }
    state.r3 = extend(-1u);
    while (room--) {
        const auto ch = mem.u8(src++);
        mem.put8(dest++,ch);
        if (!ch) return;
    }
}
} // namespace

void copy_string(uint8_t* ram, recomp_context* c) { copy({ram,__func__},*c,false); }
void copy_string_limit(uint8_t* ram, recomp_context* c) { copy({ram,__func__},*c,true); }

void compare_strings(uint8_t* ram, recomp_context* c) {
    Memory mem{ram,__func__};
    uint32_t left = c->r4, right = c->r5;
    while ((left | right) & 3) {
        const auto a = mem.u8(left++);
        const auto b = mem.u8(right++);
        if (!a || a != b) {
            c->r2 = extend(a-b);
            c->r3 = !a;
            c->r4 = extend(left);
            c->r5 = extend(right);
            c->r6 = c->r2;
            return;
        }
    }
    // Preserve the actual subtraction. A host strcmp may return only a sign.
    for (;;) {
        const auto a = mem.u32(left);
        const auto b = mem.u32(right);
        const auto length = prefix_length(a);
        if (a != b || length < 4) {
            const auto mask = length >= 3 || a == b ? ~0u : ~0u << ((3-length)*8);
            c->r2 = extend((a&mask) - (b&mask));
            c->r3 = extend(a&mask);
            // This callback is used from the guest sort helper. Preserve the
            // consumed cursors and temporary values visible on its next call.
            c->r4 = extend(left+4);
            c->r5 = extend(right+4);
            c->r6 = mask==~0u ? c->r2 : extend(mask);
            c->r7 = extend(b);
            return;
        }
        left += 4;
        right += 4;
    }
}

void append_string(uint8_t* ram, recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t dest = c->r4;
    const uint32_t frame = uint32_t(c->r29) - 24;
    c->r29 = extend(frame);
    mem.put32(frame+20,c->r31);
    mem.put32(frame+16,c->r16);
    c->r16 = extend(dest);
    uint32_t end = dest;
    while ((end & 3) && mem.u8(end)) ++end;
    if (!(end & 3)) {
        for (;;) {
            const auto word = mem.u32(end);
            c->r3 = extend(word);
            c->r7 = 0xff0000;
            const unsigned length = prefix_length(word);
            if (length) c->r6 = extend(0xff000000);
            end += length;
            if (length != 4) break;
        }
    }
    c->r4 = extend(end);
    invoke(revision(0x8007fa30,0x8007fa90),ram,c);
    c->r2 = extend(dest);
    c->r31 = extend(mem.u32(frame+20));
    c->r16 = extend(mem.u32(frame+16));
    c->r29 = extend(frame+24);
}
} // namespace recovered
