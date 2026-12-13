#pragma once
#include "scene.hpp"

namespace recovered::player::audio {
using scene::data;
using scene::engine;
constexpr Address listener = data(0x80094694), orientation = data(0x800946A0);
constexpr Address emitterList = data(0x80094690);
constexpr Address stopVoice = engine(0x8006A0F4), startVoice = engine(0x80069E90);
constexpr Address voicePlaying = engine(0x8006A1A8);
constexpr Address setOption = engine(0x8006A3CC), setVolume = engine(0x8006A200);
constexpr Address setPan = engine(0x8006A260), setPitch = engine(0x8006A2D0);
constexpr Address spatialize = 0x8003910C, doppler = 0x80039354, testRegion = 0x800396A0;

namespace source {
constexpr Word pitch=0, position=4, level=0x10, pan=0x14, distance=0x18;
constexpr Word sound=0x38, parameter=0x3C, voice=0x40, next=0x44;
constexpr Word frozen=0x4C, useRegion=0x54, body=0x58;
}

inline double constant(Memory mem,Address address) {
    return std::bit_cast<double>(uint64_t(load_doubleword(mem.ram,extend(address),0)));
}

inline float limitPitch(Memory mem,recomp_context& cpu,float value,Address maximum) {
    cpu.f2.d=constant(mem,maximum);
    cpu.f0.d=double(value);
    if(cpu.f2.d<cpu.f0.d) value=12.0f;
    cpu.f2.d=constant(mem,maximum+8);
    cpu.f0.d=double(value);
    if(cpu.f0.d<cpu.f2.d) value=-12.0f;
    return value;
}
} // namespace recovered::player::audio
