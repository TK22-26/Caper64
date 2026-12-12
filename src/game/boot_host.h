#pragma once
#include "recomp.h"
struct ScoobyFunction { uint32_t address; recomp_func_t* function; };
extern const ScoobyFunction scooby_functions[];
extern const unsigned scooby_function_count;
extern "C" void scooby_boot_hook(uint8_t*, recomp_context*, unsigned, uint32_t);
