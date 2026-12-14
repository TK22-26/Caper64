# RT64 binds framebuffer texels with a width chosen at draw time. A fixed
# R32ui/Rgba32f SPIR-V declaration is invalid for narrower views. Compile the
# actual layouts instead of requiring untyped storage writes from the driver.
set(fb_dir "${CMAKE_CURRENT_BINARY_DIR}/transfer")
file(MAKE_DIRECTORY "${fb_dir}")
get_directory_property(fb_dxc DIRECTORY "${RT64_SOURCE}" DEFINITION DXC)
get_directory_property(fb_flags DIRECTORY "${RT64_SOURCE}" DEFINITION DXC_SPV_OPTS)
set(fb_headers "")
set(fb_outputs "")

function(caper_transfer_shader entry name bits pixel)
    set(input "r${bits}ui")
    set(blob "${fb_dir}/${name}")
    file(CONFIGURE OUTPUT "${blob}.hlsl" CONTENT "${shader}" @ONLY)
    set(options -O0)
    if(entry STREQUAL "FbWriteDepthCS")
        set(options "")
        if(name STREQUAL "CaperDepthMS")
            set(options -DMULTISAMPLING)
        endif()
    endif()
    add_custom_command(OUTPUT "${blob}.c" "${blob}.h"
        COMMAND "${CMAKE_COMMAND}" -E env ${fb_dxc} ${fb_flags} ${options}
            -E CSMain -T cs_6_3 "-I${RT64_SOURCE}/src" "-I${RT64_SOURCE}/src/shaders"
            "${blob}.hlsl" -Fo "${blob}.spv"
        COMMAND file_to_c "${blob}.spv" ${name} "${blob}.c" "${blob}.h"
        DEPENDS file_to_c "${blob}.hlsl" "${CMAKE_CURRENT_LIST_FILE}"
            "${RT64_SOURCE}/src/shaders/FbCommon.hlsli" "${RT64_SOURCE}/src/shaders/Depth.hlsli"
            "${RT64_SOURCE}/src/shaders/Random.hlsli" "${RT64_SOURCE}/src/shaders/Formats.hlsli"
            "${RT64_SOURCE}/src/shared/rt64_fb_common.h" "${RT64_SOURCE}/src/shared/rt64_f3d_defines.h"
            "${RT64_SOURCE}/src/shared/rt64_hlsl.h" "${RT64_SOURCE}/src/common/rt64_hlslpp.h"
        BYPRODUCTS "${blob}.spv" VERBATIM)
    set(fb_headers "${fb_headers}#include \"transfer/${name}.h\"\n" PARENT_SCOPE)
    set(fb_outputs ${fb_outputs} "${blob}.c" "${blob}.h" PARENT_SCOPE)
endfunction()

# RT64 binds the same pixel image to slots 0 and 1. A scalar write to an
# inactive depth alias is still validated against the four-component color
# view. Use slot 0 for both. Only red is stored for a depth transfer.
function(caper_transfer_read entry stem hash)
    read_pinned_source("${RT64_SOURCE}/src/shaders/${entry}.hlsl" "${hash}")
    string(REPLACE "Buffer<uint> gNewInput" "[[vk::image_format(\"@input@\")]] Buffer<uint> gNewInput" shader "${source}")
    string(REPLACE "Buffer<uint> gCurInput" "[[vk::image_format(\"@input@\")]] Buffer<uint> gCurInput" shader "${shader}")
    string(REPLACE "RWTexture2D<float> gOutputChangeDepth : register(u1, space1);" "" shader "${shader}")
    string(REPLACE "RWTexture2D<float4>" "[[vk::image_format(\"@pixel@\")]] RWTexture2D<float4>" shader "${shader}")
    string(REPLACE "RWTexture2D<uint>" "[[vk::image_format(\"r8ui\")]] RWTexture2D<uint>" shader "${shader}")
    string(REPLACE "gOutputChangeDepth[pixelCoord] = newDepth;" "gOutputChangeColor[pixelCoord] = float4(newDepth, 0, 0, 0);" shader "${shader}")
    foreach(bits 8 16 32)
        caper_transfer_shader(${entry} ${stem}SDR${bits} ${bits} rgba8)
        caper_transfer_shader(${entry} ${stem}HDR${bits} ${bits} rgba16)
    endforeach()
    caper_transfer_shader(${entry} ${stem}Depth 16 r32f)
    set(fb_headers "${fb_headers}" PARENT_SCOPE)
    set(fb_outputs ${fb_outputs} PARENT_SCOPE)
endfunction()
caper_transfer_read(FbReadAnyFullCS CaperFull "36e11183307d15be68f2ba465a5842462692ec872065676bcc82b0eaf7ca55a4")
caper_transfer_read(FbReadAnyChangesCS CaperChanges "28757a072be4a15021d050d4e7f2c93267ce225adef8afbeb8676badffee64bd")

