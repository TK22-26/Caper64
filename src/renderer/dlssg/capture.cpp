#include "compose.hpp"
#include "hle/rt64_application.h"
#include "render/rt64_framebuffer_renderer.h"
#include "plume_vulkan.h"
#include "streamline.hpp"
#include "camera.hpp"
#include "passes.hpp"
#include <atomic>
#include <cstdio>
#include <mutex>

namespace caper::dlssg {
using namespace detail;
using namespace ::plume;
using namespace RT64;

// RT64 may queue several workloads before a VI and may repeat a paused
// present. Never attach inputs to a different workload, even for the same
// framebuffer address.
struct Scene {
    uint64_t id=0;
    uint32_t hud_start=0;
    std::array<uint32_t,3> shot{};
    bool active=false,cut=true;
};

struct Captured {
    Scene scene{};
    Camera camera{};
    RenderTexture* color=nullptr;
    std::shared_ptr<Planes> images;
};

namespace {
std::mutex lock;
std::array<Scene,WORKLOAD_QUEUE_SIZE> scenes{};
uint64_t marker_id=0;
uint32_t marker_call=0;
Captured captured{};

// The workload queue owns the first pass and the present queue owns the
// second. Both workers are joined before release_resources destroys them.
struct Recording {
    struct Surface {
        uint32_t projection=UINT32_MAX,address=0;
    };
    Scene scene{};
    const Workload* workload=nullptr;
    uint32_t main_projection=UINT32_MAX;
    std::vector<Surface> surfaces;
    std::unique_ptr<Passes> pass;
} recording;

struct Display {
    Captured frame{};
    std::unique_ptr<Passes> pass;
    std::unique_ptr<Planes> images;
    std::unique_ptr<VIRenderer> vi;
    VulkanDevice* device=nullptr;
    VulkanQueue* queue=nullptr;
    uint64_t previous=0;
    VI previous_vi{};
    const RenderTexture* previous_color=nullptr;
    bool tagged=false;

