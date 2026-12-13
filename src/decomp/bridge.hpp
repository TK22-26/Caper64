#pragma once
#include <bit>
#include <cstdint>
#include "recomp.h"
extern "C" {
#include "funcs.h"
}
#include "boot_config.h"

namespace recovered {
constexpr gpr extend(uint32_t value) { return static_cast<int32_t>(value); }
constexpr uint32_t revision(uint32_t usa10, uint32_t usa11) {
    static_assert(BOOT_ROM_REVISION == 0 || BOOT_ROM_REVISION == 1);
    return BOOT_ROM_REVISION ? usa11 : usa10;
}

// Every load/store goes through the same address space as the reference game.
// The host owns byte order, aliasing, device handling, and interrupt polling.
struct Memory {
    uint8_t* ram;
    const char* caller;

    uint8_t u8(uint32_t at) const { return uint8_t(scooby_memory_read(ram, extend(at), 1, caller)); }
    uint16_t u16(uint32_t at) const { return uint16_t(scooby_memory_read(ram, extend(at), 2, caller)); }
    uint32_t u32(uint32_t at) const { return uint32_t(scooby_memory_read(ram, extend(at), 4, caller)); }
    int8_t s8(uint32_t at) const { return int8_t(u8(at)); }
    int16_t s16(uint32_t at) const { return int16_t(u16(at)); }
    int32_t s32(uint32_t at) const { return int32_t(u32(at)); }
    float f32(uint32_t at) const { return std::bit_cast<float>(u32(at)); }
    void put8(uint32_t at, uint8_t value) const { scooby_memory_write(ram, extend(at), 1, value, caller); }
    void put16(uint32_t at, uint16_t value) const { scooby_memory_write(ram, extend(at), 2, value, caller); }
    void put32(uint32_t at, uint32_t value) const { scooby_memory_write(ram, extend(at), 4, value, caller); }
    void putf(uint32_t at, float value) const { put32(at, std::bit_cast<uint32_t>(value)); }
};

inline void invoke(uint32_t address, uint8_t* ram, recomp_context* ctx) {
    get_function(int32_t(address))(ram, ctx);
}
} // namespace recovered
