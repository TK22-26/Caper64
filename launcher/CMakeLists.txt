cmake_minimum_required(VERSION 3.22.1)
project(Caper64Launcher LANGUAGES C CXX)
include(FetchContent)
get_filename_component(CAPER_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
include("${CAPER_ROOT}/packaging/version.cmake")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
foreach(feature ZLIB BZIP2 PNG HARFBUZZ BROTLI)
    set(FT_DISABLE_${feature} ON CACHE BOOL "" FORCE)
endforeach()
FetchContent_Declare(freetype SOURCE_DIR "${CAPER_ROOT}/external/freetype")
FetchContent_MakeAvailable(freetype)
if(NOT TARGET Freetype::Freetype)
    add_library(Freetype::Freetype ALIAS freetype)
endif()
set(RMLUI_SAMPLES OFF CACHE BOOL "" FORCE)
set(RMLUI_COMPILER_OPTIONS OFF CACHE BOOL "" FORCE)
if(WIN32)
    enable_language(RC)
    set(RMLUI_SHELL ON CACHE BOOL "" FORCE)
    set(RMLUI_BACKEND Win32_DX11 CACHE STRING "" FORCE)
else()
    set(RMLUI_SHELL OFF CACHE BOOL "" FORCE)
endif()
FetchContent_Declare(rmlui SOURCE_DIR "${CAPER_ROOT}/external/rmlui")
FetchContent_MakeAvailable(rmlui)

if(WIN32)
    add_executable(Caper64 WIN32 app.cpp surface.cpp app.rc)
    option(CAPER_ENABLE_DLSSG "Offer DLSS Frame Generation with a compatible renderer" OFF)
    if(CAPER_ENABLE_DLSSG)
        target_sources(Caper64 PRIVATE ../src/runtime/windows_frame_generation.cpp)
        target_compile_definitions(Caper64 PRIVATE CAPER_HAS_DLSSG=1)
        target_link_libraries(Caper64 PRIVATE gdi32)
    endif()
    set(sdl_root "${CAPER_ROOT}/external/rt64/src/contrib/mupen64plus-win32-deps/SDL2-2.26.3")
    target_include_directories(Caper64 PRIVATE "${sdl_root}/include")
    target_compile_definitions(Caper64 PRIVATE SDL_MAIN_HANDLED)
    add_custom_command(TARGET Caper64 POST_BUILD COMMAND
        ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:Caper64>/bin"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${sdl_root}/lib/x64/SDL2.dll"
            "$<TARGET_FILE_DIR:Caper64>/bin/SDL2.dll" VERBATIM)
    target_compile_definitions(Caper64 PRIVATE UNICODE= _UNICODE= NOMINMAX WIN32_LEAN_AND_MEAN= NUM_MSAA_SAMPLES=4)
    target_link_libraries(Caper64 PRIVATE rmlui_backend_Win32_DX11 d3d11 d2d1 dwmapi dxgi xinput9_1_0 shell32 ole32 comdlg32)
    if(MSVC)
        target_compile_options(Caper64 PRIVATE /utf-8 /W4 /permissive-)
    endif()
else()
    include("${CAPER_ROOT}/packaging/linux_icon.cmake")
    pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
    set(backends "${CAPER_ROOT}/external/rmlui/Backends")
    add_executable(Caper64 linux.cpp "${backends}/RmlUi_Platform_SDL.cpp" "${backends}/RmlUi_Renderer_GL3.cpp")
    target_compile_definitions(Caper64 PRIVATE RMLUI_SDL_VERSION_MAJOR=2)
    target_include_directories(Caper64 PRIVATE "${backends}")
    target_link_libraries(Caper64 PRIVATE PkgConfig::SDL2 PkgConfig::RSVG ${CMAKE_DL_LIBS})
endif()
target_compile_features(Caper64 PRIVATE cxx_std_20)
target_sources(Caper64 PRIVATE "${CAPER_ROOT}/src/runtime/pak_image.cpp" "${CAPER_ROOT}/src/runtime/ui_text.cpp")
target_compile_definitions(Caper64 PRIVATE CAPER_VERSION="${CAPER_VERSION}")
target_include_directories(Caper64 PRIVATE "${CAPER_ROOT}/include" "${CAPER_ROOT}/external/rt64/src/contrib/json")
target_link_libraries(Caper64 PRIVATE RmlUi::RmlUi)

# Draw the gamepad settings over the main RmlUi surface. Only ImGui's core
# and one native drawing backend are needed. Input stays in the launcher.
set(pad_imgui "${CAPER_ROOT}/external/rt64/src/contrib/imgui")
include("${CAPER_ROOT}/packaging/ui_fonts.cmake")
target_include_directories(Caper64 PRIVATE "${pad_imgui}/.." "${pad_imgui}" "${CMAKE_CURRENT_BINARY_DIR}")
target_sources(Caper64 PRIVATE pad_menu.cpp "${pad_imgui}/imgui.cpp" "${pad_imgui}/imgui_draw.cpp"
    "${pad_imgui}/imgui_tables.cpp" "${pad_imgui}/imgui_widgets.cpp")
if(WIN32)
    target_sources(Caper64 PRIVATE "${pad_imgui}/backends/imgui_impl_dx11.cpp")
    target_link_libraries(Caper64 PRIVATE d3dcompiler)
else()
    target_sources(Caper64 PRIVATE "${pad_imgui}/backends/imgui_impl_opengl3.cpp")
endif()

# Copy only reviewed translations. Local working files may share this folder.
set(language_lock "${CAPER_ROOT}/config/languages.lock.json")
file(READ "${language_lock}" language_hashes)
string(JSON language_count LENGTH "${language_hashes}")
math(EXPR last_language "${language_count} - 1")
set(language_packs)
foreach(index RANGE ${last_language})
    string(JSON code MEMBER "${language_hashes}" ${index})
    string(JSON expected GET "${language_hashes}" "${code}")
    if(NOT code MATCHES "^[a-z][a-z](-[A-Za-z]+)?$")
        message(FATAL_ERROR "Invalid language code: ${code}")
    endif()
    set(pack "${CAPER_ROOT}/languages/${code}.c64lang")
    file(SHA256 "${pack}" actual)
    if(NOT actual STREQUAL expected)
        message(FATAL_ERROR "Language pack checksum mismatch: ${code}")
    endif()
    list(APPEND language_packs "${pack}")
endforeach()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${language_lock}" ${language_packs})

set(ui "$<TARGET_FILE_DIR:Caper64>/ui")
add_custom_target(caper64-resources ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:Caper64>/languages"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${language_packs} "$<TARGET_FILE_DIR:Caper64>/languages/"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/art" "${ui}/art"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts" "${ui}/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/assets/main.rml" "${CMAKE_CURRENT_SOURCE_DIR}/assets/panel.rml" "${CMAKE_CURRENT_SOURCE_DIR}/assets/theme.rcss" "${ui}/"
    COMMAND ${CMAKE_COMMAND} -E copy "${CAPER_ROOT}/external/rmlui/LICENSE.txt" "${ui}/RmlUi-LICENSE.txt"
    COMMAND ${CMAKE_COMMAND} -E copy "${CAPER_ROOT}/external/freetype/docs/FTL.TXT" "${ui}/FreeType-LICENSE.txt"
    COMMAND ${CMAKE_COMMAND} -E copy "${CAPER_ROOT}/third_party/nlohmann-json/LICENSE" "${ui}/nlohmann-json-LICENSE.txt"
    COMMAND ${CMAKE_COMMAND} -E copy "${CAPER_ROOT}/third_party/jfg/LICENSE" "${ui}/JFG-LICENSE.txt"
    COMMAND ${CMAKE_COMMAND} -E copy "${CAPER_ROOT}/LICENSE" "${ui}/Caper64-LICENSE.txt"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${ui}/../licenses/launcher-fonts" "${ui}/../licenses/fsr1"
    COMMAND ${CMAKE_COMMAND} -E copy "${CAPER_ROOT}/third_party/launcher-fonts/Noto-Sans-LICENSE" "${CAPER_ROOT}/third_party/launcher-fonts/Noto-CJK-LICENSE" "${ui}/../licenses/launcher-fonts/"
    COMMAND ${CMAKE_COMMAND} -E copy "${CAPER_ROOT}/third_party/fsr1/LICENSE" "${ui}/../licenses/fsr1/LICENSE")
add_dependencies(Caper64 caper64-resources)
