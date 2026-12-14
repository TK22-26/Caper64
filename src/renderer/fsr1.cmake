# AMD FidelityFX Super Resolution 1.0.2. Only the two MIT-licensed shader
# headers are used. Offline builds may prepopulate CAPER_FSR_DIR.
set(CAPER_FSR_DIR "${ROOT}/external/fsr1" CACHE PATH "Pinned FidelityFX FSR 1.0.2 headers")
function(caper_fsr_header name sha)
    set(header "${CAPER_FSR_DIR}/${name}")
    if(NOT EXISTS "${header}")
        set(pin "a21ffb8f6c13233ba336352bdff293894c706575")
        set(url "https://raw.githubusercontent.com/GPUOpen-Effects/FidelityFX-FSR/${pin}/ffx-fsr/${name}")
        set(temp "${CMAKE_CURRENT_BINARY_DIR}/${name}.download")
        file(DOWNLOAD "${url}" "${temp}" STATUS status TIMEOUT 45 TLS_VERIFY ON)
        list(GET status 0 code)
        file(SHA256 "${temp}" hash)
        if(NOT code EQUAL 0 OR NOT hash STREQUAL sha)
            message(FATAL_ERROR "Could not fetch verified FSR header ${url} (${status}). Place the original file at ${header} for offline builds. Expected SHA-256 ${sha}.")
        endif()
        configure_file("${temp}" "${header}" COPYONLY)
        file(REMOVE "${temp}")
    endif()
    file(SHA256 "${header}" hash)
    if(NOT hash STREQUAL sha)
        message(FATAL_ERROR "Unexpected FSR 1.0.2 header ${header}. Expected SHA-256 ${sha}.")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${header}")
endfunction()
caper_fsr_header(ffx_a.h f60e2722fcd13989523b9164d776ab382b3692791767f3bf8bb19967f763f3fb)
caper_fsr_header(ffx_fsr1.h 93c3922362ea7fc99cbcc698ca30c98de4f8c246d1fbb0b09e015ddef38ce3a5)

# Reuse the same compiler, target environment and byte-array tool as RT64.
get_directory_property(dxc DIRECTORY "${RT64_SOURCE}" DEFINITION DXC)
get_directory_property(spv_options DIRECTORY "${RT64_SOURCE}" DEFINITION DXC_SPV_OPTS)
set(shader "${CMAKE_CURRENT_SOURCE_DIR}/fsr1.hlsl")
set(blob "${CMAKE_CURRENT_BINARY_DIR}/fsr1")
add_custom_command(OUTPUT "${blob}.spirv.c" "${blob}.spirv.h"
    COMMAND "${CMAKE_COMMAND}" -E env ${dxc} ${spv_options} -HV 2018 -E PSMain -T ps_6_3
        "-I${RT64_SOURCE}/src" "-I${CAPER_FSR_DIR}" "${shader}" -Fo "${blob}.spv"
    COMMAND file_to_c "${blob}.spv" Fsr1BlobSPIRV "${blob}.spirv.c" "${blob}.spirv.h"
    DEPENDS file_to_c "${shader}" "${CAPER_FSR_DIR}/ffx_a.h" "${CAPER_FSR_DIR}/ffx_fsr1.h"
        "${RT64_SOURCE}/src/shared/rt64_video_interface.h"
    BYPRODUCTS "${blob}.spv" VERBATIM)
add_custom_target(caper_fsr DEPENDS "${blob}.spirv.c" "${blob}.spirv.h")
add_dependencies(rt64 caper_fsr)
target_sources(rt64 PRIVATE "${blob}.spirv.c")
target_include_directories(rt64 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")

# Select the new pipeline at the existing VI draw so the overlay remains
# at native window resolution. Leave the upstream checkout untouched.
set(vi_renderer "${RT64_SOURCE}/src/render/rt64_vi_renderer.cpp")
read_pinned_source("${vi_renderer}" "0159b441fd4872ef30a49d7603f4570d8858084004c20dd6646f51039241fa7b")
string(REPLACE "namespace RT64 {" "#include \"fsr1.hpp\"\n\nnamespace RT64 {" source "${source}")
string(REPLACE "switch (p.filtering) {"
    "auto *fsr = caper::upscaler(p);\n        switch (fsr ? UserConfiguration::Filtering::Linear : p.filtering) {" source "${source}")
string(REPLACE "setPipeline(shader->pipeline.get());" "setPipeline(fsr ? fsr : shader->pipeline.get());" source "${source}")
use_patched_source(rt64 "${vi_renderer}")
