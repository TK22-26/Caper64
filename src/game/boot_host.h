#pragma once
#include "cpu.hpp"
struct ScoobyFunction { uint32_t address; GuestRoutine* function; };
extern const ScoobyFunction scooby_functions[];
extern const unsigned scooby_function_count;
extern "C" void scooby_boot_hook(uint8_t*, CpuContext*, unsigned, uint32_t);
