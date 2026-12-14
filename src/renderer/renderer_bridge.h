#pragma once
#include <stdint.h>
#if defined(SCOOBY_RENDERER_EXPORT) && defined(_WIN32)
#define SCOOBY_RENDER_API extern "C" __declspec(dllexport)
#elif defined(SCOOBY_RENDERER_EXPORT)
#define SCOOBY_RENDER_API extern "C" __attribute__((visibility("default")))
#else
#define SCOOBY_RENDER_API extern "C"
#endif
// The renderer uses word-swapped 8 MiB RDRAM, canonical task DMEM and ROM header.
// The caller owns memory until destruction; calls are serialized.
struct ScoobyRenderResult {
    uint32_t abi, gbi, commands, interrupts, address, width, height, pixel_size;
    uint64_t changed_bytes;
};
struct ScoobyInputSample {
    uint16_t buttons;
    int8_t stick_x,stick_y;
    uint32_t close_requested,pause_requested;
    uint32_t volume,muted,settings_valid;
    uint32_t language,backups;
    uint32_t wide_scale_q16;
};
// Version these exports together. Mixed builds must fail to bind before
// either side uses a different input sample layout.
SCOOBY_RENDER_API void* scooby_renderer_create_v2(uint8_t* ram,uint32_t bytes,const uint8_t* header,uint32_t api,uint32_t languages);
SCOOBY_RENDER_API int scooby_renderer_task(void* context,const uint8_t* rsp,const uint32_t* vi,ScoobyRenderResult* result);
SCOOBY_RENDER_API int scooby_renderer_present(void* context,const uint32_t* vi);
SCOOBY_RENDER_API int scooby_renderer_destroy(void* context);
SCOOBY_RENDER_API const char* scooby_renderer_error();
SCOOBY_RENDER_API int scooby_renderer_input_v2(void* context,ScoobyInputSample* sample);
SCOOBY_RENDER_API uintptr_t scooby_renderer_window(void* context);
