#pragma once
#include "capture.hpp"
#include "render/rt64_vi_renderer.h"

namespace caper::dlssg {
bool repeat_frame(uint64_t workload_id,const RT64::VI& vi,const ::plume::RenderTexture* color) noexcept;
void compose(uint64_t workload_id,const RT64::VIRenderer::RenderParams& params,
             ::plume::RenderTexture* backbuffer,bool single_frame) noexcept;
}
