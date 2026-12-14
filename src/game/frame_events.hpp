#pragma once
#include <cstdint>

// The game submits up to two frames before receiving their completion
// messages. Pair each simulation with its own display list. A VI retrace
// alone may present the same frame again or never submit a new list.
namespace caper::timing {
enum class Event : uint32_t { begin, submit, suspend };
using Handler = void (*)(void*, Event, uint32_t) noexcept;

struct Subscription {
    void* context = nullptr;
    Handler handle = nullptr;
};

inline Subscription renderer;

inline void notify(Event event, uint32_t display_list = 0) noexcept {
    if (renderer.handle)
        renderer.handle(renderer.context, event, display_list & 0x00ffffffu);
}
} // namespace caper::timing
