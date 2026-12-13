#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <span>

namespace scooby {
// Narrow post-IPL boot device state. Completion is explicit, with no claim of
// hardware cycle timing. Unsupported registers/commands return false.
class BootDevices {
public:
    bool read_word(uint32_t physical, uint32_t& value);
    bool write_word(uint32_t physical, uint32_t value);
    bool complete_si_write();
    bool complete_idle_pak_dma();
    void attach_rdram(std::span<uint8_t> wordswapped) { rdram_ = wordswapped; }
    void attach_rom(std::span<const uint8_t> canonical) { rom_ = canonical; }
    std::function<bool(std::array<uint8_t,64>&, bool)> pif_transfer;
    std::function<uint32_t()> pif_read_delay;
    void seed_pif_word(unsigned offset, uint32_t value);
    uint32_t pif_word(unsigned offset) const;
    uint32_t si_status() const;
    void advance(uint64_t count_ticks);
    void set_compare(uint32_t value);
    uint32_t compare() const { return compare_; }
    uint64_t ticks() const { return ticks_; }
    bool timer_pending() const { return timer_pending_; }
    bool boot_terminated() const { return boot_terminated_; }
    bool si_pending() const { return si_pending_; }
    unsigned si_writes = 0, si_completions = 0, pif_reads = 0;
    unsigned si_dma_reads = 0, si_dma_writes = 0;
    unsigned pi_dma_reads = 0;
    uint64_t pi_bytes = 0;
    enum class PiDmaTiming { Deferred, Immediate };
    PiDmaTiming pi_dma_timing = PiDmaTiming::Deferred;
    uint32_t pi_dram = 0, pi_cart = 0;
    std::array<uint8_t,8192> rsp_memory{}; // canonical byte order, DMEM then IMEM.
    uint32_t sp_status = 1, sp_pc = 0;
    bool rsp_started = false;
    unsigned sp_dma_reads = 0, sp_dma_writes = 0;
    // PI values come from a separately verified post-IPL reference.
    std::array<uint32_t, 8> pi_domains{};
    uint32_t ai_control = 0, ai_dacrate = 0, ai_bitrate = 0;
    std::function<void(uint32_t)> audio_sample; // canonical signed 16-bit stereo word.
    uint64_t ai_samples = 0;
    unsigned ai_buffers = 0, ai_completed = 0;
    std::array<uint32_t, 14> vi{};
    uint32_t mi_mask = 0, mi_interrupts = 0;
    uint32_t pending_interrupts() const { return mi_interrupts | (si_interrupt_ ? 2u : 0); }
    uint32_t cpu_cause() const { return ((pending_interrupts() & mi_mask) ? 0x400u : 0) | (timer_pending_ ? 0x8000u : 0); }
private:
    bool complete_pi_read();
    std::array<uint8_t, 64> pif_{};
    bool si_pending_ = false, si_interrupt_ = false, boot_terminated_ = false;
    uint64_t ticks_ = 0, compare_at_ = 0, video_phase_ = 0;
    bool compare_set_ = false, timer_pending_ = false;
    uint32_t compare_ = 0;
    unsigned vi_line_ = 0, vi_field_ = 0, vi_leap_ = 0;
    std::span<uint8_t> rdram_;
    uint32_t si_dram_ = 0;
    uint64_t si_complete_at_ = 0;
    unsigned si_direction_ = 0; // 0 word, 1 PIF->RDRAM, 2 RDRAM->PIF.
    std::span<const uint8_t> rom_;
    uint32_t pi_length_ = 0;
    uint64_t pi_complete_at_ = 0;
    bool pi_busy_ = false, pi_error_ = false;
    uint32_t sp_address_ = 0, sp_dram_ = 0, sp_length_ = 0xFF8, sp_semaphore_ = 0;
    struct AudioBuffer { uint32_t address=0, remaining=0; } ai_queue_[2];
    unsigned ai_count_ = 0;
    uint64_t ai_phase_ = 0;
    bool ai_carry_ = false;
};
}
