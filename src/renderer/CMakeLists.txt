cmake_minimum_required(VERSION 3.20)
project(caper64_renderer LANGUAGES C CXX)
get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
include("${ROOT}/packaging/version.cmake")
set(RT64_SOURCE "${ROOT}/external/rt64" CACHE PATH "RT64 source with pinned submodules")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(RT64_STATIC ON CACHE BOOL "" FORCE)
set(ZSTD_BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)
set(ZSTD_BUILD_TESTS OFF CACHE BOOL "" FORCE)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(SDL2 REQUIRED)
    set(RT64_SDL_WINDOW_VULKAN ON CACHE BOOL "" FORCE)
    set(NFD_PORTAL ON CACHE BOOL "" FORCE)
endif()
add_subdirectory("${RT64_SOURCE}" rt64 EXCLUDE_FROM_ALL)

function(read_pinned_source source_file expected_hash)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source_file}")
    file(READ "${source_file}" contents)
    string(SHA256 hash "${contents}")
    if(NOT hash STREQUAL expected_hash)
        message(FATAL_ERROR "Source differs from the pinned version: ${source_file}")
    endif()
    set(source "${contents}" PARENT_SCOPE)
endfunction()

function(use_patched_source target source_file)
    get_filename_component(name "${source_file}" NAME)
    set(patched "${CMAKE_CURRENT_BINARY_DIR}/${name}")
    file(CONFIGURE OUTPUT "${patched}" CONTENT "${source}" @ONLY)
    set_source_files_properties("${source_file}" TARGET_DIRECTORY ${target} PROPERTIES HEADER_FILE_ONLY ON)
    target_sources(${target} PRIVATE "${patched}")
endfunction()

# Plume treats descriptor indexing as optional. RT64 creates bindless texture
# layouts on startup, so skip unsupported adapters before choosing a device.
set(vulkan "${RT64_SOURCE}/src/contrib/plume/plume_vulkan.cpp")
read_pinned_source("${vulkan}" "70ecc88658c7231497836d15ea9f98d80861a6e991cc6128d40c7ac980193038")
string(REPLACE "#include \"plume_vulkan.h\""
    "#include \"plume_vulkan.h\"\n#include \"vulkan_device.hpp\"" source "${source}")
string(REPLACE "if (preferOption) {"
    "if (preferOption && caper::supports_rt64(physicalDevices[i], deviceProperties)) {"
    source "${source}")
string(REPLACE "const bool descriptorIndexingFound = "
    "const bool descriptorIndexingFound = physicalDeviceProperties.apiVersion >= VK_API_VERSION_1_2 || "
    source "${source}")
option(CAPER_ENABLE_DLSSG "Integrate Windows Streamline DLSS Frame Generation" OFF)
if(CAPER_ENABLE_DLSSG)
    include(dlssg/streamline.cmake)
endif()
use_patched_source(plume "${vulkan}")
target_include_directories(plume PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND SDL2_VERSION VERSION_LESS 2.26)
    # Plume only needs the Vulkan drawable's pixel size. The general-purpose
    # SDL_GetWindowSizeInPixels API arrived after Ubuntu 22.04's SDL 2.0.20.
    target_compile_definitions(plume PRIVATE SDL_GetWindowSizeInPixels=SDL_Vulkan_GetDrawableSize)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # An unavailable desktop portal must not abort shutdown. RT64 always
    # calls NFD_Quit, even if no D-Bus session was available at startup.
    set(portal "${RT64_SOURCE}/src/contrib/nativefiledialog-extended/src/nfd_portal.cpp")
    read_pinned_source("${portal}" "6b9a1e0bb45d97c8e085a5287117ab8c0903cc8d783f10097718a904de5ee02a")
    string(REPLACE "    dbus_connection_unref(dbus_conn);"
        "    if (dbus_conn) dbus_connection_unref(dbus_conn);\n    dbus_conn = nullptr;\n    NFD_ClearError();"
        source "${source}")
    use_patched_source(nfd "${portal}")
endif()

