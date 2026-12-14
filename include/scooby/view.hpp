#pragma once
#include <cstdint>

namespace scooby::view {
// The VI displays a 480 x 240 framebuffer on a 4:3 screen. RT64 scales
// the horizontal rendering area relative to the *framebuffer*, while its
// output viewport starts at 4:3. Express both operations as a width factor.
inline constexpr double reference = 4.0/3.0;
inline constexpr double widest = 32.0/9.0;
inline constexpr uint32_t unit = 65536;

constexpr double width_factor(int aspect, uint32_t width, uint32_t height) {
    switch (aspect) {
    case 1: return (16.0/9.0)/reference;
    case 2: return (16.0/10.0)/reference;
    case 3: return (21.0/9.0)/reference;
    case 4: return widest/reference;
    case 5:
        if (height) {
            const double ratio = double(width)/height;
            if (ratio > reference) return (ratio < widest ? ratio : widest)/reference;
        }
    }
    return 1.0;
}

constexpr uint32_t fixed_width(double factor) {
    return uint32_t(factor*unit+0.5);
}

// Only widen the horizontal half-frustum during scene sorting.
// Leave the camera itself untouched. Other readers
// position objects, and the HUD and inventory have separate cameras.
constexpr uint32_t scene_limit(uint32_t camera, uint32_t tangent, uint32_t scale, unsigned revision) {
    const uint32_t world=revision?0x800BB7F0u:0x800BB790u;
    if(camera!=world || scale<=unit || scale>fixed_width(widest/reference)) return tangent;
    const uint64_t scaled=(uint64_t(tangent)*scale+unit-1)/unit;
    return scaled<=INT32_MAX?uint32_t(scaled):tangent;
}
} // namespace scooby::view
