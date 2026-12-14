#pragma once
#include <cstdint>

extern "C" {
uint8_t* scooby_checked_address(uint8_t*, uint64_t, unsigned, unsigned, const char*);
uint64_t scooby_memory_read(uint8_t*, uint64_t, unsigned, const char*);
uint32_t scooby_scene_limit(uint32_t camera, uint32_t tangent);
void scooby_memory_write(uint8_t*, uint64_t, unsigned, uint64_t, const char*);
[[noreturn]] void scooby_stop(const char*, uint64_t, const char*);
}
