#include "resource_calls.hpp"

namespace recovered {
// A resource key is a zero-terminated sequence of unsigned bytes. Only
// the low eight bits select a bucket; the full rolling value feeds the next byte.
void resource_name_hash(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram,__func__};
    uint32_t cursor = uint32_t(ctx->r4);
    uint32_t hash = 0xAA;
    while (const uint8_t ch = mem.u8(cursor++)) {
        const uint32_t mixed = (hash << 1) + ((hash & 0xFFFF) >> 7);
        hash = ch ^ mixed;
        ctx->r3 = extend(mixed);
    }
    ctx->r2 = hash & 0xFF;
    ctx->r4 = extend(cursor);
    ctx->r5 = 0;
}

namespace {
struct Yay0Streams {
    uint32_t commands, links, literals;
    uint32_t mask = 0;
    unsigned remaining = 0;

    bool next_is_literal(Memory mem) {
        if (!remaining) {
            mask = mem.u32(commands);
            commands += 4;
            remaining = 32;
        }
        const bool literal = (mask >> 31) != 0;
        mask <<= 1;
        --remaining;
        return literal;
    }
};
}

// Contract of the cartridge routine: nonempty, well-formed stream with a
// writable destination of exactly the declared size. It never checks the magic.
void decode_yay0(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram,__func__};
    const uint32_t source = uint32_t(ctx->r4);
    uint32_t out = uint32_t(ctx->r5);
    const uint32_t end = out + mem.u32(source+4);
    Yay0Streams stream{source+16, source+mem.u32(source+8), source+mem.u32(source+12)};

    do {
        if (stream.next_is_literal(mem)) {
            mem.put8(out++, mem.u8(stream.literals++));
        } else {
            const uint16_t link = mem.u16(stream.links);
            stream.links += 2;
            const uint32_t distance = (link & 0xFFF) + 1;
            const unsigned length_code = link >> 12;
            unsigned count = length_code ? length_code+2 : mem.u8(stream.literals++)+18;
            // Forward copying is required when the run exceeds its distance.
            while (count--) {
                mem.put8(out, mem.u8(out-distance));
                ++out;
            }
        }
    } while (out != end);

    ctx->r4 = extend(stream.commands);
    ctx->r5 = extend(out);
    ctx->r6 = stream.remaining;
    ctx->r7 = extend(stream.links);
    ctx->r8 = extend(stream.mask);
    ctx->r24 = extend(end);
    ctx->r25 = extend(stream.literals);
}
} // namespace recovered
