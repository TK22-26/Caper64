#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#define SCOOBY_NORETURN [[noreturn]]
#elif defined(_MSC_VER)
#define SCOOBY_NORETURN __declspec(noreturn)
#else
#define SCOOBY_NORETURN _Noreturn
#endif
uint8_t* scooby_checked_address(uint8_t*, uint64_t, unsigned, unsigned, const char*);
uint64_t scooby_memory_read(uint8_t*, uint64_t, unsigned, const char*);
void scooby_memory_write(uint8_t*, uint64_t, unsigned, uint64_t, const char*);
SCOOBY_NORETURN void scooby_stop(const char*, uint64_t, const char*);
#ifdef __cplusplus
}
#endif
