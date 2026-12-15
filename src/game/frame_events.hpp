#pragma once
#include <cstdint>

// The game submits up to two frames before receiving their completion
// messages. Pair each simulation with its own display list. A VI retrace
// alone may present the same frame again or never submit a new list.
namespace caper::timing {
enum class Event : uint32_t { begin, submit, suspend };
using Handler = void (*)(void*, Event, uint32_t) noexcept;

// Sent when the game packs each joint matrix. A null draw starts the world
// pass and lets the renderer decline all further callbacks for it.
struct Draw {
    uint32_t matrix, object, node;
};
using DrawHandler = bool (*)(void*, const Draw*) noexcept;

struct Subscription {
    void* context = nullptr;
    Handler handle = nullptr;
    DrawHandler draw = nullptr;
};

inline Subscription renderer;

inline bool begin_view() noexcept {
    return renderer.draw && renderer.draw(renderer.context,nullptr);
}

inline void bind(const Draw& draw) noexcept {
    if(renderer.draw) renderer.draw(renderer.context,&draw);
}

inline void notify(Event event, uint32_t display_list = 0) noexcept {
    if (renderer.handle)
        renderer.handle(renderer.context, event, display_list & 0x00ffffffu);
}
} // namespace caper::timing
