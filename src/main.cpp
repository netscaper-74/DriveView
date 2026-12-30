// DriveView - how the mod starts, its settings and its log.
//
// One file for every launcher. Where VISE is there (Clancy, VODKA, VODKA RDNA, LarpMoreBetter, Vodka Continued) it
// starts as a VISE plugin; where only ViceHook is (Victory Bogdy), as a ViceHook one.
#include "live.h"
#include "text.h"
#include <vise.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace dv {

// Name in the settings file, where it lives, lowest, highest, default.
const Field kFields[] = {
    {L"Enabled", &Settings::enabled, 0, 1, 0},
    {L"LookCar", &Settings::lookCar, 0, 30, 12},
    {L"LookBike", &Settings::lookBike, 0, 30, 8},
    {L"LookFast", &Settings::lookFast, 1, 10, 5},
    {L"LookBack", &Settings::lookBack, 1, 10, 5},
    {L"LookFromKmh", &Settings::lookFrom, 0, 80, 10},
    {L"DeadZone", &Settings::lookStill, 0, 50, 15},
    {L"Smoothness", &Settings::lookSmooth, 0, 10, 5},
    {L"LookThird", &Settings::lookThird, 0, 25, 0},
    {L"ThirdReturn", &Settings::backAfter, 0, 10, 0},  // half seconds, 0: the game's own
    {L"ThirdReturnSpeed", &Settings::backPace, 1, 10, 5},
    {L"FovCarFirst", &Settings::fovCarFirst, -10, 50, 0},
    {L"FovCarThird", &Settings::fovCarThird, -10, 50, 0},
    {L"FovFootFirst", &Settings::fovFootFirst, -10, 50, 0},
    {L"FovFootThird", &Settings::fovFootThird, -10, 50, 0},
    {L"FovSpeed", &Settings::fovSpeed, 0, 25, 8},
    {L"FovSpeedAtKmh", &Settings::fovSpeedAt, 80, 300, 180},
    {L"FovBrake", &Settings::fovBrake, 0, 15, 3},
    {L"FovSpeedThird", &Settings::fovSpeedThird, 0, 1, 1},
    {L"FovBrakeThird", &Settings::brakeThird, 0, 1, 1},
    {L"NodThird", &Settings::nodThird, 0, 1, 0},
    {L"Nod", &Settings::nod, 0, 10, 2},
    {L"Horizon", &Settings::horizon, 0, 100, 0},
    {L"ViewFoot", &Settings::viewFoot, 0, 1, VIEW_GAME},
    {L"ViewCar", &Settings::viewCar, 0, 1, VIEW_GAME},
    {L"ViewBike", &Settings::viewBike, 0, 1, VIEW_GAME},
    {L"CentreOnWheel", &Settings::wheelCentre, 0, 1, 0},
    {L"CameraSideCm", &Settings::side, -15, 15, 0},
    {L"FixedToCar", &Settings::carFixed, 0, 1, 0},
    {L"SunReflections", &Settings::sunGlass, 0, 100, 100},
    {L"PadShortcut", &Settings::padShortcut, 0, 1, 1},
    {L"MenuKey", &Settings::menuKey, 8, 254, VK_F6},
    {L"MenuSize", &Settings::menuSize, 0, 2, 1},
    {L"Language", &Settings::language, 0, kLanguageCount, 0},  // 0 Windows, then the order of kLanguages
};
const int kFieldCount = ARRAYSIZE(kFields);

Settings g_settings;
std::atomic<bool> g_menuOpen{false};
std::atomic<DWORD> g_drainUntil{0};
std::atomic<HWND> g_gameWindow{nullptr};
std::atomic<uint32_t> g_padHid{0}, g_padXInput[4], g_padSdl{0};
std::atomic<DWORD> g_padSeen{0}, g_padHidSeen{0}, g_lookAt{0};

static HMODULE g_self;
wchar_t g_plugins[MAX_PATH], g_ini[MAX_PATH];
static wchar_t g_folder[MAX_PATH], g_log[MAX_PATH];
static SRWLOCK g_logLock = SRWLOCK_INIT;
static bool g_idle;  // a second copy

bool inputCut() {
    const DWORD until = g_drainUntil;
    return g_menuOpen || (until && (LONG)(until - GetTickCount()) > 0);
}

void logLine(const char* fmt, ...) {
    char text[512];
    va_list a;
    va_start(a, fmt);
    vsnprintf(text, sizeof(text), fmt, a);
    va_end(a);
    SYSTEMTIME t;
    GetLocalTime(&t);
    AcquireSRWLockExclusive(&g_logLock);
    if (FILE* f = _wfopen(g_log, L"ab")) {
        fprintf(f, "%02d:%02d:%02d  %s\r\n", t.wHour, t.wMinute, t.wSecond, text);
        fclose(f);
    }
    ReleaseSRWLockExclusive(&g_logLock);
}