    bool wait() noexcept {
        if(!tagged) return true;
        tagged=false;
        if(wait_for_inputs(device->vk)) return true;
        // If the proxy did not provide a completion point, drain its
        // presenting queue. Never write another frame through a failed wait.
        const std::scoped_lock guard(*queue->mutex);
        vkQueueWaitIdle(queue->vk);
        return false;
    }
} display;

void report(const char* message) noexcept {
    static std::atomic_flag once=ATOMIC_FLAG_INIT;
    if(!once.test_and_set()) std::fprintf(stderr,"Frame generation unavailable. %s\n",message);
}

bool projection_available(const DrawData& data,uint32_t i) {
    return i<data.prevViewProjTransforms.size() && i<data.rspViewports.size() &&
           float(data.rspViewports[i].scale.z)>0.0f;
}
} // namespace

thread_local uint32_t last_world_call=UINT32_MAX;

void mark_hud(Application& app) noexcept {
    const auto& queue=*app.workloadQueue;
    const auto& pending=queue.workloads[queue.writeCursor];
    // A queued draw receives its call index when the next state change
    // flushes it. Count it without adding a flush to the original list.
    const std::scoped_lock guard(lock);
    marker_id=app.state->workloadId+1;
    marker_call=pending.gameCallCount+uint32_t(app.state->drawCall.triangleCount!=0);
}

void capture_scene(Application& app,bool enabled,const std::array<uint32_t,3>& shot) noexcept {
    const uint64_t id=app.state->workloadId+1;
    const std::scoped_lock guard(lock);
    const bool valid=enabled && marker_id==id && marker_call>0;
    const auto& previous=scenes[(id-1)%scenes.size()];
    const bool cut=!previous.active || previous.id+1!=id || previous.shot!=shot;
    scenes[id%scenes.size()]={id,marker_call,shot,valid,cut};
    marker_id=0;
}

void discard_scene() noexcept {
    const std::scoped_lock guard(lock);
    marker_id=0;
    scenes={};
    captured.scene.active=false;
}

bool begin_workload(const Workload& workload) noexcept {
    render_begin(workload.workloadId);
    recording.scene={};
    if(workload.paused || !requested() || !supported() || status()==Status::Paused) return false;
    const std::scoped_lock guard(lock);
    const auto& scene=scenes[workload.workloadId%scenes.size()];
    if(workload.workloadId==scene.id) recording.scene=scene;
    return recording.scene.active;
}

void motion_transforms(const GameFrame& frame,WorkloadQueue& queue) noexcept {
    // RT64 deliberately snaps interpolation when an object accelerates or
    // reverses. For motion vectors we need the measured displacement between
    // the two real frames, even on the first frame after a change of direction.
    const auto& scene=recording.scene;
    if(!scene.active || scene.cut) return;
    for(uint32_t index:frame.workloads) {
        auto& workload=queue.workloads[index];
        if(workload.workloadId!=scene.id || index>=frame.frameMap.workloads.size()) continue;
        const auto& map=frame.frameMap.workloads[index];
        if(!map.mapped || map.prevWorkloadIndex>=queue.workloads.size()) continue;
        const auto& previous=queue.workloads[map.prevWorkloadIndex];
        if(previous.workloadId+1!=scene.id) continue;
        const auto& source=previous.drawData.worldTransforms;
        auto& target=workload.drawData.prevWorldTransforms;
        for(size_t t=0;t<target.size() && t<map.transforms.size();++t) {
            const auto& match=map.transforms[t];
            if(match.mapped && match.prevTransformIndex<source.size())
                target[t]=source[match.prevTransformIndex];
        }
    }
}

void trace_workload(const Workload& workload,bool matched) noexcept {
    last_world_call=UINT32_MAX;
    auto& r=recording;
    if(!matched || !r.scene.active || workload.workloadId!=r.scene.id) return;
    const auto& buffers=workload.outputBuffers;
    if(!buffers.worldPosBuffer.computedSize || !buffers.worldVelBuffer.computedSize) return;
    try {
        r.workload=&workload;
        r.surfaces.assign(workload.gameCallCount,{});
        uint32_t main_count=0,main_address=0;
        // Find the room projection, skipping later HUD actors, 2D images
        // and unrelated offscreen effects. A projection can span FB pairs.
        for(uint32_t f=0;f<workload.fbPairCount;++f) {
            const auto& pair=workload.fbPairs[f];
            if(!pair.depthWrite && !pair.depthRead) continue;
            for(uint32_t p=0;p<pair.projectionCount;++p) {
                const auto& proj=pair.projections[p];
                if(proj.type!=Projection::Type::Perspective ||
                   !projection_available(workload.drawData,proj.transformsIndex)) continue;
                uint32_t triangles=0;
                for(uint32_t c=0;c<proj.gameCallCount;++c) {
                    const auto& call=proj.gameCalls[c].callDesc;
                    if(call.callIndex>=r.scene.hud_start || call.callIndex>=r.surfaces.size()) continue;
                    if(!call.triangleCount) continue;
                    r.surfaces[call.callIndex]={proj.transformsIndex,pair.colorImage.address};
                    if(call.otherMode.zUpd()) triangles+=call.triangleCount;
                }
                if(triangles>main_count) {
                    main_count=triangles;
                    main_address=pair.colorImage.address;
                    r.main_projection=proj.transformsIndex;
                }
            }
        }
        if(!main_count) return;
        for(uint32_t i=0;i<r.surfaces.size();++i) {
            const auto& surface=r.surfaces[i];
            if(surface.projection!=UINT32_MAX && surface.address==main_address) last_world_call=i;
        }
    } catch(const std::exception& e) { report(e.what()); }
}

bool capture_draw(FramebufferRenderer& renderer,RenderWorker& worker,
                  RenderTarget& color,RenderTarget& depth,
                  const RenderViewport& viewport,uint32_t index,bool depth_read) noexcept {
    auto& r=recording;
    last_world_call=UINT32_MAX;
    const auto& data=r.workload->drawData;
    const auto& buffers=r.workload->outputBuffers;
    if(!color.texture || !depth.texture || color.usesResolve() || depth.usesResolve() ||
       color.width!=depth.width || color.height!=depth.height || !color.width || !color.height ||
       color.resolutionScale.x<=0 || color.resolutionScale.y<=0 ||
       viewport.width<=0 || viewport.height<=0 || color.downsampleMultiplier!=1) return false;
    const uint32_t primary=r.main_projection;
    Camera camera{};
    if(!camera_data(camera,data,primary,r.scene.cut)) return false;
    const std::scoped_lock guard(lock);
    const auto& scene=scenes[r.scene.id%scenes.size()];
    if(scene.id!=r.scene.id || !scene.active) return false;

    // The VI's private presentation pass retains a reference until its GPU
    // fence signals. A skipped/delayed VI must never race a buffer rewrite.
    auto& images=captured.images;
    if(images && images.use_count()!=1) return false;
    captured.scene.active=false;
    try {
        if(!r.pass) r.pass=std::make_unique<Passes>(worker.device,false);
        if(!images || !images->matches(color.width,color.height,color.format)) {
            images=std::make_shared<Planes>(worker.device,color.width,color.height,color.format,false);
            r.scene.cut=true;
        }
    } catch(const std::exception& e) { report(e.what());return false; }

    auto& pass=*r.pass;
    auto* list=worker.commandList.get();
    pass.inputs.setTexture(0,depth.texture.get(),RenderTextureLayout::SHADER_READ);
    pass.inputs.setBuffer(1,buffers.worldPosBuffer.buffer.get(),buffers.worldPosBuffer.computedSize,
                          RenderBufferStructuredView(sizeof(float)*4));
    pass.inputs.setBuffer(2,buffers.worldVelBuffer.buffer.get(),buffers.worldVelBuffer.computedSize,
                          RenderBufferStructuredView(sizeof(float)*4));

    // Preserve pre-HUD color and sample the actual depth target, including
    // alpha tests. Restore the original attachments before the HUD resumes.
    const RenderTextureBarrier copies[]={
        {color.texture.get(),RenderTextureLayout::COPY_SOURCE},
        {images->scene.get(),RenderTextureLayout::COPY_DEST}
    };
    list->barriers(RenderBarrierStage::COPY,copies,2);
    list->copyTexture(images->scene.get(),color.texture.get());
    const RenderBufferBarrier geometry[]={
        {buffers.worldPosBuffer.buffer.get(),RenderBufferAccess::READ},
        {buffers.worldVelBuffer.buffer.get(),RenderBufferAccess::READ}
    };
    const RenderTextureBarrier inputs[]={
        {images->scene.get(),RenderTextureLayout::SHADER_READ},
        {color.texture.get(),RenderTextureLayout::COLOR_WRITE},
        {depth.texture.get(),RenderTextureLayout::SHADER_READ},
        {images->motion.get(),RenderTextureLayout::COLOR_WRITE},
        {images->depth.get(),RenderTextureLayout::COLOR_WRITE}
    };
    list->barriers(RenderBarrierStage::GRAPHICS,geometry,2,inputs,5);
    list->setFramebuffer(images->raster.get());

    const auto& z=data.rspViewports[primary];
    Draw draw{};
    draw.size[0]=viewport.width/float(color.resolutionScale.x);
    draw.size[1]=viewport.height/float(color.resolutionScale.y);
    draw.size[2]=viewport.width;
    draw.size[3]=viewport.height;
    draw.z_range[0]=float(z.scale.z);
    draw.z_range[1]=float(z.translate.z);
    std::copy_n(camera.clipToPrevClip,16,draw.transform);
    pass.fullscreen(list,RenderViewport(0,0,float(color.width),float(color.height)),&draw);
    list->setViewports(viewport);
    list->setPipeline(pass.objects.get());
    list->setVertexBuffers(0,renderer.indexedVertexViews.data(),1,renderer.vertexInputSlots.data());
    for(uint32_t i=0;i<=index;++i) {
        const auto& call=renderer.instanceDrawCallVector[i];
        if(call.type!=InstanceDrawCall::Type::IndexedTriangles) continue;
        const auto& tris=call.triangles;
        if(!tris.faceCount || tris.scissor.isEmpty() || !tris.shaderDesc.otherMode.zUpd()) continue;
        const auto call_index=renderer.renderIndicesVector[i].instanceIndex;
        if(call_index>=r.surfaces.size()) continue;
        const auto surface=r.surfaces[call_index];
        if(surface.address!=color.addressForName || surface.projection==UINT32_MAX) continue;
        if(!store_matrix(draw.transform,data.prevViewProjTransforms[surface.projection])) continue;
        const auto& vp=data.rspViewports[surface.projection];
        draw.viewport[0]=float(vp.scale.x);
        draw.viewport[1]=float(vp.scale.y);
        draw.viewport[2]=float(vp.translate.x);
        draw.viewport[3]=float(vp.translate.y);
        draw.adjustment[0]=float(tris.screenScale.x);
        draw.adjustment[1]=float(tris.screenScale.y);
        draw.adjustment[2]=float(tris.screenOffset.x);
        draw.adjustment[3]=float(tris.screenOffset.y);
        list->setScissors(tris.scissor);
        list->setIndexBuffer(tris.vertexTestZ ? &renderer.testZIndexBufferView : &renderer.indexBufferView);
        list->setGraphicsPushConstants(0,&draw);
        list->drawIndexedInstanced(tris.faceCount*3,1,tris.indexStart,0,0);
    }
    const RenderTextureBarrier restore[]={
        {depth.texture.get(),depth_read?RenderTextureLayout::DEPTH_READ:RenderTextureLayout::DEPTH_WRITE},
        {images->motion.get(),RenderTextureLayout::SHADER_READ},
        {images->depth.get(),RenderTextureLayout::SHADER_READ}
    };
    list->barriers(RenderBarrierStage::GRAPHICS,restore,3);
    captured.scene=r.scene;
    captured.camera=camera;
    captured.color=color.texture.get();
    return true;
}

void begin_present(uint64_t workload_id) noexcept {
    present_workload(workload_id);
}

// The room loop draws every other retrace. The VI can change its scanline
// or origin while RT64 still displays the same rendered texture. Presenting
// it a second time would turn off generation and reset motion history.
bool repeat_frame(uint64_t id,const VI& vi,const RenderTexture* color) noexcept {
    return id && display.previous==id && color && display.previous_color==color &&
           display.previous_vi.status.word==vi.status.word && display.previous_vi.compatibleWith(vi) &&
           already_presented(id);
}

namespace {
bool present_frame(uint64_t id,const VIRenderer::RenderParams& params,RenderTexture* backbuffer) {
    auto& d=display;
    {
        const std::scoped_lock guard(lock);
        if(!captured.scene.active || captured.scene.id!=id || captured.color!=params.texture ||
           !captured.images || !params.texture || d.previous==id) return false;
        d.frame=captured;
    }
    const auto& local=*d.frame.images;
    if(params.downsamplingScale!=1 || params.textureWidth!=local.width || params.textureHeight!=local.height)
        return false;
    const auto width=params.swapChain->getWidth(),height=params.swapChain->getHeight();
    RenderViewport viewport;
    RenderRect crop;
    VIRenderer::getViewportAndScissor(params.swapChain,*params.vi,params.resolutionScale,1,
                                      params.removeBlackBorders,viewport,crop);
    if(!width || !height || crop.isEmpty() || viewport.width<=0 || viewport.height<=0) return false;
    const auto size=params.vi->fbSize();
    const float source_width=float(size.x)*float(params.resolutionScale.x);
    const float source_height=float(size.y)*float(params.resolutionScale.y);
    if(source_width<=0 || source_height<=0 || source_width>local.width+1 || source_height>local.height+1)
        return false;

    auto* list=params.commandList;
    auto* vk=static_cast<VulkanCommandList*>(list);
    d.device=static_cast<VulkanDevice*>(params.device);
    d.queue=vk->queue->queue;
    if(!d.wait()) return false;
    auto& out=d.images;
    const auto bgra=RenderFormat::B8G8R8A8_UNORM;
    bool reset=d.frame.scene.cut || d.previous+1!=id;
    if(!d.pass) d.pass=std::make_unique<Passes>(params.device,true);
    if(!d.vi) d.vi=std::make_unique<VIRenderer>();
    if(!out || !out->matches(width,height,bgra)) {
        out=std::make_unique<Planes>(params.device,width,height,bgra,true);
        reset=true;
    }

    // Re-run exactly the selected VI filtering, gamma and optional FSR on
    // the clean copy. A different descriptor set preserves the original VI.
    auto clean=params;
    clean.texture=local.scene.get();
    list->barriers(RenderBarrierStage::GRAPHICS,
                   RenderTextureBarrier(out->scene.get(),RenderTextureLayout::COLOR_WRITE));
    list->setFramebuffer(out->background.get());
    list->clearColor();
    d.vi->render(clean);
    const RenderTextureBarrier barriers[]={
        {backbuffer,RenderTextureLayout::SHADER_READ},
        {out->scene.get(),RenderTextureLayout::SHADER_READ},
        {out->motion.get(),RenderTextureLayout::COLOR_WRITE},
        {out->depth.get(),RenderTextureLayout::COLOR_WRITE},
        {out->ui.get(),RenderTextureLayout::COLOR_WRITE}
    };
    list->barriers(RenderBarrierStage::GRAPHICS,barriers,5);
    auto& pass=*d.pass;
    pass.inputs.setTexture(0,local.motion.get(),RenderTextureLayout::SHADER_READ);
    pass.inputs.setTexture(1,local.depth.get(),RenderTextureLayout::SHADER_READ);
    pass.inputs.setTexture(2,out->scene.get(),RenderTextureLayout::SHADER_READ);
    pass.inputs.setTexture(3,backbuffer,RenderTextureLayout::SHADER_READ);
    const Layout params_out={
        {viewport.x,viewport.y,viewport.width,viewport.height},
        {float(crop.left),float(crop.top),float(crop.right),float(crop.bottom)},
        {source_width,source_height,float(local.width),float(local.height)}
    };
    list->setFramebuffer(out->raster.get());
    pass.fullscreen(list,RenderViewport(0,0,float(width),float(height)),&params_out);
    const RenderTextureBarrier ready[]={
        {out->motion.get(),RenderTextureLayout::SHADER_READ},
        {out->depth.get(),RenderTextureLayout::SHADER_READ},
        {out->ui.get(),RenderTextureLayout::SHADER_READ}
    };
    list->barriers(RenderBarrierStage::GRAPHICS_AND_COMPUTE,ready,3);
    Inputs inputs{};
    inputs.motion=image(out->motion.get());
    inputs.depth=image(out->depth.get());
    inputs.hudless=image(out->scene.get());
    inputs.ui=image(out->ui.get());
    inputs.camera=d.frame.camera;
    inputs.reset=reset;
    d.tagged=true;
    if(!prepare(vk->vk,inputs)) return false;
    d.previous=id;
    d.previous_vi=*params.vi;
    d.previous_color=params.texture;
    return true;
}
} // namespace

void compose(uint64_t id,const VIRenderer::RenderParams& params,RenderTexture* backbuffer,bool single_frame) noexcept {
    try {
        if(single_frame && wants_inputs() && present_frame(id,params,backbuffer)) return;
    } catch(const std::exception& e) { report(e.what()); }
    display.previous=0;
    skip();
}

void submitted() noexcept {
    // PresentQueue has waited for its GPU fence. Streamline sees only the
    // four private output images, so the workload targets can be reused.
    display.frame={};
}

void release_resources() noexcept {
    display.wait();
    display=Display{};
    captured={};
    recording=Recording{};
    discard_scene();
}
} // namespace caper::dlssg