# Start the upload worker with the run flag set, and signal shutdown under
# its condition-variable lock. Build the patched copy outside the source tree.
set(uploader "${RT64_SOURCE}/src/render/rt64_buffer_uploader.cpp")
read_pinned_source("${uploader}" "d1add014be5f6bf1df77b6f3342c6772bb5235e834b1cb1b7a4e83de167acb40")
string(REPLACE "        running = true;\n\n        while (running)" "        while (running)" source "${source}")
string(REPLACE "        thread = new std::thread" "        running = true;\n        thread = new std::thread" source "${source}")
string(REPLACE "        running = false;" "        {\n            const std::scoped_lock lock(workMutex);\n            running = false;\n        }" source "${source}")
use_patched_source(rt64 "${uploader}")
target_include_directories(rt64 PRIVATE "${RT64_SOURCE}/src/render")
include(fsr1.cmake)
include(framebuffer_formats.cmake)

# TransformProcessor::process only builds interpolated arrays for mapped
# workloads. Use the same condition at upload, including the first frame of
# a new room. Adapted from JFG v1.5.2 (see THIRD_PARTY_NOTICES.md).
set(transforms "${RT64_SOURCE}/src/render/rt64_transform_processor.cpp")
read_pinned_source("${transforms}" "ffd56ba45e76a82c18397c4d777b228a2b0963ac28c6ba9c618b417437bebcf0")
string(REPLACE "const bool prevFrameValid = (p.prevFrame != nullptr);"
    "const bool prevFrameValid = (p.prevFrame != nullptr) && p.curFrame->frameMap.workloads[w].mapped;"
    source "${source}")
use_patched_source(rt64 "${transforms}")

