#pragma once
#include <array>
#include <cstdint>
#include <cstring>

namespace caper {
// Renderer-only tag for RT64's perspective group. Never written to RDRAM.
inline constexpr uint32_t worldCameraId=0xC6400001;

// The player and the cutscene director each reuse a single matrix for all
// their shots. The RSP sees only its rotation. Objects are already relative
// to the eye, so blending two parallel views can fly through a wall.
struct CameraShot {
    uint32_t episode=0, room=0, camera=0;
    std::array<uint32_t,15> pose{};

    bool operator==(const CameraShot& other) const {
        return episode==other.episode && room==other.room &&
               camera==other.camera && pose==other.pose;
    }
    bool operator!=(const CameraShot& other) const { return !(*this==other); }

    static CameraShot read(const uint8_t* ram,bool usa11) {
        if(!ram) return {};
        // Aligned words in the 8 MiB word-swapped guest memory. Only the
        // linked globals move between revisions. Pointers are already final.
        const uint32_t offset=usa11?0x60:0;
        const auto word=[&](uint32_t address) {
            uint32_t value;
            std::memcpy(&value,ram+address+offset,sizeof(value));
            return value;
        };
        CameraShot shot{word(0xBB970),word(0xBB060),word(0xC0268)};
        // geometry/chase.h has a moving camera. Keep interpolating its path
        // and let the view-angle test catch abrupt changes of direction.
        if(shot.camera==0x80095610u+offset) return shot;

        // geometry/camera.cpp writes the fixed-point basis at 0x00..0x2f
        // and the eye at 0x30..0x3b. The final matrix word is unused.
        const uint32_t address=shot.camera-0x80000000u;
        if(!(address&3) && address<=(8u<<20)-sizeof(shot.pose))
            std::memcpy(shot.pose.data(),ram+address,sizeof(shot.pose));
        return shot;
    }
};
} // namespace caper
