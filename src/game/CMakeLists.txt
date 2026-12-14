cmake_minimum_required(VERSION 3.20)
project(Caper64Game LANGUAGES CXX)

if(NOT EXISTS "${SCOOBY_PRIVATE_BOOT_DIR}/audio.cpp" OR NOT EXISTS "${SCOOBY_PRIVATE_BOOT_DIR}/boot_config.h")
    message(FATAL_ERROR "Prepare the cartridge with python -m scripts.build --rom before building the game")
endif()

find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
get_filename_component(root "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(decomp "${root}/src/decomp")
set(registry "${CMAKE_CURRENT_BINARY_DIR}/registry.cpp")
file(GLOB maps CONFIGURE_DEPENDS "${decomp}/*/module.json")
file(GLOB sources CONFIGURE_DEPENDS "${decomp}/*/*.cpp")
add_custom_command(OUTPUT "${registry}"
    COMMAND Python3::Interpreter "${root}/scripts/decomp.py" "${SCOOBY_PRIVATE_BOOT_DIR}" "${registry}"
    DEPENDS "${root}/scripts/decomp.py" ${maps} "${root}/config/boot.json" "${root}/config/roms.json"
            "${SCOOBY_PRIVATE_BOOT_DIR}/boot_config.h"
    VERBATIM)

add_executable(caper-game boot_host.cpp guest_interrupts.cpp audio_bridge.cpp language.cpp
    ../runtime/boot_devices.cpp ../runtime/joybus.cpp ../runtime/pak_image.cpp
    "${SCOOBY_PRIVATE_BOOT_DIR}/audio.cpp" "${registry}" ${sources})
target_compile_features(caper-game PRIVATE cxx_std_20)
target_include_directories(caper-game PRIVATE "${SCOOBY_PRIVATE_BOOT_DIR}" "${decomp}"
    ../../external/rt64/src/contrib/json "${CMAKE_CURRENT_SOURCE_DIR}" ../../include)
if(WIN32)
    enable_language(RC)
    # The Vulkan presentation threads and the window must agree on device pixels.
    # The game runs in its own process, independent of the launcher's DPI mode.
    target_sources(caper-game PRIVATE caper-game.manifest ../../launcher/app.rc)
    target_link_libraries(caper-game PRIVATE winmm)
else()
    find_package(SDL2 REQUIRED CONFIG)
    target_link_libraries(caper-game PRIVATE SDL2::SDL2 ${CMAKE_DL_LIBS})
endif()
if(MSVC)
    set_property(TARGET caper-game PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(caper-game PRIVATE /utf-8 /MP8)
else()
    # Preserve guest integer wrapping and floating-point precision.
    target_compile_options(caper-game PRIVATE -fno-strict-aliasing -fwrapv -ffp-contract=off)
    target_link_libraries(caper-game PRIVATE m)
endif()
