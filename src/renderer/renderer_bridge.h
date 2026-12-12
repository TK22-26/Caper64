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
};
SCOOBY_RENDER_API void* scooby_renderer_create(uint8_t* ram,uint32_t bytes,const uint8_t* header,uint32_t api);
SCOOBY_RENDER_API int scooby_renderer_task(void* context,const uint8_t* rsp,const uint32_t* vi,ScoobyRenderResult* result);
SCOOBY_RENDER_API int scooby_renderer_present(void* context,const uint32_t* vi);
SCOOBY_RENDER_API int scooby_renderer_destroy(void* context);
SCOOBY_RENDER_API const char* scooby_renderer_error();
SCOOBY_RENDER_API int scooby_renderer_input(void* context,ScoobyInputSample* sample);
SCOOBY_RENDER_API uintptr_t scooby_renderer_window(void* context);
