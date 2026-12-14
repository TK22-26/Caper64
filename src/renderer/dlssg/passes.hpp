#pragma once
#include "caper_CameraPS.spirv.h"
#include "caper_ObjectVS.spirv.h"
#include "caper_ObjectPS.spirv.h"
#include "caper_ComposePS.spirv.h"
#include "shaders/FullScreenVS.hlsl.spirv.h"
#include <stdexcept>

namespace caper::dlssg::detail {
using namespace ::plume;

struct Draw {
    float transform[16];
    float size[4];
    float viewport[4];
    float adjustment[4];
    float z_range[4];
};
struct Layout {
    float destination[4];
    float crop[4];
    float source[4];
};
static_assert(sizeof(Draw)==128 && sizeof(Layout)==48);

inline Image image(RenderTexture* texture) {
    const auto& native=*static_cast<const VulkanTexture*>(texture);
    Image out{};
    out.image=native.vk;
    out.view=native.imageView;
    out.memory=native.allocationInfo.deviceMemory;
    out.format=native.imageFormat;
    out.layout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    out.width=uint32_t(native.desc.width);
    out.height=native.desc.height;
    out.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT|
              VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    return out;
}

inline auto texture(RenderDevice* device,uint32_t width,uint32_t height,RenderFormat format) {
    auto value=device->createTexture(RenderTextureDesc::ColorTarget(width,height,format));
    if(!value || !static_cast<VulkanTexture*>(value.get())->imageView)
        throw std::runtime_error("Cannot allocate a frame-generation texture");
    return value;
}

struct Passes {
    RenderDescriptorSetBase inputs;
    std::unique_ptr<RenderPipelineLayout> layout;
    std::unique_ptr<RenderPipeline> full,objects;

    Passes(RenderDevice* device,bool compose) {
        inputs.builder.begin();
        inputs.builder.addTexture(0);
        if(compose) {
            for(unsigned i=1;i<4;++i) inputs.builder.addTexture(i);
        } else {
            inputs.builder.addStructuredBuffer(1);
            inputs.builder.addStructuredBuffer(2);
        }
        inputs.builder.end();
        inputs.create(device);
        if(!inputs.get() || !static_cast<VulkanDescriptorSet*>(inputs.get())->vk)
            throw std::runtime_error("Cannot allocate frame-generation descriptors");
        RenderPipelineLayoutBuilder builder;
        builder.begin(false,!compose);
        builder.addDescriptorSet(inputs);
        builder.addPushConstant(0,0,compose?sizeof(Layout):sizeof(Draw),
                                RenderShaderStageFlag::VERTEX|RenderShaderStageFlag::PIXEL);
        builder.end();
        layout=builder.create(device);
        if(!layout || !static_cast<VulkanPipelineLayout*>(layout.get())->vk)
            throw std::runtime_error("Cannot create frame-generation pipeline layout");

        RenderGraphicsPipelineDesc desc;
        desc.pipelineLayout=layout.get();
        desc.renderTargetFormat[0]=RenderFormat::R16G16_FLOAT;
        desc.renderTargetFormat[1]=RenderFormat::R32_FLOAT;
        if(compose) desc.renderTargetFormat[2]=RenderFormat::R8G8B8A8_UNORM;
        desc.renderTargetCount=compose?3:2;
        for(uint32_t i=0;i<desc.renderTargetCount;++i) desc.renderTargetBlend[i]=RenderBlendDesc::Copy();
        auto build=[&](const auto& vertex,const char* vs_name,const auto& pixel,const char* ps_name) {
            const auto vs=device->createShader(vertex,sizeof(vertex),vs_name,RenderShaderFormat::SPIRV);
            const auto ps=device->createShader(pixel,sizeof(pixel),ps_name,RenderShaderFormat::SPIRV);
            if(!vs || !ps) throw std::runtime_error("Cannot create frame-generation shaders");
            desc.vertexShader=vs.get();
            desc.pixelShader=ps.get();
            auto pipe=device->createGraphicsPipeline(desc);
            if(!pipe || !static_cast<VulkanGraphicsPipeline*>(pipe.get())->vk)
                throw std::runtime_error("Cannot build a frame-generation pipeline");
            return pipe;
        };
        if(compose) {
            full=build(FullScreenVSBlobSPIRV,"VSMain",CaperComposePSBlob,"ComposePS");
        } else {
            full=build(FullScreenVSBlobSPIRV,"VSMain",CaperCameraPSBlob,"CameraPS");
            const RenderInputSlot slot(0,sizeof(float)*4);
            const RenderInputElement position("POSITION",0,0,RenderFormat::R32G32B32A32_FLOAT,0,0);
            desc.inputSlots=&slot;
            desc.inputSlotsCount=1;
            desc.inputElements=&position;
            desc.inputElementsCount=1;
            objects=build(CaperObjectVSBlob,"ObjectVS",CaperObjectPSBlob,"ObjectPS");
        }
    }

    void fullscreen(RenderCommandList* list,const RenderViewport& viewport,const void* constants) const {
        // Plume declares one dynamic viewport and scissor per color
        // attachment, including the unused indices of an MRT pipeline.
        const uint32_t count=objects?2:3;
        const RenderRect rect(0,0,int(viewport.width),int(viewport.height));
        const RenderViewport views[]={viewport,viewport,viewport};
        const RenderRect clips[]={rect,rect,rect};
        list->setViewports(views,count);
        list->setScissors(clips,count);
        list->setPipeline(full.get());
        list->setGraphicsPipelineLayout(layout.get());
        list->setGraphicsDescriptorSet(inputs.get(),0);
        list->setGraphicsPushConstants(0,constants);
        list->setVertexBuffers(0,nullptr,0,nullptr);
        list->drawInstanced(3,1,0,0);
    }
};

struct Planes {
    uint32_t width=0,height=0;
    RenderFormat format=RenderFormat::UNKNOWN;
    std::unique_ptr<RenderTexture> scene,motion,depth,ui;
    std::unique_ptr<RenderFramebuffer> raster,background;

    Planes(RenderDevice* device,uint32_t w,uint32_t h,RenderFormat fmt,bool compose):
        width(w),height(h),format(fmt) {
        scene=texture(device,w,h,fmt);
        motion=texture(device,w,h,RenderFormat::R16G16_FLOAT);
        depth=texture(device,w,h,RenderFormat::R32_FLOAT);
        if(compose) {
            ui=texture(device,w,h,RenderFormat::R8G8B8A8_UNORM);
            const RenderTexture* color=scene.get();
            background=device->createFramebuffer(RenderFramebufferDesc(&color,1));
        }
        const RenderTexture* targets[]={motion.get(),depth.get(),ui.get()};
        raster=device->createFramebuffer(RenderFramebufferDesc(targets,compose?3:2));
        if(!raster || (compose && !background))
            throw std::runtime_error("Cannot allocate a frame-generation framebuffer");
    }
    bool matches(uint32_t w,uint32_t h,RenderFormat fmt) const {
        return width==w && height==h && format==fmt;
    }
};
} // namespace caper::dlssg::detail
