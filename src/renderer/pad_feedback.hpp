#pragma once
#include <cstdint>
#include <cstring>

namespace caper {
// Both revisions probe Rumble Paks, but their controller workers ignore the
// motor messages. Keep the Controller Pak attached. Observe actual courage
// changes in RDRAM on the game thread without modifying the running game.
class PadFeedback {
    uint32_t body=0, room=0, tick=0, courage=0;
    int device=0;
public:
    template<class Window>
    void reset(Window& window) {
        if(body)window.stop_rumble();
        body=0;
    }

    template<class Window>
    void sample(Window& window,const uint8_t* ram,bool usa11,int selected,int strength) {
        if(!strength || !selected) { reset(window);return; }
        // The renderer receives word-swapped 8 MiB RDRAM. These aligned
        // fields are defined in player/{player.hpp,scene.hpp,room_loop.cpp}.
        const auto read=[&](uint32_t offset) {
            uint32_t value;
            std::memcpy(&value,ram+offset+(usa11?0x60:0),sizeof(value));
            return value;
        };
        const uint32_t player=read(0xBBA20), updates=read(0xBB240), value=read(0xBAF94);
        const uint32_t scene=read(0xBB970)*32+read(0xBB060);
        // Ignore attract mode, transitions, hidden HUDs and initial setup.
        if(!updates || value>7 || player<0x80000000 || player>=0x80800000 ||
           read(0xBB468) || read(0xBFB28) || read(0xB2DE4) || read(0xBAF90) || read(0xBAFB4)) {
            reset(window);
            return;
        }
        if(body!=player || room!=scene || device!=selected || updates<tick) {
            reset(window);
        } else if(value<courage) {
            window.rumble(selected,uint16_t(620*strength),uint16_t(390*strength),value ? 150 : 250);
        } else if(value==courage+1) {
            window.rumble(selected,uint16_t(95*strength),uint16_t(300*strength),65);
        }
        body=player;
        room=scene;
        tick=updates;
        courage=value;
        device=selected;
    }
};
} // namespace caper
