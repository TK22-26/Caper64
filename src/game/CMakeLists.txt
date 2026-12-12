cmake_minimum_required(VERSION 3.20)
project(Caper64Game LANGUAGES C CXX)

file(GLOB resident_sources CONFIGURE_DEPENDS "${SCOOBY_PRIVATE_BOOT_DIR}/recompiled/funcs_*.c")
if(NOT resident_sources OR NOT EXISTS "${SCOOBY_PRIVATE_BOOT_DIR}/recomp.h")
    message(FATAL_ERROR "Set SCOOBY_PRIVATE_BOOT_DIR to the generated sources for one ROM revision")
endif()
add_executable(caper-game boot_host.cpp audio_bridge.cpp language.cpp
    ../runtime/boot_devices.cpp ../runtime/joybus.cpp ../runtime/pak_image.cpp
    "${SCOOBY_PRIVATE_BOOT_DIR}/audio.cpp"
    ${resident_sources} "${SCOOBY_PRIVATE_BOOT_DIR}/registry.cpp")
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
