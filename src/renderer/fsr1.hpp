#pragma once
#include "fsr1.spirv.h"
#include "shaders/FullScreenVS.hlsl.spirv.h"
#include <atomic>
#include <memory>

namespace caper {
namespace {
std::atomic_bool upscale{false};

std::unique_ptr<RenderPipeline> build_upscaler(const RT64::VIRenderer::RenderParams& p) {
    using namespace RT64;
    const auto vs=p.device->createShader(FullScreenVSBlobSPIRV,sizeof(FullScreenVSBlobSPIRV),"VSMain",RenderShaderFormat::SPIRV);
    const auto ps=p.device->createShader(Fsr1BlobSPIRV,sizeof(Fsr1BlobSPIRV),"PSMain",RenderShaderFormat::SPIRV);
    if(!vs || !ps) return {};
    RenderGraphicsPipelineDesc desc;
    desc.vertexShader=vs.get();
    desc.pixelShader=ps.get();
    desc.renderTargetFormat[0]=RenderFormat::B8G8R8A8_UNORM;
    desc.renderTargetBlend[0]=RenderBlendDesc::Copy();
    desc.renderTargetCount=1;
    desc.pipelineLayout=p.shaderLibrary->videoInterfaceLinear.pipelineLayout.get();
    return p.device->createGraphicsPipeline(desc);
}

RenderPipeline* upscaler(const RT64::VIRenderer::RenderParams& p) {
    if(!upscale.load(std::memory_order_relaxed)) return nullptr;
    RenderViewport viewport;
    RenderRect scissor;
    RT64::VIRenderer::getViewportAndScissor(p.swapChain,*p.vi,p.resolutionScale,
        p.downsamplingScale,p.removeBlackBorders,viewport,scissor);
    const auto size=p.vi->fbSize();
    const float width=float(size[0])*p.resolutionScale[0]/p.downsamplingScale;
    const float height=float(size[1])*p.resolutionScale[1]/p.downsamplingScale;
    // At native size or when downsampling keep the selected output filter.
    if(width<1 || height<1 || viewport.width+0.5f<width || viewport.height+0.5f<height ||
       (viewport.width<width+0.5f && viewport.height<height+0.5f)) return nullptr;
    // The presentation worker belongs to one device. It joins before the
    // device is released, so both enabling and teardown are local to it.
    thread_local const auto pipeline=build_upscaler(p);
    return pipeline.get();
}
} // namespace

void use_fsr1(bool enabled) {
    upscale.store(enabled,std::memory_order_relaxed);
}
} // namespace caper
