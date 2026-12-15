#pragma once
#include "../camera_shot.hpp"
#include <array>
#include <cstdint>

namespace RT64 {
    struct Application;
    struct FramebufferRenderer;
    struct Workload;
    struct WorkloadQueue;
    struct GameFrame;
    struct RenderWorker;
    struct RenderTarget;
    struct VIRenderer;
}
namespace plume {
    struct RenderTexture;
    struct RenderViewport;
}

namespace caper::dlssg {
// Called on the game thread, before RT64 assigns the next workload ID.
void mark_hud(RT64::Application& app) noexcept;
void capture_scene(RT64::Application& app,bool enabled,const CameraShot& shot) noexcept;
void discard_scene() noexcept;

// Workload thread. Record the world before the first HUD camera changes it.
bool begin_workload(const RT64::Workload& workload) noexcept;
void motion_transforms(const RT64::GameFrame& frame,RT64::WorkloadQueue& queue) noexcept;
void trace_workload(const RT64::Workload& workload,bool matched) noexcept;
extern thread_local uint32_t last_world_call;
bool capture_draw(RT64::FramebufferRenderer& renderer,RT64::RenderWorker& worker,
                  RT64::RenderTarget& color,RT64::RenderTarget& depth,
                  const ::plume::RenderViewport& viewport,uint32_t index,bool depth_read) noexcept;

void begin_present(uint64_t workload_id) noexcept;
void submitted() noexcept;
void release_resources() noexcept;
} // namespace caper::dlssg
