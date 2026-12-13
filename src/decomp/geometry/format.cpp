#include "display.h"

namespace recovered {
using namespace geometry;
namespace {

// The callback formatter works on an N64 va_list in guest memory. The
// conversion descriptor stores a prefix, two digit spans and three runs of
// zeroes so padding does not have to be materialized in the scratch buffer.
struct Conversion {
    uint32_t base;
    uint32_t digits() const { return base + 8; }
    uint32_t prefix() const { return base + 12; }
    uint32_t precision() const { return base + 36; }
    uint32_t width() const { return base + 40; }
    uint32_t count() const { return base + 44; }
    uint32_t flags() const { return base + 48; }
    uint32_t modifier() const { return base + 52; }
};

constexpr auto strchr_entry = revision(0x80076440,0x80076490);
constexpr auto strlen_entry = revision(0x80076480,0x800764D0);
constexpr auto integer_entry = revision(0x8007E800,0x8007E860);
constexpr auto float_entry = revision(0x8007EA50,0x8007EAB0);
constexpr auto convert_entry = revision(0x8007D2E0,0x8007D340);
constexpr unsigned left_align = 4;

struct Arguments {
    Memory mem;
    uint32_t cursor;
    uint32_t reserve(unsigned bytes) const {
        const uint32_t at = (mem.u32(cursor) + bytes - 1) & (0u - bytes);
        mem.put32(cursor, at + bytes);
        return at;
    }
    uint32_t word() const { return mem.u32(reserve(4)); }
};

struct Field : Calls {
    Conversion spec;
    Arguments args;
    uint32_t scratch;

    void add(uint8_t c) const {
        const auto length = mem.u32(spec.prefix());
        mem.put32(spec.prefix(), length + 1);
        mem.put8(scratch + length, c);
    }

    void sign(bool negative) const {
        if (negative) {
            add('-');
            cpu.r3 = '-';
            return;
        }
        cpu.r3 = extend(mem.u32(spec.flags()));
        if (cpu.r3 & 3) {
            cpu.r3 = cpu.r3 & 2 ? '+' : ' ';
            add(cpu.r3);
        }
    }

    void number(uint32_t target, int32_t code) const {
        const auto digits = scratch + mem.u32(spec.prefix());
        mem.put32(spec.digits(), digits);
        call(target, spec.base, code);
    }

    void integer(int32_t code, bool is_signed) const {
        uint32_t high, low;
        if (mem.s8(spec.modifier()) == 'L') {
            const auto at = args.reserve(8);
            low = mem.u32(at + 4);
            high = mem.u32(at);
        } else {
            low = args.word();
            high = int32_t(low) >> 31;
        }
        mem.put32(spec.base, high);
        mem.put32(spec.base + 4, low);
        const auto modifier = mem.s8(spec.modifier());
        cpu.r3 = extend(modifier);
        if (is_signed) {
            if (modifier == 'h') {
                (void)mem.u32(spec.base);
                const int16_t narrow = int16_t(mem.u32(spec.base + 4));
                mem.put32(spec.base, narrow >> 15);
                mem.put32(spec.base + 4, narrow);
            }
            sign(mem.s32(spec.base) < 0);
        } else {
            if (modifier == 'h' || !modifier) {
                const auto narrow = modifier ? mem.u16(spec.base + 6) : mem.u32(spec.base + 4);
                cpu.r3 = extend(narrow);
                mem.put32(spec.base, 0);
                mem.put32(spec.base + 4, narrow);
            }
            if (mem.u32(spec.flags()) & 8) {
                add('0');
                cpu.r3 = code == 'x' || code == 'X';
                if (cpu.r3) {
                    add(code);
                    cpu.r3 = 2;
                }
            }
        }
        number(integer_entry, code);
    }

