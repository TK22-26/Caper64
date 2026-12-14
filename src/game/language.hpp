#pragma once
#include <filesystem>
#include <span>
#include "boot_host.h"

namespace caper {
void load_language(const std::filesystem::path& app, uint32_t selected,
                   std::span<const uint8_t> rom, std::span<uint8_t> ram);
uint32_t language_mask();
// The renderer can poll during any guest memory access. Commit the request
// when the game starts its next display list, before any text is drawn.
void select_language(uint32_t selected);
void text_call(uint32_t address, uint8_t* ram, CpuContext* ctx, GuestRoutine* original);
}
