// Stands in for ViceHook.dll in test_loaders: hands every call to the test program.
#include "fake.h"
static FakeViceHook* g;
static uint64_t g_native, g_args[32], g_result[16];
static int g_count;
#define FAKE extern "C" __declspec(dllexport)
FAKE void fakeSetup(FakeViceHook* f) { g = f; }
FAKE void scriptRegister(HMODULE m, void (*f)()) { g->module = m; g->script = f; }
FAKE void scriptWait(DWORD ms) { g->wait(ms); }
FAKE void nativeInit(uint64_t id) { g_native = id; g_count = 0; }
FAKE void nativePush64(uint64_t v) { g_args[g_count++] = v; }
FAKE uint64_t* nativeCall() { memset(g_result, 0, sizeof(g_result)); g->native(g_native, g_args, g_count, g_result); return g_result; }
FAKE BOOL nativeExists(uint64_t) { return TRUE; }
FAKE uint8_t* getGameBase() { return g->image; }