void loadSettings() {
    for (auto& f : kFields) {
        const int v = (int)GetPrivateProfileIntW(L"DriveView", f.key, f.fallback, g_ini);
        g_settings.*f.value = v >= f.min && v <= f.max ? v : f.fallback;
    }
    // 0.1.0 had no switch and was always on: whoever used it keeps it on.
    const auto written = [](const wchar_t* key) { return (int)GetPrivateProfileIntW(L"DriveView", key, -1, g_ini) != -1; };
    if (!written(L"Enabled") && written(L"LookCar")) g_settings.enabled = 1;
    // Up to 0.1.3 one line switched both speed and braking in third person.
    if (!written(L"FovBrakeThird")) g_settings.brakeThird = (int)g_settings.fovSpeedThird;
}
void saveSettings() {
    CreateDirectoryW(g_folder, nullptr);
    for (auto& f : kFields) {
        wchar_t v[16];
        swprintf(v, 16, L"%d", (int)(g_settings.*f.value));
        WritePrivateProfileStringW(L"DriveView", f.key, v, g_ini);
    }
}
void resetSettings() {
    const int on = g_settings.enabled;  // not a setting to lose: the menu is open to change how it feels
    for (auto& f : kFields) g_settings.*f.value = f.fallback;
    g_settings.enabled = on;
    logLine("settings: back to default");
    saveSettings();
}

// Beside the plugin: DriveView\DriveView.ini and DriveView.log. VISE runs a copy of the plugin from .vise-hot,
// one folder further down: step out of it.
static void findFolders() {
    GetModuleFileNameW(g_self, g_plugins, MAX_PATH - 60);
    if (wchar_t* s = wcsrchr(g_plugins, L'\\')) s[1] = 0;
    static const wchar_t hot[] = L"\\.vise-hot\\";
    const size_t n = wcslen(g_plugins), h = wcslen(hot);
    if (n >= h && !_wcsicmp(g_plugins + n - h, hot)) g_plugins[n - h + 1] = 0;
    swprintf(g_folder, MAX_PATH, L"%lsDriveView", g_plugins);
    CreateDirectoryW(g_folder, nullptr);
    swprintf(g_ini, MAX_PATH, L"%ls\\DriveView.ini", g_folder);
    swprintf(g_log, MAX_PATH, L"%ls\\DriveView.log", g_folder);
}

static bool begin() {  // once, before anything else
    static bool done = false;
    if (done) return !g_idle;
    done = true;
    findFolders();
    wchar_t name[64];
    swprintf(name, 64, L"Local\\DriveView-%lu", GetCurrentProcessId());
    CreateMutexW(nullptr, FALSE, name);
    if (GetLastError() == ERROR_ALREADY_EXISTS) { g_idle = true; return false; }
    DeleteFileW(g_log);
    wchar_t exe[MAX_PATH] = L"";
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const wchar_t* slash = wcsrchr(exe, L'\\');
    logLine("DriveView " DV_VERSION " in %ls", slash ? slash + 1 : exe);
    loadSettings();
    if (GetFileAttributesW(g_ini) == INVALID_FILE_ATTRIBUTES) saveSettings();
    return true;
}
static DWORD WINAPI interfaceThread(void*) {
    if (!installFilters()) logLine("WARNING: some filters are missing, the game may react while the menu is open");
    return menuThread(nullptr);
}
static void startInterface() {
    static bool started = false;
    if (started) return;
    started = true;
    if (HANDLE t = CreateThread(nullptr, 0, interfaceThread, nullptr, 0, nullptr)) CloseHandle(t);
}

