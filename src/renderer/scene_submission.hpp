#pragma once
#include "../game/frame_events.hpp"
#include "camera_shot.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace caper::motion {
struct Joint {
    uint64_t owner=0;
    uint32_t node=0, model=0;
};
struct Binding {
    uint32_t matrix;
    Joint joint;
};

// Scene data must travel with the submitted list. Reading the camera or
// the object pool when the RSP starts can pick up the next simulation tick.
struct Submission {
    uint64_t serial=0;
    uint32_t list=0, tick=0;
    CameraShot shot{};
    std::array<int32_t,3> eye{};
    std::vector<Binding> bindings;

    // Segment 2 lets a nested model draw reference another joint of its
    // bundle. Resolve that matrix within this list, never across ticks.
    Joint at(uint32_t matrix) const {
        const auto it=std::lower_bound(bindings.begin(),bindings.end(),matrix,
            [](const Binding& b,uint32_t p){ return b.matrix<p; });
        return it!=bindings.end() && it->matrix==matrix ? it->joint : Joint{};
    }
};

class Submissions {
    Submission writing, reading;
    std::array<Submission,2> pending;
    uint64_t serial=0;
    bool recording=false;

    static uint32_t word(const uint8_t* ram,uint32_t addr) noexcept {
        uint32_t value;
        std::memcpy(&value,ram+addr,sizeof(value));
        return value;
    }

public:
    void reset() noexcept {
        recording=false;
        for(auto& f:pending) f.serial=0;
        ++serial;
    }

    bool begin(const uint8_t* ram,bool usa11) noexcept {
        const uint32_t offset=usa11?0x60:0;
        writing.bindings.clear();
        writing.shot=CameraShot::read(ram,usa11);
        writing.tick=word(ram,0xC0270+offset);
        std::memcpy(writing.eye.data(),ram+0xBB948+offset,sizeof(writing.eye));
        recording=true;
        return true;
    }

    void bind(const uint8_t* ram,const timing::Draw& draw) noexcept {
        if(!recording) return;
        const auto matrix=draw.matrix&0xffffffu;
        const auto address=draw.object-0x80000000u;
        const auto node=draw.node-0x80000000u;
        // Object::id is assigned on creation, so a freed slot reused by
        // another instance of the same model cannot inherit its movement.
        if(address>0x7ffffc || (address&3) || node>0x7ffffc-0x88 || (node&3) ||
           matrix>0x7fffc0 || (!writing.bindings.empty() && writing.bindings.back().matrix>=matrix)) {
            recording=false;
            return;
        }
        const uint64_t owner=(uint64_t(word(ram,address))<<32)|draw.object;
        try {
            writing.bindings.push_back({matrix,{owner,draw.node,word(ram,node+0x88)}});
        } catch(...) {
            recording=false;
        }
    }

    void submit(uint32_t list) noexcept {
        ++serial;
        for(auto& f:pending) if(f.list==list) f.serial=0;
        if(!recording) return;
        recording=false;
        writing.serial=serial;
        writing.list=list;
        std::swap(writing,pending[serial%pending.size()]);
    }

    const Submission* take(uint32_t list) noexcept {
        for(auto& f:pending) if(f.serial && f.list==list) {
            std::swap(reading,f);
            f.serial=0;
            return &reading;
        }
        return nullptr;
    }
};
} // namespace caper::motion
