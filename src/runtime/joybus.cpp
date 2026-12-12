#include "scooby/joybus.hpp"
#include <algorithm>

namespace scooby {
uint8_t Joybus::address_crc(uint16_t address) {
    unsigned remainder = 0;
    for (int bit = 15; bit >= 0; --bit) {
        const auto carry = remainder & 0x10;
        remainder = ((remainder << 1) | ((address >> bit) & 1)) & 0x1F;
        if (carry) remainder ^= 0x15;
    }
    return uint8_t(remainder);
}
uint8_t Joybus::data_crc(std::span<const uint8_t, 32> bytes) {
    unsigned remainder = 0;
    for (unsigned byte = 0; byte < 33; ++byte) {
        for (int bit = 7; bit >= 0; --bit) {
            const auto carry = remainder & 0x80;
            remainder = (remainder << 1) & 0xFF;
            if (byte < 32) remainder |= (bytes[byte] >> bit) & 1;
            if (carry) remainder ^= 0x85;
        }
    }
    return uint8_t(remainder);
}
bool Joybus::configure(Pif& pif) {
    if (pif[63] == 0) return true; // Previously configured packet locations remain active.
    if (pif[63] != 1) return false;
    std::array<int, 5> next{-1,-1,-1,-1,-1};
    unsigned channel = 0, at = 0, cycles = 13600;
    while (channel < 5 && at < 63) {
        const auto tx = pif[at];
        if (tx == 0xFE) { cycles += 1420; break; }
        if (tx == 0xFF) { ++at; cycles += 1420; continue; }
        if (tx == 0 || tx == 0xFD) { ++at; ++channel; cycles += 1420; continue; }
        if (at + 1 >= 63) return false;
        const unsigned send = tx & 0x3F, receive = pif[at + 1] & 0x3F;
        if (!send || at + 2 + send + receive > 63) return false;
        next[channel] = int(at);
        cycles += channel == 0 ? 22000 : channel < 4 ? 18000 : 20000;
        ++channel; at += 2 + send + receive;
    }
    offsets_ = next; estimated_cycles_ = cycles; pif[63] = 0;
    return true;
}
bool Joybus::run(Pif& pif) {
    // Descending channel order matches the referenced PIF implementation.
    for (int channel = 4; channel >= 0; --channel) {
        const int at = offsets_[channel];
        if (at < 0) continue;
        if (pif[at] & 0xC0) continue; // Packet skip/reset: neutral controller has no transient state.
        const unsigned tx = pif[at] & 0x3F, rx = pif[at + 1] & 0x3F;
        if (!tx || unsigned(at) + 2 + tx + rx > 63) return false;
        pif[at + 1] = uint8_t(rx);
        if (channel != 0) { pif[at + 1] |= 0x80; continue; }
        const unsigned input = unsigned(at) + 2, output = input + tx;
        const auto command = pif[input];
        if ((command == 0 || command == 0xFF) && tx == 1 && rx == 3) {
            pif[output] = 5; pif[output + 1] = 0;
            pif[output + 2] = pak_ ? (detect_latched_ ? 3 : 1) : 2;
            detect_latched_ = false; ++queries;
        } else if (command == 1 && tx == 1 && rx == 4) {
            pif[output] = uint8_t(buttons >> 8); pif[output + 1] = uint8_t(buttons);
            pif[output + 2] = uint8_t(stick_x); pif[output + 3] = uint8_t(stick_y); ++polls;
        } else if ((command == 2 && tx == 3 && rx == 33) || (command == 3 && tx == 35 && rx == 1)) {
            const uint16_t encoded = (uint16_t(pif[input + 1]) << 8) | pif[input + 2];
            const uint16_t location = encoded & 0xFFE0;
            const bool unavailable = !pak_ || detect_latched_ || address_crc(location) != (encoded & 31);
            if (unavailable) ++crc_errors;
            PakImage::Block block{};
            if (command == 2) {
                if (!unavailable && location < 0x8000) block = pak_->read_block(location / 32);
                std::copy(block.begin(), block.end(), pif.begin() + output);
                pif[output + 32] = data_crc(block) ^ (unavailable ? 0xFF : 0); ++pak_reads;
            } else {
                std::copy_n(pif.begin() + input + 3, 32, block.begin());
                if (!unavailable && location < 0x8000) { pak_->write_block(location / 32, block); ++pak_writes; }
                // Standard single-bank Pak ignores unsupported bank numbers and addresses.
                pif[output] = data_crc(block) ^ (unavailable ? 0xFF : 0);
            }
        } else return false;
    }
    return true;
}
}