    void write_count() const {
        const auto modifier = mem.s8(spec.modifier());
        const auto pointer = args.reserve(4);
        if (modifier == 'L') {
            const auto count = mem.u32(spec.count());
            const auto destination = mem.u32(pointer);
            mem.put32(destination, 0);
            mem.put32(destination + 4, count);
            cpu.r2 = 0;
            cpu.r3 = extend(count);
        } else {
            cpu.r3 = extend(mem.u32(pointer));
            cpu.r2 = extend(mem.u32(spec.count()));
            if (modifier == 'h') mem.put16(cpu.r3, cpu.r2);
            else mem.put32(cpu.r3, cpu.r2);
        }
    }

    void convert(int32_t code) const {
        for (unsigned slot = 32; slot >= 12; slot -= 4) mem.put32(spec.base + slot, 0);
        cpu.r7 = extend(code);
        cpu.r6 = extend(int8_t(uint32_t(code) - '%'));
        switch (code) {
        case 'c': {
            const auto start = mem.u32(spec.prefix());
            mem.put32(spec.prefix(), start + 1);
            const auto at = args.reserve(4);
            cpu.r3 = extend(at + 4);
            cpu.r2 = extend(mem.u32(at));
            mem.put8(scratch + start, cpu.r2);
            break;
        }
        case 'd': case 'i': integer(code,true); break;
        case 'X': case 'x': case 'o': case 'u': integer(code,false); break;
        case 'e': case 'E': case 'f': case 'g': case 'G':
            cpu.f0.d = read_double(mem, args.reserve(8));
            preserve_double(mem, spec.base, cpu.f0);
            sign((mem.u16(spec.base) & 0x8000) != 0);
            number(float_entry,code);
            break;
        case 'n': write_count(); break;
        case 'p': {
            const auto address = args.word();
            const auto digits = scratch + mem.u32(spec.prefix());
            cpu.r3 = extend(address);
            mem.put32(spec.base, int32_t(address) >> 31);
            mem.put32(spec.base + 4, address);
            mem.put32(spec.digits(), digits);
            call(integer_entry, spec.base, 'x', digits, address);
            break;
        }
        case 's': {
            const auto at = args.reserve(4);
            cpu.r3 = extend(at + 4);
            const auto text = mem.u32(at);
            mem.put32(spec.digits(), text);
            call(strlen_entry, text);
            cpu.r3 = extend(mem.u32(spec.precision()));
            mem.put32(spec.base + 20, cpu.r2);
            if (int32_t(cpu.r3) >= 0) {
                cpu.r2 = int32_t(cpu.r3) < int32_t(cpu.r2);
                if (cpu.r2) mem.put32(spec.base + 20, cpu.r3);
            }
            break;
        }
        default:
            add(code);
            cpu.r2 = extend(scratch);
            cpu.r3 = code == '%' ? '%' : 1;
            break;
        }
    }
};

struct Formatter : Calls {
    Conversion spec;
    Arguments args;
    uint32_t writer, sink, cursor, scratch;

    bool emit(uint32_t source, uint32_t length) {
        call(writer, sink, source, length);
        sink = cpu.r2;
        return sink != 0;
    }

    bool pad(uint32_t source, int32_t length) {
        while (length > 0) {
            const int32_t n = length > 32 ? 32 : length;
            if (!emit(source, n)) return false;
            mem.put32(spec.count(), mem.u32(spec.count()) + n);
            length -= n;
        }
        return true;
    }

    bool digits(unsigned slot) {
        const auto n = mem.s32(spec.base + slot);
        cpu.r6 = extend(n);
        if (n <= 0) return true;
        auto start = slot == 12 ? scratch : mem.u32(spec.digits());
        if (slot == 28) start += mem.u32(spec.base + 20);
        if (!emit(start, n)) return false;
        const auto count = mem.u32(spec.count());
        cpu.r3 = extend(mem.u32(spec.base + slot));
        mem.put32(spec.count(), count + cpu.r3);
        return true;
    }

