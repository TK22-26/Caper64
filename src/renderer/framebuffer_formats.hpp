#pragma once
#include "render/rt64_shader_library.h"

#include <array>
#include <cassert>
#include <initializer_list>
#include <memory>

namespace caper::transfer {

// Each RT64 shader record retains ownership of its compute pipelines. Only
// the selected native pipeline is passed to Plume's command list. Selection
// is read-only, so multiple command buffers can record concurrently.
class Pipelines final : public ::plume::RenderPipeline {
    using Pipeline = ::plume::RenderPipeline;
    std::array<std::unique_ptr<Pipeline>, 4> variants;

public:
    struct Shader {
        const char* data;
        size_t size;
        template<size_t N>
        Shader(const char (&blob)[N]) : data(blob), size(N) {}
    };

    Pipelines(::plume::RenderDevice* device, ::plume::RenderPipelineLayout* layout,
              std::initializer_list<Shader> shaders) {
        assert(shaders.size() == 3 || shaders.size() == 4);
        size_t i = 0;
        for (const auto& code : shaders) {
            auto shader = device->createShader(code.data, code.size, "CSMain", ::plume::RenderShaderFormat::SPIRV);
            variants[i++] = device->createComputePipeline(
                ::plume::RenderComputePipelineDesc(layout, shader.get(), 8, 8, 1));
        }
    }

    void setName(const std::string& name) override {
        for (const auto& variant : variants)
            if (variant) variant->setName(name);
    }

    ::plume::RenderPipelineProgram getProgram(const std::string& name) const override {
        return variants.front()->getProgram(name);
    }

    static Pipeline* select(const RT64::ShaderRecord& record, ::plume::RenderFormat format, bool depth) {
        const auto& group = static_cast<const Pipelines&>(*record.pipeline);
        if (depth) {
            assert(format == ::plume::RenderFormat::R16_UINT);
            return group.variants[3].get();
        }
        if (format == ::plume::RenderFormat::R32_UINT) return group.variants[2].get();
        if (format == ::plume::RenderFormat::R16_UINT) return group.variants[1].get();
        assert(format == ::plume::RenderFormat::R8_UINT);
        return group.variants[0].get();
    }
};

inline void build(::plume::RenderDevice* device, RT64::ShaderRecord& record,
                  std::initializer_list<Pipelines::Shader> shaders) {
    record.pipeline = std::make_unique<Pipelines>(device, record.pipelineLayout.get(), shaders);
}

} // namespace caper::transfer