// Everything the mod knows of the game's insides was read in this build.
static bool isKnownBuild(const uint8_t* image) {
    const IMAGE_DOS_HEADER* dos = (const IMAGE_DOS_HEADER*)image;
    if (!image || dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    const IMAGE_NT_HEADERS64* nt = (const IMAGE_NT_HEADERS64*)(image + dos->e_lfanew);
    return nt->Signature == IMAGE_NT_SIGNATURE && nt->FileHeader.TimeDateStamp == 1794606036;  // 1.0.2.1
}
static bool ready(uint8_t* image) {
    if (isKnownBuild(image)) return true;
    logLine("game: not version 1.0.2.1, the mod only shows its menu");
    g_gameState = GAME_OTHER_BUILD;
    return false;
}

// ---------------------------------------------------------------- VISE

static const vise_host_api_v1* g_vise;
static vise_handle_t g_script;

static bool viseCall(uint64_t native, const uint64_t* args, int count, uint64_t (&r)[4]) {
    vise_native_ctx_v1 c;
    memset(&c, 0, sizeof(c));
    c.size = sizeof(c);
    c.arg_count = (uint32_t)count;
    for (int i = 0; i < count; i++) c.args[i] = args ? args[i] : 0;
    if (g_vise->invoke_native(g_vise->ctx, native, &c) != VISE_OK) return false;
    memcpy(r, c.returns, sizeof(r));
    return true;
}
static void viseWait(unsigned ms) { g_vise->script_wait(g_vise->ctx, ms); }
static const Host kVise{"VISE", viseCall, viseWait};

static void VISE_CALL viseScript(void*) {
    vise_target_image_info_v1 t;
    for (;;) {
        memset(&t, 0, sizeof(t));
        t.size = sizeof(t);
        if (g_vise->target_image(g_vise->ctx, &t) == VISE_OK && t.base_address) break;
        viseWait(500);
    }
    uint8_t* const image = (uint8_t*)(uintptr_t)t.base_address;
    if (ready(image)) scriptMain(kVise, image);
}

// ---------------------------------------------------------------- ViceHook

static struct {
    void (*scriptRegister)(HMODULE, void (*)());
    void (*scriptWait)(DWORD);
    void (*nativeInit)(uint64_t);
    void (*nativePush64)(uint64_t);
    uint64_t* (*nativeCall)();
    BOOL (*nativeExists)(uint64_t);
    uint8_t* (*getGameBase)();
} g_vh;

static bool vhCall(uint64_t native, const uint64_t* args, int count, uint64_t (&r)[4]) {
    if (g_vh.nativeExists && !g_vh.nativeExists(native)) return false;
    g_vh.nativeInit(native);
    for (int i = 0; i < count; i++) g_vh.nativePush64(args ? args[i] : 0);
    const uint64_t* got = g_vh.nativeCall();
    if (!got) return false;
    memcpy(r, got, sizeof(r));
    return true;
}
static void vhWait(unsigned ms) { g_vh.scriptWait(ms); }
static const Host kViceHook{"ViceHook", vhCall, vhWait};

static void vhScript() {
    uint8_t* const image = g_vh.getGameBase();
    if (ready(image)) scriptMain(kViceHook, image);
}

static bool findViceHook() {
    const HMODULE m = GetModuleHandleW(L"ViceHook.dll");
    if (!m) return false;
#define GET(name) g_vh.name = (decltype(g_vh.name))GetProcAddress(m, #name)
    GET(scriptRegister); GET(scriptWait); GET(nativeInit); GET(nativePush64); GET(nativeCall); GET(nativeExists); GET(getGameBase);
#undef GET
    return g_vh.scriptRegister && g_vh.scriptWait && g_vh.nativeInit && g_vh.nativePush64 && g_vh.nativeCall && g_vh.getGameBase;
}

}  // namespace dv

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    using namespace dv;
    if (!vise_host_compatible(host) || !info) return VISE_ERR_ABI_MISMATCH;
    static const char name[] = "DriveView", version[] = DV_VERSION, author[] = "DriveView contributors";
    info->size = sizeof(*info);
    info->abi_major = VISE_ABI_MAJOR;
    info->abi_minor = VISE_ABI_MINOR;
    info->name = {name, sizeof(name) - 1};
    info->version = {version, sizeof(version) - 1};
    info->author = {author, sizeof(author) - 1};
    if (!begin()) return VISE_OK;  // already there: this copy does nothing
    g_vise = host;
    if (host->register_script(host->ctx, viseScript, nullptr, &g_script) != VISE_OK) {
        logLine("VISE did not take the script");
        return VISE_ERR_UNAVAILABLE;
    }
    startInterface();
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    using namespace dv;
    if (g_idle) return;
    scriptStop();
    if (host && vise_handle_valid(g_script)) host->unregister_script(host->ctx, g_script);
    g_script = {};
    logLine("stopped by VISE");
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID) {
    using namespace dv;
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = self;
        DisableThreadLibraryCalls(self);
        // VISE calls the entry above by itself, and brings a ViceHook.dll of its own: it goes first.
        if (!GetModuleHandleW(L"vise_core.dll") && findViceHook() && begin()) {
            g_vh.scriptRegister(self, vhScript);
            startInterface();
        }
        HMODULE pinned;  // the game's code now leads into this module: it must never unload
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCWSTR)&DllMain, &pinned);
    }
    return TRUE;
}