    bool output_field() {
        uint32_t occupied = 0;
        for (unsigned i = 12; i <= 32; i += 4) occupied += mem.u32(spec.base + i);
        cpu.r3 = extend(occupied);
        const int32_t remaining = mem.u32(spec.width()) - occupied;
        const auto flags = mem.u32(spec.flags());
        mem.put32(spec.width(), remaining);
        const auto spaces = global(0x80091C10), zeroes = global(0x80091C34);
        if (!(flags & left_align) && !pad(spaces, remaining)) return false;
        for (unsigned slot : {12, 20, 28}) {
            if (!digits(slot) || !pad(zeroes, mem.s32(spec.base + slot + 4))) return false;
        }
        return !(mem.u32(spec.flags()) & left_align) || pad(spaces, mem.s32(spec.width()));
    }

    void dimension(uint32_t result, bool width) {
        const auto initial = mem.s8(cursor);
        if (initial == '*') {
            const auto number = args.word();
            mem.put32(result, number);
            if (width && int32_t(number) < 0) {
                const auto flags = mem.u32(spec.flags());
                mem.put32(result, 0 - number);
                mem.put32(spec.flags(), flags | left_align);
            }
            ++cursor;
            return;
        }
        mem.put32(result, 0);
        auto digit = [](int ch) { return ch >= '0' && ch <= '9'; };
        if (digit(initial)) {
            do {
                const auto value = mem.s32(result);
                if (value < 999) mem.put32(result, value*10 + mem.s8(cursor) - '0');
                ++cursor;
            } while (digit(mem.u8(cursor)));
        }
    }

    void parse() {
        constexpr auto symbols = global(0x80094500), flags = global(0x80094508);
        mem.put32(spec.flags(), 0);
        for (;;) {
            call(strchr_entry, symbols, mem.s8(cursor));
            if (!cpu.r2) break;
            const auto old = mem.u32(spec.flags());
            const auto mask = mem.u32(flags + 4*(uint32_t(cpu.r2) - symbols));
            cpu.r3 = extend(old | mask);
            mem.put32(spec.flags(), cpu.r3);
            ++cursor;
        }
        dimension(spec.width(), true);
        if (mem.s8(cursor) == '.') {
            ++cursor;
            dimension(spec.precision(), false);
        } else {
            mem.put32(spec.precision(), -1);
        }
        const auto next = mem.s8(cursor);
        call(strchr_entry, global(0x80094520), next);
        const auto modifier = cpu.r2 ? next : 0;
        if (cpu.r2) ++cursor;
        mem.put8(spec.modifier(), modifier);
        cpu.r3 = extend(modifier);
        if (modifier == 'l' && mem.s8(cursor) == 'l') {
            mem.put8(spec.modifier(), 'L');
            ++cursor;
        }
        call(convert_entry, spec.base, args.cursor, mem.s8(cursor), scratch);
        ++cursor;
    }

    void print() {
        mem.put32(spec.count(), 0);
        for (;;) {
            const auto start = cursor;
            uint8_t end;
            for (;;) {
                const auto ch = mem.s8(cursor);
                end = mem.u8(cursor);
                cpu.r3 = ch && ch != '%';
                if (!cpu.r3) break;
                ++cursor;
            }
            if (cursor != start) {
                const auto literal = cursor - start;
                if (!emit(start, literal)) return;
                mem.put32(spec.count(), mem.u32(spec.count()) + literal);
            }
            if (!end) return;
            ++cursor;
            parse();
            if (!output_field()) return;
        }
    }
};

} // namespace

void format_output_field(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 1};
    Field field{{mem,*ctx}, {uint32_t(ctx->r4)}, {mem,uint32_t(ctx->r5)}, uint32_t(ctx->r7)};
    field.convert(int8_t(ctx->r6));
}

void write_formatted_output(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 176, 144, 6};
    mem.put32(frame.base + 188, ctx->r7);
    Formatter formatter{{mem,*ctx}, {frame.base + 16}, {mem, frame.base + 188},
                        uint32_t(ctx->r4), uint32_t(ctx->r5), uint32_t(ctx->r6), frame.base + 72};
    formatter.print();
    ctx->r2 = extend(mem.u32(formatter.spec.count()));
}

} // namespace recovered
