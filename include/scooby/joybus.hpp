#pragma once
#include "scooby/pak_image.hpp"
#include <array>
#include <cstdint>
#include <span>

namespace scooby {
// Standard controller on port 1, optional one-bank Pak, other ports absent.
// Inputs are explicit samples; this class does not poll host hardware.
class Joybus {
public:
    using Pif = std::array<uint8_t, 64>;
    explicit Joybus(PakImage* pak = nullptr) : pak_(pak), detect_latched_(pak != nullptr) {}
    bool configure(Pif& pif);
    bool run(Pif& pif);
    uint32_t read_delay_ticks() const { return (estimated_cycles_ * 3 + 3) / 4; }
    static uint8_t address_crc(uint16_t address);
    static uint8_t data_crc(std::span<const uint8_t, 32> bytes);
    uint16_t buttons = 0;
    int8_t stick_x = 0, stick_y = 0;
    // Polls count only valid port-1 button reads.
    unsigned queries = 0, polls = 0, pak_reads = 0, pak_writes = 0, crc_errors = 0;
private:
    PakImage* pak_ = nullptr;
    bool detect_latched_ = false;
    std::array<int, 5> offsets_{-1,-1,-1,-1,-1};
    uint32_t estimated_cycles_ = 13600;
};
}
