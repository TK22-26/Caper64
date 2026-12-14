#pragma once
#include "capture.hpp"
#include "render/rt64_vi_renderer.h"

namespace caper::dlssg {
void compose(uint64_t workload_id,const RT64::VIRenderer::RenderParams& params,
             ::plume::RenderTexture* backbuffer,bool single_frame) noexcept;
}
