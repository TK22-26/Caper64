#include "scooby/boot_devices.hpp"
#include <stdexcept>

namespace scooby {
void BootDevices::set_compare(uint32_t value) {
    compare_ = value;
    const uint32_t distance = value - uint32_t(ticks_);
    compare_at_ = ticks_ + (distance ? uint64_t(distance) : (1ull << 32));
    compare_set_ = true; timer_pending_ = false;
}
void BootDevices::advance(uint64_t count_ticks) {
    if (count_ticks < ticks_) throw std::invalid_argument("Count clock went backwards");
    const auto elapsed = count_ticks - ticks_;
    if (elapsed > 46875000ull * 60 && ai_count_) throw std::invalid_argument("AI time step exceeds one minute");
    ticks_ = count_ticks;
    const uint64_t sample_period = uint64_t(ai_dacrate + 1) * 46875000;
    // Removing whole periods before multiplication avoids overflow in idle
    // periods. Active buffers retain the complete sample count.
    ai_phase_ += (ai_count_ ? elapsed : elapsed % sample_period) * 48681812ull;
    auto samples = ai_phase_ / sample_period;
    ai_phase_ %= sample_period;
    while (samples-- && ai_count_) {
        auto& buffer = ai_queue_[0];
        if (ai_control && buffer.remaining) {
            if (ai_carry_) buffer.address = (buffer.address + 0x2000) & 0xFFFFFF;
            if (buffer.address > rdram_.size() || rdram_.size() - buffer.address < 4)
                throw std::runtime_error("AI sample address outside RDRAM");
            uint32_t sample = 0;
            for (unsigned i=0;i<4;++i) sample=(sample<<8)|rdram_[(buffer.address+i)^3];
            if (audio_sample) audio_sample(sample);
            ++ai_samples;
            buffer.address = (buffer.address & ~0x1FFFu) | ((buffer.address + 4) & 0x1FFF);
            ai_carry_ = !(buffer.address & 0x1FFF);
            buffer.remaining -= 4;
        }
        if (!buffer.remaining) {
            ++ai_completed;
            if (--ai_count_) { ai_queue_[0] = ai_queue_[1]; mi_interrupts |= 4; }
        }
        if (!ai_control && buffer.remaining) break;
    }
    if (si_pending_ && ticks_ >= si_complete_at_) complete_si_write();
    if (pi_busy_ && ticks_ >= pi_complete_at_) complete_pi_read();
    if (compare_set_ && ticks_ >= compare_at_) {
        compare_set_ = false; timer_pending_ = true;
    }
    // NTSC VI crystal / Count frequency, with exact integer fractional carry.
    // Register writes are serviced at host observation boundaries, not CPU cycles.
    if (!vi[6] || !(vi[7] & 0xFFF)) { vi[4] = 0; video_phase_ = 0; return; }
    if (elapsed > 46875000ull * 60) throw std::invalid_argument("VI time step exceeds one minute");
    video_phase_ += elapsed * 48681812ull;
    for (;;) {
        uint32_t duration = (vi[7] & 0xFFF) + 1;
        if (vi_line_ == 1) {
            const auto selected = (vi[7] >> (16 + vi_leap_)) & 1;
            const auto leap = (vi[8] >> (16 * selected)) & 0xFFF;
            if (leap) duration = leap;
        }
        const uint64_t threshold = uint64_t(duration) * 46875000;
        if (video_phase_ < threshold) break;
        video_phase_ -= threshold;
        ++vi_line_;
        if ((vi_line_ * 2 + vi_field_) >= vi[6] + 1) {
            vi_line_ = 0;
            if (!(vi[6] & 1)) vi_field_ ^= 1;
            vi_leap_ = (vi_leap_ + 1) % 5;
        }
        vi[4] = vi_line_ * 2 + vi_field_;
        bool hit = vi_line_ == (vi[3] >> 1);
        if (!(vi[6] & 1) && !(vi[3] & 1))
            hit = (!vi_field_ && vi[4] == vi[3]) || (vi_field_ && vi[4] + 1 == vi[3]) ||
                  (!vi_field_ && vi[4] == vi[6] && vi[3] == 0);
        if (hit) mi_interrupts |= 8;
    }
}
bool BootDevices::complete_pi_read() {
    if (!pi_busy_) return false;
    const auto bytes = pi_length_ < 127 ? pi_length_ : (pi_length_ + 1) & ~1u;
    const auto source = pi_cart - 0x10000000;
    for (unsigned i = 0; i < bytes; ++i) rdram_[(pi_dram + i) ^ 3] = rom_[source + i];
    pi_dram = (pi_dram + bytes + 7) & ~7u;
    pi_cart += (pi_length_ + 1) & ~1u;
    pi_busy_ = false; mi_interrupts |= 16; ++pi_dma_reads; pi_bytes += bytes;
    return true;
}
void BootDevices::seed_pif_word(unsigned offset, uint32_t value) {
    if (offset > 60 || offset % 4) throw std::out_of_range("PIF word offset");
    for (unsigned i = 0; i < 4; ++i) pif_[offset + i] = uint8_t(value >> (24 - i * 8));
}
uint32_t BootDevices::pif_word(unsigned offset) const {
    if (offset > 60 || offset % 4) throw std::out_of_range("PIF word offset");
    uint32_t value = 0;
    for (unsigned i = 0; i < 4; ++i) value = (value << 8) | pif_[offset + i];
    return value;
}
uint32_t BootDevices::si_status() const {
    const auto busy = si_direction_ == 1 ? 0x141u : si_direction_ == 2 ? 0x411u : 0x9B3u;
    return (si_pending_ ? busy : 0) | (si_interrupt_ ? 0x1000u : 0);
}
bool BootDevices::read_word(uint32_t physical, uint32_t& value) {
    if (physical >= 0x04000000 && physical <= 0x04001FFC && !(physical & 3)) {
        value = 0;
        for (unsigned i = 0; i < 4; ++i) value = (value << 8) | rsp_memory[physical - 0x04000000 + i];
        return true;
    }
    if (physical == 0x04080000 && (sp_status & 1)) { value = sp_pc; return true; }
    if (physical >= 0x04040000 && physical <= 0x0404001C && !(physical & 3)) {
        switch (physical & 31) {
        case 0: value = sp_address_; break;
        case 4: value = sp_dram_; break;
        case 8: case 12: value = sp_length_; break;
        case 16: value = sp_status; break;
        case 20: case 24: value = 0; break; // DMA completes synchronously.
        case 28: value = sp_semaphore_; sp_semaphore_ = 1; break;
        }
        return true;
    }
    if (physical == 0x0450000C) {
        value = 0x01100000 | (ai_control ? 0x02000000 : 0) | (ai_count_ ? 0x40000000 : 0) |
                (ai_count_ > 1 ? 0x80000001 : 0); return true;
    }
    if (physical >= 0x04500000 && physical <= 0x04500014 && !(physical & 3)) {
        value = ai_count_ ? ai_queue_[0].remaining : 0; return true;
    }
    if (physical >= 0x10000000 && physical < 0x11000000 && !(physical & 3)) {
        const auto at = physical - 0x10000000;
        if (at > rom_.size() || rom_.size() - at < 4) return false;
        value = 0;
        for (unsigned i = 0; i < 4; ++i) value = (value << 8) | rom_[at + i];
        return true;
    }
    if (physical == 0x04600000) { value = pi_dram; return true; }
    if (physical == 0x04600004) { value = pi_cart; return true; }
    if (physical == 0x04600010) {
        value = (pi_busy_ ? 1 : 0) | (pi_error_ ? 4 : 0) | ((mi_interrupts & 16) ? 8 : 0); return true;
    }
    if (physical == 0x04800000) { value = si_dram_; return true; }
    if (physical == 0x04300008) { value = pending_interrupts(); return true; }
    if (physical == 0x0430000C) { value = mi_mask; return true; }
    if (physical >= 0x04400000 && physical <= 0x04400034 && !(physical & 3)) {
        value = vi[(physical - 0x04400000) / 4]; return true;
    }
    if (physical == 0x04800018) { value = si_status(); return true; }
    if (physical >= 0x1FC007C0 && physical <= 0x1FC007FC && !(physical & 3)) {
        // A direct read during an outstanding write has bus-latch semantics;
        // defer that case until required, rather than returning plain RAM.
        if (si_pending_) return false;
        ++pif_reads;
        value = pif_word(physical - 0x1FC007C0); return true;
    }
    if (physical >= 0x04600014 && physical <= 0x04600030 && !(physical & 3)) {
        value = pi_domains[(physical - 0x04600014) / 4]; return true;
    }
    return false;
}
bool BootDevices::write_word(uint32_t physical, uint32_t value) {
    // The exception handler acknowledges the display processor through MI.
    if (physical == 0x04300000 && value == 0x800) {
        mi_interrupts &= ~32u;
        return true;
    }
    if (physical >= 0x04000000 && physical <= 0x04001FFC && !(physical & 3)) {
        for (unsigned i = 0; i < 4; ++i) rsp_memory[physical - 0x04000000 + i] = uint8_t(value >> (24 - 8 * i));
        return true;
    }
    if (physical == 0x04080000) { sp_pc = value & 0xFFC; return true; }
    if (physical == 0x04040000) { sp_address_ = value & 0x1FF8; return true; }
    if (physical == 0x04040004) { sp_dram_ = value & 0xFFFFF8; return true; }
    if (physical == 0x04040008 || physical == 0x0404000C) {
        const unsigned length = ((value & 0xFFF) | 7) + 1, count = ((value >> 12) & 255) + 1;
        const unsigned skip = (value >> 20) & 0xFF8;
        const uint64_t extent = uint64_t(length + skip) * (count - 1) + length;
        if (sp_dram_ > rdram_.size() || extent > rdram_.size() - sp_dram_) return false;
        const auto bank = sp_address_ & 0x1000;
        const bool reading = physical == 0x04040008;
        for (unsigned block = 0; block < count; ++block) {
            for (unsigned i = 0; i < length; ++i) {
                auto& byte = rsp_memory[bank | ((sp_address_ + i) & 0xFFF)];
                auto& main = rdram_[(sp_dram_ + i) ^ 3];
                if (reading) byte = main; else main = byte;
            }
            sp_address_ = bank | ((sp_address_ + length) & 0xFFF);
            sp_dram_ += length + (block + 1 < count ? skip : 0);
        }
        sp_length_ = 0xFF8 | (value & 0xFFF00000);
        if (reading) ++sp_dma_reads; else ++sp_dma_writes;
        return true;
    }
    if (physical == 0x04040010) {
        const auto previous = sp_status;
        const auto command = [&](unsigned clear, unsigned set, unsigned bit) {
            if ((value & clear) && !(value & set)) sp_status &= ~bit;
            if ((value & set) && !(value & clear)) sp_status |= bit;
        };
        command(1,2,1);
        if (value & 4) sp_status &= ~2u;
        if ((value & 8) && !(value & 16)) mi_interrupts &= ~1u;
        if ((value & 16) && !(value & 8)) mi_interrupts |= 1u;
        command(32,64,32); command(128,256,64);
        for (unsigned i = 0; i < 8; ++i) command(512u << (i * 2), 1024u << (i * 2), 128u << i);
        if ((previous & 1) && !(sp_status & 1)) rsp_started = true;
        return true;
    }
    if (physical == 0x0404001C) { sp_semaphore_ = 0; return true; }
    if (physical == 0x04600010) {
        if (value & 1) { pi_busy_ = false; pi_error_ = false; }
        if (value & 2) mi_interrupts &= ~16u;
        return true;
    }
    if (physical >= 0x04600000 && physical <= 0x04600030 && !(physical & 3)) {
        if (pi_busy_) { pi_error_ = true; return true; }
        if (physical == 0x04600000) { pi_dram = value & 0xFFFFFE; return true; }
        if (physical == 0x04600004) { pi_cart = value & ~1u; return true; }
        if (physical == 0x0460000C) {
            const uint32_t length = (value & 0xFFFFFF) + 1;
            const uint32_t bytes = length < 127 ? length : (length + 1) & ~1u;
            const uint32_t source = pi_cart - 0x10000000;
            // Non-eight-byte-aligned destinations have additional first-buffer
            // behavior; keep those unsupported until a game request needs it.
            if ((pi_dram & 7) || pi_dram > rdram_.size() || bytes > rdram_.size() - pi_dram ||
                pi_cart < 0x10000000 || source > rom_.size() || bytes > rom_.size() - source) return false;
            pi_length_ = length; pi_busy_ = true;
            const uint64_t halfwords = (length + 1) / 2;
            const uint64_t page_size = 1ull << (pi_domains[2] + 2);
            const uint64_t pages = ((pi_cart % page_size) + halfwords * 2 + page_size - 1) / page_size;
            const auto bus_cycles = (15 + pi_domains[0]) * pages + (pi_domains[1] + pi_domains[3] + 2) * halfwords;
            pi_complete_at_ = ticks_ + (bus_cycles * 3 + 3) / 4 + 1;
            if (pi_dma_timing == PiDmaTiming::Immediate) complete_pi_read();
            return true;
        }
        if (physical >= 0x04600014) {
            const unsigned index = (physical - 0x04600014) / 4;
            const uint32_t mask = index == 2 ? 15 : index == 3 ? 3 : 255;
            pi_domains[index] = value & mask; return true;
        }
        return false;
    }
    if (physical == 0x04800000) { si_dram_ = value & 0xFFFFF8; return true; }
    if (physical == 0x04800004 || physical == 0x04800010) {
        if (si_pending_ || value != 0x1FC007C0 || !pif_transfer ||
            si_dram_ > rdram_.size() || rdram_.size() - si_dram_ < 64) return false;
        si_direction_ = physical == 0x04800004 ? 1 : 2;
        si_pending_ = true;
        si_complete_at_ = ticks_ + (si_direction_ == 1 && pif_read_delay ? pif_read_delay() : 3049);
        return true;
    }
    if (physical == 0x0430000C) {
        for (unsigned bit = 0; bit < 6; ++bit) {
            if (value & (1u << (bit * 2))) mi_mask &= ~(1u << bit);
            if (value & (2u << (bit * 2))) mi_mask |= 1u << bit;
        }
        return true;
    }
    if (physical >= 0x04400000 && physical <= 0x04400034 && !(physical & 3)) {
        const unsigned index = (physical - 0x04400000) / 4;
        if (index == 4) { mi_interrupts &= ~8u; return true; }
        constexpr uint32_t masks[] = {0xFFFF,0xFFFFFF,0xFFF,0x3FF,0,0x3FFFFFFF,0x3FF,
            0x1F0FFF,0xFFF0FFF,0x3FF03FF,0x3FF03FF,0x3FF03FF,0xFFF0FFF,0xFFF0FFF};
        vi[index] = value & masks[index]; return true;
    }
    if (physical == 0x04800018) {
        si_interrupt_ = false;
        mi_interrupts &= ~2u;
        return true;
    }
    if (physical >= 0x1FC007C0 && physical <= 0x1FC007FC && !(physical & 3)) {
        if (si_pending_) return true; // SI rejects a new word while I/O is busy.
        const auto offset = physical - 0x1FC007C0;
        // Only the reviewed terminate-boot command is admitted at this stage.
        if (offset == 60 && (value & 0xFF) != 0 && (value & 0xFF) != 8) return false;
        seed_pif_word(offset, value);
        if (offset == 60 && (value & 8)) {
            pif_[63] = 0; boot_terminated_ = true;
        }
        si_pending_ = true; si_direction_ = 0; si_complete_at_ = ticks_ + 1613;
        ++si_writes; return true;
    }
    if (physical == 0x04500008) { ai_control = value & 1; return true; }
    if (physical == 0x04500000) {
        if (ai_count_ < 2) ai_queue_[ai_count_].address = value & 0xFFFFF8;
        return true;
    }
    if (physical == 0x04500004) {
        if (ai_count_ < 2) {
            auto& next = ai_queue_[ai_count_];
            const auto length = value & 0x3FFF8;
            if (next.address > rdram_.size() || length > rdram_.size() - next.address) return false;
            next.remaining = length;
            if (!ai_count_) mi_interrupts |= 4;
            ++ai_count_; ++ai_buffers;
        }
        return true;
    }
    if (physical == 0x0450000C) { mi_interrupts &= ~4u; return true; }
    if (physical == 0x04500010) { ai_dacrate = value & 0x3FFF; return true; }
    if (physical == 0x04500014) { ai_bitrate = value & 0xF; return true; }
    return false;
}
bool BootDevices::complete_idle_pak_dma() {
    // The game's file system waits for two serial interrupts per 32-byte
    // block. Once all guest threads are waiting, the virtual Pak already
    // has the data. Service just the single-port block packets here.
    if (!si_pending_ || !si_direction_ ||
        si_dram_ > rdram_.size() || rdram_.size() - si_dram_ < 64) return false;
    const auto byte = [this](unsigned i) {
        return si_direction_ == 1 ? pif_[i] : rdram_[(si_dram_ + i) ^ 3];
    };
    if (byte(0) != 0xff || byte(39) != 0xfe) return false;
    const bool read = byte(1) == 3 && byte(2) == 33 && byte(3) == 2;
    const bool write = byte(1) == 35 && byte(2) == 1 && byte(3) == 3;
    return (read || write) && complete_si_write();
}

bool BootDevices::complete_si_write() {
    if (!si_pending_) return false;
    if (si_direction_) {
        auto next = pif_;
        if (si_direction_ == 2)
            for (unsigned i = 0; i < 64; ++i) next[i] = rdram_[(si_dram_ + i) ^ 3];
        if (!pif_transfer(next, si_direction_ == 2)) throw std::runtime_error("unsupported PIF packet or command");
        pif_ = next;
        if (si_direction_ == 1) {
            for (unsigned i = 0; i < 64; ++i) rdram_[(si_dram_ + i) ^ 3] = pif_[i];
            ++si_dma_reads;
        } else ++si_dma_writes;
    }
    si_pending_ = false; si_interrupt_ = true; ++si_completions; return true;
}
}