# RT64's pending interpolation targets belong to one display list. The game
# can issue another VI event for that same list before drawing the next one.
set(presenter "${RT64_SOURCE}/src/hle/rt64_present_queue.cpp")
read_pinned_source("${presenter}" "023dc3f4bc74bf6863e37ad1781fb32eaa543a7713bd8b9a3757b2262a1a1e52")
target_include_directories(rt64 PRIVATE "${RT64_SOURCE}/src/hle")
string(REPLACE "// Create the framebuffers if necessary."
    [=[// Each queue has a dedicated presentation thread. Keep VI history
        // and queue notifications, but never rewind an interpolation batch.
        static thread_local uint64_t lastBatch = 0;
        static thread_local const RenderTarget *lastTarget = nullptr;
        static thread_local VI lastVI{};
        static thread_local uint32_t lastSlot = UINT32_MAX;
        const bool batch = framesToPresent > 1 && !present.paused && !lockedWorkloadMutex &&
            !present.debuggerFramebuffer.view && present.fbOperations.empty() && colorTarget &&
            presentationMode == EnhancementConfiguration::Presentation::Mode::SkipBuffering;
        const bool same = lastBatch && lastBatch == present.workloadId && lastTarget == colorTarget &&
            lastVI.status.word == present.screenVI.status.word && lastVI.compatibleWith(present.screenVI);
        if (same && present.fbOperations.empty() && !present.debuggerFramebuffer.view) {
            if (batch && !swapChainFramebuffers.empty() && swapChainValid) {
                notifyPresentId(present);
                return;
            }
            // A menu redraw must retain the most recently displayed pose.
            // The game's base color buffer holds the first sample.
            auto &targets = ext.sharedResources->interpolatedColorTargets;
            std::scoped_lock<std::mutex> lock(ext.sharedResources->interpolatedMutex);
            if (lastSlot < targets.size() && targets[lastSlot]) {
                colorTarget = targets[lastSlot].get();
                framesToPresent = 1;
            }
        } else {
            lastBatch = batch ? present.workloadId : 0;
            lastTarget = batch ? colorTarget : nullptr;
            lastSlot = UINT32_MAX;
            lastVI = present.screenVI;
        }

        // Create the framebuffers if necessary.]=] source "${source}")
if(NOT source MATCHES "lastBatch == present.workloadId")
    message(FATAL_ERROR "Cannot place the interpolation replay check")
endif()
set(caper_presenter_source "${source}")

# Camera cuts must also break the object matcher's velocity history. Patch
# the pinned worker in the build directory for both renderer builds.
set(workload "${RT64_SOURCE}/src/hle/rt64_workload_queue.cpp")
read_pinned_source("${workload}" "6e53030e8899c42347b51e67879fcb9679ad487ac067c192612c432d85bca4a4")
target_include_directories(rt64 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
string(REPLACE "#include \"rt64_workload_queue.h\""
    "#include \"rt64_workload_queue.h\"\n#include \"scene_motion.hpp\"" source "${source}")
set(native_motion "workloadConfig.targetRate > 0 && !workload.paused")
if(CAPER_HAS_DLSSG)
    set(native_motion "!frameGeneration && ${native_motion}")
endif()
string(REPLACE "matchingProfiler.end();"
    "if (${native_motion}) caper::interpolate_motion(curFrame, *this, workload.viOriginalRate == 0);\n                    matchingProfiler.end();"
    source "${source}")
if(NOT source MATCHES "caper::interpolate_motion")
    message(FATAL_ERROR "Cannot place camera motion handling")
endif()
include(cadence.cmake)
if(CAPER_HAS_DLSSG)
    set(caper_workload_source "${source}")
    include(dlssg.cmake)
else()
    use_patched_source(rt64 "${workload}")
    set(source "${caper_presenter_source}")
    use_patched_source(rt64 "${presenter}")
endif()

include("${ROOT}/packaging/ui_fonts.cmake")

add_library(caper64_renderer SHARED renderer_bridge.cpp "${ROOT}/src/runtime/ui_text.cpp")
target_compile_features(caper64_renderer PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(caper64_renderer PRIVATE /utf-8)
endif()
target_compile_definitions(caper64_renderer PRIVATE CAPER_VERSION="${CAPER_VERSION}" "$<TARGET_PROPERTY:rt64,COMPILE_DEFINITIONS>")
target_include_directories(caper64_renderer PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}"
    "${ROOT}/include" "${RT64_SOURCE}/src/contrib/json" "$<TARGET_PROPERTY:rt64,INCLUDE_DIRECTORIES>")
target_link_libraries(caper64_renderer PRIVATE rt64)
if(CAPER_HAS_DLSSG)
    caper_attach_streamline(caper64_renderer)
    target_sources(caper64_renderer PRIVATE ../runtime/windows_frame_generation.cpp)
    target_link_libraries(caper64_renderer PRIVATE dxgi gdi32)
endif()
set_target_properties(caper64_renderer PROPERTIES CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES)
if(WIN32)
    # Caper64 always selects Vulkan. RT64 otherwise tries to preload the
    # Direct3D shader validator even when no DXIL shader will be used.
    set(loader "${RT64_SOURCE}/src/common/rt64_dynamic_libraries.cpp")
    read_pinned_source("${loader}" "d7c56460ef2c9188fa9c1816d71b792b5e25f88e32f2e708fa31bcf5370eaabc")
    string(REPLACE "        NameRequiredPair(\"dxil.dll\", true),\n" "" source "${source}")
    string(REPLACE "\"rt64_dynamic_libraries.h\"" "\"common/rt64_dynamic_libraries.h\"" source "${source}")
    string(REPLACE "sizeof(modulePath)" "_countof(modulePath)" source "${source}")
    use_patched_source(rt64 "${loader}")
    set(sdl_lib "${RT64_SOURCE}/src/contrib/mupen64plus-win32-deps/SDL2-2.26.3/lib/x64")
    target_include_directories(caper64_renderer PRIVATE "${sdl_lib}/../../include")
    target_compile_definitions(caper64_renderer PRIVATE SDL_MAIN_HANDLED)
    target_link_directories(caper64_renderer PRIVATE "${sdl_lib}")
    target_link_libraries(caper64_renderer PRIVATE user32 xinput9_1_0)
    foreach(dll "${sdl_lib}/SDL2.dll" "${RT64_SOURCE}/src/contrib/dxc/bin/x64/dxcompiler.dll")
        add_custom_command(TARGET caper64_renderer POST_BUILD COMMAND
            "${CMAKE_COMMAND}" -E copy_if_different "${dll}" "$<TARGET_FILE_DIR:caper64_renderer>" VERBATIM)
    endforeach()
else()
    include("${ROOT}/packaging/linux_icon.cmake")
    target_link_libraries(caper64_renderer PRIVATE SDL2::SDL2 PkgConfig::RSVG)
    target_link_options(caper64_renderer PRIVATE -Wl,-z,defs)
endif()
