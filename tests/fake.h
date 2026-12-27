#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <cstdint>
#include <cstring>
struct FakeViceHook {
    HMODULE module;
    void (*script)();
    void (*wait)(DWORD);
    void (*native)(uint64_t, const uint64_t*, int, uint64_t*);
    uint8_t* image;
};
