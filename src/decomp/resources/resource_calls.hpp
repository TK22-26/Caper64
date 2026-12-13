#pragma once
#include "bridge.hpp"
#include <array>
#include <cstdint>

namespace recovered::resources {
using Address = uint32_t;

// These entry points still call guest routines. Recreate the o32 save area
// in emulated memory so nested calls see the right SP and stack arguments.
struct Frame {
    uint8_t* ram;
    recomp_context& cpu;
    Memory mem;
    Address sp;
    uint32_t length, save_at, saved;
    bool save_return;
    bool permanent = false;
    std::array<decltype(cpu.r16)*, 9> preserved;

    Frame(uint8_t* ram_, recomp_context* ctx, const char* name,
          uint32_t bytes, uint32_t base, uint32_t count, bool save_ra = true)
        : ram(ram_), cpu(*ctx), mem{ram_,name}, sp(uint32_t(cpu.r29)-bytes),
          length(bytes), save_at(base), saved(count), save_return(save_ra),
          preserved{&cpu.r16,&cpu.r17,&cpu.r18,&cpu.r19,&cpu.r20,&cpu.r21,&cpu.r22,&cpu.r23,&cpu.r30} {
        cpu.r29 = extend(sp);
        for (unsigned i=0; i<saved; ++i)
            mem.put32(sp + save_at + 4*i, uint32_t(*preserved[i]));
        if (save_return) mem.put32(sp + save_at + 4*saved, uint32_t(cpu.r31));
    }
    Frame(const Frame&) = delete;
    ~Frame() {
        // Worker entry points have no guest epilogue, even if the host
        // stops their execution while they are waiting on a queue.
        if (permanent) return;
        if (save_return) cpu.r31 = extend(mem.u32(sp + save_at + 4*saved));
        for (unsigned i=0; i<saved; ++i)
            *preserved[i] = extend(mem.u32(sp + save_at + 4*i));
        cpu.r29 = extend(sp + length);
    }
    // A nested guest call spills its caller's live locals into its own
    // save area. Mirror just those slots when crossing that boundary.
    template<class... Values>
    void live(Values... values) {
        static_assert(sizeof...(Values)<=9);
        unsigned i=0;
        ((*preserved[i++]=extend(uint32_t(values))), ...);
    }
    template<class... Args>
    uint32_t call(Address target, Args... values) {
        static_assert(sizeof...(Args)<=4);
        if constexpr (sizeof...(Args)) {
            auto args = std::array{&cpu.r4,&cpu.r5,&cpu.r6,&cpu.r7};
            unsigned i=0;
            ((*args[i++]=extend(uint32_t(values))), ...);
        }
        invoke(target,ram,&cpu);
        return uint32_t(cpu.r2);
    }
};

namespace entry {
constexpr Address rom_copy = 0x80054A40;
constexpr Address allocate = 0x80054CAC;
constexpr Address allocate_zero = 0x80054D34;
constexpr Address release = 0x80054D9C;
constexpr Address set_mask = revision(0x80071320,0x80071370);
constexpr Address init_heap = revision(0x800595A0,0x800595F0);
constexpr Address available = revision(0x80059644,0x80059694);
constexpr Address take_low = revision(0x80059678,0x800596C8);
constexpr Address take_high = revision(0x8005972C,0x8005977C);
constexpr Address fill = revision(0x80059830,0x80059880);
constexpr Address give_back = revision(0x800598A0,0x800598F0);
constexpr Address name_hash = revision(0x8005FAA4,0x8005FAF4);
constexpr Address load_record = revision(0x8005FADC,0x8005FB2C);
constexpr Address compare = revision(0x8007F920,0x8007F980);
constexpr Address decompress = revision(0x800696E0,0x80069730);
constexpr Address flush = revision(0x800607CC,0x8006081C);
} // namespace entry
} // namespace recovered::resources
