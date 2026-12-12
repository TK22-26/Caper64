#pragma once
#include <filesystem>
#include <span>
#include "boot_host.h"

namespace caper {
void load_language(const std::filesystem::path& app, const std::filesystem::path& profile,
                   std::span<const uint8_t> rom, std::span<uint8_t> ram);
void text_call(uint32_t address, uint8_t* ram, recomp_context* ctx, recomp_func_t* original);
}
