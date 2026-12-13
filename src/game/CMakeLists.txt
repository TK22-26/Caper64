cmake_minimum_required(VERSION 3.20)
project(Caper64Game LANGUAGES C CXX)

option(CAPER_DECOMP "Build the game with the handwritten C++ CPU routines" OFF)
if(NOT EXISTS "${SCOOBY_PRIVATE_BOOT_DIR}/recomp.h" OR NOT EXISTS "${SCOOBY_PRIVATE_BOOT_DIR}/boot_config.h")
    message(FATAL_ERROR "Set SCOOBY_PRIVATE_BOOT_DIR to the generated sources for one ROM revision")
endif()
add_executable(caper-game boot_host.cpp guest_interrupts.cpp audio_bridge.cpp language.cpp
    ../runtime/boot_devices.cpp ../runtime/joybus.cpp ../runtime/pak_image.cpp
    "${SCOOBY_PRIVATE_BOOT_DIR}/audio.cpp"
    "${SCOOBY_PRIVATE_BOOT_DIR}/registry.cpp")
if(CAPER_DECOMP)
    find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
    get_filename_component(decomp "${CMAKE_CURRENT_SOURCE_DIR}/../decomp" ABSOLUTE)
    set(bindings "${CMAKE_CURRENT_BINARY_DIR}/decomp_bindings.cpp")
    set(generator "${CMAKE_CURRENT_SOURCE_DIR}/../../scripts/decomp.py")
    file(GLOB maps CONFIGURE_DEPENDS "${decomp}/*/module.json")
    file(GLOB sources CONFIGURE_DEPENDS "${decomp}/*/*.cpp")
    add_custom_command(OUTPUT "${bindings}"
        COMMAND Python3::Interpreter "${generator}" "${SCOOBY_PRIVATE_BOOT_DIR}" "${bindings}"
        DEPENDS "${generator}" ${maps} "${SCOOBY_PRIVATE_BOOT_DIR}/boot_config.h"
                "${SCOOBY_PRIVATE_BOOT_DIR}/registry.cpp"
                "${SCOOBY_PRIVATE_BOOT_DIR}/recompiled/hardware_boundaries.h"
        VERBATIM)
    target_sources(caper-game PRIVATE ${sources} "${bindings}")
    target_include_directories(caper-game PRIVATE "${decomp}")
else()
    file(GLOB resident_sources CONFIGURE_DEPENDS "${SCOOBY_PRIVATE_BOOT_DIR}/recompiled/funcs_*.c")
    if(NOT resident_sources)
        message(FATAL_ERROR "Missing recompiled CPU sources. Generate them with scripts.build --rom.")
    endif()
    target_sources(caper-game PRIVATE ${resident_sources})
endif()
target_compile_features(caper-game PRIVATE c_std_17 cxx_std_20)
target_include_directories(caper-game PRIVATE "${SCOOBY_PRIVATE_BOOT_DIR}"
    ../../external/rt64/src/contrib/json "${SCOOBY_PRIVATE_BOOT_DIR}/recompiled" "${CMAKE_CURRENT_SOURCE_DIR}" ../../include)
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
    # Host errors may cross the generated C frames.
    string(REPLACE "/EHsc" "/EHs" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
    set_property(TARGET caper-game PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(caper-game PRIVATE /we4013 /utf-8 /MP8)
else()
    # The generated code aliases signed and unsigned views of guest data.
    target_compile_options(caper-game PRIVATE -fno-strict-aliasing -fwrapv -ffp-contract=off)
    target_link_libraries(caper-game PRIVATE m)
endif()
