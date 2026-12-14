#pragma once

#include "boot_host.h"
#include "language.hpp"

extern "C" void scooby_pi_submission(uint32_t descriptor, uint32_t caller, int32_t result);

namespace caper {

// Both cartridge revisions use the USA 1.1 addresses as stable text hook IDs.
template<uint32_t Entry, GuestRoutine* Original>
void with_text(uint8_t* ram, CpuContext* cpu) {
    text_call(Entry, ram, cpu, Original);
}

template<GuestRoutine* Original>
void with_dma(uint8_t* ram, CpuContext* cpu) {
    const auto descriptor = uint32_t(cpu->r4);
    const auto caller = uint32_t(cpu->r31);
    Original(ram, cpu);
    scooby_pi_submission(descriptor, caller, int32_t(cpu->r2));
}

template<unsigned Kind, uint32_t Address>
void device(uint8_t* ram, CpuContext* cpu) {
    scooby_boot_hook(ram, cpu, Kind, Address);
}

} // namespace caper
