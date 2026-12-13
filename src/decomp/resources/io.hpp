#pragma once
#include "resource_calls.hpp"

namespace recovered::io {
using namespace resources;

// Static work areas belonging to the title, with layouts shared by both
// cartridges. OSMesgQueue buffers and thread stacks reside in guest memory.
constexpr Address scheduler = revision(0x800C0DC0,0x800C0E20);
constexpr Address retrace_messages = revision(0x800C0768,0x800C07C8);
constexpr Address cart_queue = revision(0x80095650,0x800956B0);
constexpr Address pad_queue = cart_queue+0x20;
constexpr Address serial_queue = cart_queue+0x38;
constexpr Address status = cart_queue+0x90;
constexpr Address motor_data = cart_queue+0xa0;
constexpr Address pad_thread = cart_queue+0x240;
constexpr Address pad_client = cart_queue+0x3f0;
constexpr Address pad_samples = cart_queue+0x458;
constexpr Address pad_request = cart_queue+0x470;
constexpr Address pad_count = cart_queue+0x480;
constexpr Address serial_busy = revision(0x800C0648,0x800C06A8);

constexpr Address create_queue = revision(0x80076560,0x800765B0);
constexpr Address receive = revision(0x800766D0,0x80076720);
constexpr Address send = revision(0x80076800,0x80076850);
constexpr Address subscribe = revision(0x80076930,0x80076980);
constexpr Address create_thread = revision(0x80077840,0x80077890);
constexpr Address start_thread = revision(0x80077A00,0x80077A50);
constexpr Address add_client = revision(0x800552D8,0x80055300);
constexpr Address remove_client = revision(0x80055330,0x80055358);
constexpr Address get_queue = revision(0x80055958,0x800559A8);
constexpr Address lock = revision(0x80055A70,0x80055AC0);
constexpr Address unlock = revision(0x80055AD4,0x80055B24);
constexpr Address init_pak = revision(0x8007A150,0x8007A1B0);
constexpr Address init_motor = revision(0x80078F04,0x80078F64);
constexpr Address transfer = 0x80054B88;
constexpr Address black = revision(0x80078AE0,0x80078B30);
constexpr Address vi_worker = 0x800551D4;
constexpr Address audio_worker = 0x80054F28;
constexpr Address graphics_worker = revision(0x80055078,0x8005507C);
constexpr Address pad_worker = revision(0x800555C0,0x800555E0);

inline void spawn(Frame& f, Address thread, uint32_t id, Address proc,
                  Address arg, Address stack, uint32_t priority) {
    f.mem.put32(f.sp+16,stack);
    f.mem.put32(f.sp+20,priority);
    f.call(create_thread,thread,id,proc,arg);
    f.call(start_thread,thread);
}
} // namespace recovered::io