read_pinned_source("${RT64_SOURCE}/src/shaders/FbWriteColorCS.hlsl" "c589dfa305f3aaa791e05966b16cb9aba3a4661988a7a122ae8dd9806ebfa317")
string(REPLACE "RWBuffer<uint>" "[[vk::image_format(\"@input@\")]] RWBuffer<uint>" shader "${source}")
foreach(bits 8 16 32)
    caper_transfer_shader(FbWriteColorCS CaperWrite${bits} ${bits} "")
endforeach()
read_pinned_source("${RT64_SOURCE}/src/shaders/FbWriteDepthCS.hlsl" "2a170828ab61d215848e1a4cd8999d6cc037beba22dde7c78e283b510d6469ef")
string(REPLACE "RWBuffer<uint>" "[[vk::image_format(\"@input@\")]] RWBuffer<uint>" shader "${source}")
caper_transfer_shader(FbWriteDepthCS CaperDepth 16 "")
caper_transfer_shader(FbWriteDepthCS CaperDepthMS 16 "")
add_custom_target(caper_transfers DEPENDS ${fb_outputs})
add_dependencies(rt64 caper_transfers)
target_sources(rt64 PRIVATE ${fb_outputs})

# Keep RT64's descriptor layouts and let each shader library own the variants.
function(caper_transfer_record target shader_name entry body)
    string(CONCAT old
        "std::unique_ptr<RenderShader> ${shader_name} = device->createShader(CREATE_SHADER_INPUTS("
        "${entry}BlobDXIL, ${entry}BlobSPIRV, ${entry}BlobMSL, \"CSMain\", shaderFormat));\n"
        "            ${target}.pipeline = device->createComputePipeline(RenderComputePipelineDesc("
        "${target}.pipelineLayout.get(), ${shader_name}.get(), 8, 8, 1));")
    string(FIND "${source}" "${old}" pos)
    if(pos EQUAL -1)
        message(FATAL_ERROR "Missing framebuffer shader setup for ${target}")
    endif()
    string(REPLACE "${old}" "${body}" patched "${source}")
    set(source "${patched}" PARENT_SCOPE)
endfunction()

set(library "${RT64_SOURCE}/src/render/rt64_shader_library.cpp")
read_pinned_source("${library}" "72421375b232d5449f2f90f153c8452420084f43809c3234bc9727eddfde6ffd")
string(PREPEND source "#include \"framebuffer_formats.hpp\"\n${fb_headers}")
caper_transfer_record(fbReadAnyFull fullShader FbReadAnyFullCS [=[
if (usesHDR) caper::transfer::build(device, fbReadAnyFull, {CaperFullHDR8, CaperFullHDR16, CaperFullHDR32, CaperFullDepth});
            else caper::transfer::build(device, fbReadAnyFull, {CaperFullSDR8, CaperFullSDR16, CaperFullSDR32, CaperFullDepth});]=])
caper_transfer_record(fbReadAnyChanges anyChangesShader FbReadAnyChangesCS [=[
if (usesHDR) caper::transfer::build(device, fbReadAnyChanges, {CaperChangesHDR8, CaperChangesHDR16, CaperChangesHDR32, CaperChangesDepth});
            else caper::transfer::build(device, fbReadAnyChanges, {CaperChangesSDR8, CaperChangesSDR16, CaperChangesSDR32, CaperChangesDepth});]=])
caper_transfer_record(fbWriteColor colorShader FbWriteColorCS
    "caper::transfer::build(device, fbWriteColor, {CaperWrite8, CaperWrite16, CaperWrite32});")
string(REPLACE "FbWriteDepthCSBlobSPIRV" "CaperDepth" source "${source}")
string(REPLACE "FbWriteDepthCSMSBlobSPIRV" "CaperDepthMS" source "${source}")
use_patched_source(rt64 "${library}")

set(native "${RT64_SOURCE}/src/render/rt64_native_target.cpp")
read_pinned_source("${native}" "c08a1d105c111eef16668253c4843aae9e4a61ee49f61e45e825168d24d66a51")
string(PREPEND source "#include \"framebuffer_formats.hpp\"\n")
string(REPLACE "shaderReadRecord.pipeline.get()"
    "caper::transfer::Pipelines::select(shaderReadRecord, getBufferFormat(siz), fmt == G_IM_FMT_DEPTH)"
    source "${source}")
string(REPLACE "writeShader->pipeline.get()"
    "fmt == G_IM_FMT_DEPTH ? writeShader->pipeline.get() : caper::transfer::Pipelines::select(*writeShader, getBufferFormat(siz), false)"
    source "${source}")
use_patched_source(rt64 "${native}")
