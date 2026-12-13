#pragma once
#include "boot_host.h"
#include "scooby/boot_devices.hpp"
#include <array>
#include <optional>

namespace caper::os {

// Only two guest routines write the TLB. Boot invalidates slots 0..30
// and installs one pair of 4 KiB pages in slot 31. All writes are global.
class TranslationBuffer {
    struct Pair {
        uint32_t virtual_base = 0;
        uint32_t even = 0, odd = 0;
    };
    std::array<Pair, 32> pages{};
public:
    void unmap_user_pages();
    void map_debug_port();
    uint32_t probe(uint32_t address) const;
};

struct Exception {
    uint32_t cause;
    // A suspended native stack has no guest instruction pointer. Preserve
    // the saved guest fields unless the exception supplies exact values.
    std::optional<uint32_t> pc{};
    uint32_t bad_address = 0;
    std::optional<uint32_t> fpcsr{};
};

// The event helper consumes an offset into the table of (queue, message)
// pairs. The interrupt vector and a direct call share this implementation.
void send_event(uint8_t* ram, recomp_context& cpu);

// Saves the interrupted thread, acknowledges pending sources and arranges
// the run queue. The host performs the final fiber dispatch.
void handle_exception(uint8_t* ram, scooby::BootDevices& devices, uint32_t running,
                      const recomp_context& interrupted, Exception& exception,
                      void (*video_retrace)());
} // namespace caper::os
