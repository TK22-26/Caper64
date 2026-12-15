# Capture RT64's scene geometry before the game draws its HUD. All generated
# sources are private to this build. Classic builds never touch these objects.
if(NOT CAPER_HAS_DLSSG)
    return()
endif()

target_compile_definitions(rt64 PRIVATE CAPER_HAS_DLSSG=1)
target_include_directories(rt64 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}"
    "${RT64_SOURCE}/src/hle" "${RT64_SOURCE}/src/render")
target_sources(rt64 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/dlssg/capture.cpp")

get_directory_property(dxc DIRECTORY "${RT64_SOURCE}" DEFINITION DXC)
get_directory_property(spv_options DIRECTORY "${RT64_SOURCE}" DEFINITION DXC_SPV_OPTS)
function(caper_frame_shader file entry profile)
    set(shader "${CMAKE_CURRENT_SOURCE_DIR}/dlssg/${file}.hlsl")
    set(blob "${CMAKE_CURRENT_BINARY_DIR}/caper_${entry}")
    add_custom_command(OUTPUT "${blob}.spirv.c" "${blob}.spirv.h"
        COMMAND "${CMAKE_COMMAND}" -E env ${dxc} ${spv_options} -HV 2018
            -E ${entry} -T ${profile}_6_3 ${ARGN} "${shader}" -Fo "${blob}.spv"
        COMMAND file_to_c "${blob}.spv" Caper${entry}Blob "${blob}.spirv.c" "${blob}.spirv.h"
        DEPENDS file_to_c "${shader}" "${CMAKE_CURRENT_FUNCTION_LIST_FILE}"
        BYPRODUCTS "${blob}.spv" VERBATIM)
    add_custom_target(caper_${entry} DEPENDS "${blob}.spirv.c" "${blob}.spirv.h")
    add_dependencies(rt64 caper_${entry})
    target_sources(rt64 PRIVATE "${blob}.spirv.c")
endfunction()
caper_frame_shader(motion CameraPS ps)
# The rasterizer needs Vulkan clip-space Y like RT64's RasterVS. Keep the
# previous-position varying in the original projection's clip space.
caper_frame_shader(motion ObjectVS vs -fvk-invert-y)
caper_frame_shader(motion ObjectPS ps)
caper_frame_shader(compose ComposePS ps)

# A hook at the wrong boundary can build successfully but silently deprive
# the presenter of a frame. Require each inserted call exactly once.
function(caper_use_capture_source path)
    foreach(hook IN LISTS ARGN)
        set(call "caper::dlssg::${hook}(")
        string(FIND "${source}" "${call}" first)
        string(FIND "${source}" "${call}" last REVERSE)
        if(first LESS 0 OR NOT first EQUAL last)
            message(FATAL_ERROR "Cannot place ${hook} uniquely in ${path}")
        endif()
    endforeach()
    use_patched_source(rt64 "${path}")
endfunction()

# Retain matching so VertexProcessor has previous world transforms. Each
# workload supplies one real frame when Streamline is doing the interpolation.
set(workload "${RT64_SOURCE}/src/hle/rt64_workload_queue.cpp")
read_pinned_source("${workload}" "6e53030e8899c42347b51e67879fcb9679ad487ac067c192612c432d85bca4a4")
string(REPLACE "#include \"rt64_workload_queue.h\""
    "#include \"rt64_workload_queue.h\"\n#include \"dlssg/capture.hpp\"" source "${source}")
string(REPLACE "ElapsedTimer workloadTimer;"
    "const bool frameGeneration = caper::dlssg::begin_workload(workload);\n                ElapsedTimer workloadTimer;"
    source "${source}")
string(REPLACE "const bool requiresFrameMatching = "
    "const bool requiresFrameMatching = frameGeneration || " source "${source}")
string(REPLACE "generateInterpolatedFrames = !workload.paused"
    "generateInterpolatedFrames = !frameGeneration && !workload.paused" source "${source}")
string(REPLACE "transformProcessor.upload(transformParams);"
    "caper::dlssg::motion_transforms(curFrame, *this);\n            transformProcessor.upload(transformParams);"
    source "${source}")
string(REPLACE "// Record all framebuffer pairs."
    "caper::dlssg::trace_workload(workload, processWorldVertices);\n            // Record all framebuffer pairs."
    source "${source}")
caper_use_capture_source("${workload}" begin_workload motion_transforms trace_workload)

# The regular raster draw is complete at this boundary. Capture only the last
# perspective draw of the room, then restore all state for the remaining calls.
set(raster "${RT64_SOURCE}/src/render/rt64_framebuffer_renderer.cpp")
read_pinned_source("${raster}" "73870c23b2340611b930b668d52aec9e687fd74b7da310962b7b1ef35dee015d")
string(REPLACE "#include \"rt64_framebuffer_renderer.h\""
    "#include \"rt64_framebuffer_renderer.h\"\n#include \"dlssg/capture.hpp\"" source "${source}")
string(REPLACE "            }\n        }\n\n        // Mark targets for resolve." [=[            }
            if (caper::dlssg::last_world_call != UINT32_MAX &&
                renderIndicesVector[i].instanceIndex == caper::dlssg::last_world_call &&
                fbStorage->colorTarget && fbStorage->depthTarget &&
                caper::dlssg::capture_draw(*this, *worker, *fbStorage->colorTarget, *fbStorage->depthTarget,
                                            framebuffer.viewport, i, depthState)) {
                worker->commandList->setFramebuffer(depthState ? fbStorage->colorWriteDepthRead.get() :
                                                                 fbStorage->colorDepthWrite.get());
                switchToGraphicsPipeline();
            }
        }

        // Mark targets for resolve.]=] source "${source}")
caper_use_capture_source("${raster}" capture_draw)

# Only the final present queue knows the actual VI crop and backbuffer size.
set(source "${caper_presenter_source}")
string(REPLACE "#include \"rt64_present_queue.h\""
    "#include \"rt64_present_queue.h\"\n#include \"dlssg/compose.hpp\"" source "${source}")
# Keep VI history, queue notifications and barriers running on a repeated
# retrace. Skip only the duplicate swapchain work for an unchanged 3D frame.
string(REPLACE "const bool presentFrame = (i < framesToPresent) && swapChainValid;"
    [=[const bool repeatFrame = framesToPresent == 1 && !present.paused && !lockedWorkloadMutex &&
                !present.debuggerFramebuffer.view && present.fbOperations.empty() && colorTarget &&
                colorTarget->downsampleMultiplier == 1 &&
                caper::dlssg::repeat_frame(present.workloadId, present.screenVI, colorTarget->getResolvedTexture());
            const bool presentFrame = (i < framesToPresent) && swapChainValid && !repeatFrame;]=]
    source "${source}")
string(REPLACE "VIRenderer::RenderParams renderParams;"
    "caper::dlssg::begin_present(present.workloadId);\n                VIRenderer::RenderParams renderParams;"
    source "${source}")
string(REPLACE "commandList->barriers(RenderBarrierStage::NONE, RenderTextureBarrier(swapChainTexture, RenderTextureLayout::PRESENT));"
    "caper::dlssg::compose(present.workloadId, renderParams, swapChainTexture, !present.paused && framesToPresent == 1);\n                    commandList->barriers(RenderBarrierStage::NONE, RenderTextureBarrier(swapChainTexture, RenderTextureLayout::PRESENT));"
    source "${source}")
string(REPLACE "ext.presentGraphicsWorker->wait();\n                }"
    "ext.presentGraphicsWorker->wait();\n                    caper::dlssg::submitted();\n                }"
    source "${source}")
caper_use_capture_source("${presenter}" repeat_frame begin_present compose submitted)

# Join both workers before destroying their resources, while the VkDevice and
# the queue used by the swapchain are still alive.
set(application "${RT64_SOURCE}/src/hle/rt64_application.cpp")
read_pinned_source("${application}" "5bbb4960a262c91b1ccc383ed0027b25c60be839f7d38ed0f205a9fcd0341f84")
string(REPLACE "#include \"rt64_application.h\""
    "#include \"rt64_application.h\"\n#include \"dlssg/capture.hpp\"" source "${source}")
string(REPLACE "presentQueue.reset();"
    "presentQueue.reset();\n        caper::dlssg::release_resources();" source "${source}")
caper_use_capture_source("${application}" release_resources)
