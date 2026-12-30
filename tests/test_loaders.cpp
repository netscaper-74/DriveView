// The finished .asi, started the way each launcher does it, in a pretend game.
//   test_loaders vise|vicehook|off <folder with DriveView.asi> <game_scarlett_master.exe>
//
// The pretend game is the player's own copy, laid out in memory as Windows would but never run, except for the few
// instructions around the call the mod changes. Its answers (where the car is, how it steers) come from here.
#include "camera.h"
#include "fake.h"
#include <vise.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

static int g_bad, g_all;
#define CHECK(what) do { g_all++; if (!(what)) { g_bad++; printf("FAILED line %d: %s\n", __LINE__, #what); } } while (0)

// ---------------------------------------------------------------- the world

static struct World {
    std::atomic<bool> inside{false}, first{false}, paused{false}, behind{false}, driver{true};
    std::atomic<float> speed{0}, turning{0}, steer{0}, glance{0};  // km/h, deg/s + left, + right, radians
    std::atomic<int> kind{0};
    std::atomic<int> asked{0};
    std::atomic<float> sun[2] = {-1.f, -1.f};  // what the mod holds the sun in reflections at, below zero: nothing
    std::atomic<int> part{57};         // the steering wheel, below zero: a car without
    std::atomic<float> aside{0.06f};   // how far it is to the right of the camera
    std::atomic<uint64_t> car{20};
    std::atomic<int> returned{0};      // how often the game was asked to bring the camera back
    std::atomic<float> returnIn{0}, returnTilt{0};
} w;
static double seconds() {
    LARGE_INTEGER a, b;
    QueryPerformanceCounter(&a); QueryPerformanceFrequency(&b);
    return (double)a.QuadPart / (double)b.QuadPart;
}
static float heading() {  // integrates the turning, only used by the script
    static double last = seconds();
    static float h = 0;
    const double t = seconds();
    h += w.turning * (float)(t - last);
    last = t;
    return h / 57.29578f;
}
static uint8_t* g_image;
static uint8_t* g_view;  // the game's view object

static void native(uint64_t id, const uint64_t* a, int n, uint64_t* r) {
    w.asked++;
    auto f = [&](int cell, float x, float y) { memcpy(&r[cell], &x, 4); memcpy((char*)&r[cell] + 4, &y, 4); };
    static float at;
    static uint64_t given = 20;  // the car the mod was last told of: the test may already be in the next one
    static bool first, inside;   // and so for the view, and for being in a car
    switch (id) {
        case 0x6471F11FF69D8A77: r[0] = 10; r[1] = 11; break;                            // the player
        case 0xE2DA35F466854298: CHECK(n == 5 && a[0] == 10 && a[1] == 11); r[0] = inside = w.inside; break;
        case 0xE5D157829F6B52FE: CHECK(n == 3); if (w.inside) { r[0] = given = w.car; r[1] = 21; } break;
        case 0xD1F0E9882BD42914: r[0] = 1; break;
        // the steering wheel: the car stands at 100, 200, 5 of the map
        case 0x3893EDB145357016: CHECK(n == 3 && a[0] == given && a[2] == 0x4EFA9C74); r[0] = (uint64_t)(int64_t)(int)w.part; break;
        case 0xCB97E35A7D305AF1: CHECK(n == 3 && a[0] == given && (int)a[2] == w.part); f(0, 100 - 0.36f + w.aside, 200.5f); f(1, 5.6f, 0); break;
        case 0xF467A691A6ACDFDF: CHECK(n == 0); if (first) { f(0, 100 - 0.36f, 200); f(1, 5.9f, 0); } else { f(0, 100, 194); f(1, 7, 0); } break;
        // third person, only when asked for in the settings
        case 0x57FC07D866552144: CHECK(n == 0 && !first && inside); f(0, w.glance == 0 ? -0.1f : 0.3f, 0); break;
        case 0x9DE5429C2D9AB686: {
            float to[3]; for (int i = 0; i < 3; i++) memcpy(&to[i], a + i, 4);
            CHECK(n == 3 && !first && inside && to[0] == 0); w.returned++; w.returnTilt = to[1]; w.returnIn = to[2]; w.glance = 0; break;
        }
        case 0xD3651963B68394E5: { CHECK(n == 4 && a[0] == given && a[1] == 21); float p[3]; memcpy(p, a + 2, 12); f(0, p[0] - 100, p[1] - 200); f(1, p[2] - 5, 0); break; }
        case 0x8F49AC9944BF22DD: CHECK(n == 3 && a[0] == given && a[2] == ~0ull); r[0] = w.driver ? 10 : 30; r[1] = w.driver ? 11 : 31; break;
        case 0xB9A1D69F41F0839E: CHECK(a[0] == given && a[1] == 21); r[0] = (uint64_t)(int)w.kind; break;
        case 0xA44F6468DBED263F: at = heading(); f(0, std::cos(at), std::sin(at)); break;
        case 0x95BE623A0D24F67E: { const float v = w.speed / 3.6f; f(0, v * std::cos(at), v * std::sin(at)); break; }
        case 0x2FB102F52A8CC950: { CHECK(n == 4 && a[2] == 0x74D5E091 && a[3]); const float s = w.steer; if (a[3]) memcpy((void*)a[3], &s, 4); r[0] = 1; break; }
        case 0x720E1FEEB8C2F549: r[0] = w.paused; break;
        case 0x6F9A64F38E2B40A7: case 0xAD6886E212DF34E0: case 0x5729033625EDA6F2: case 0x46F61F889670BA90: break;
        case 0xB7CB1BED799F158E: r[0] = 1; break;
        case 0xE391F2AC5DB3E2CB: r[0] = first = w.first; break;
        case 0x02FB2A5D701F2DB0: r[0] = w.behind; break;
        case 0xFB7667553B540AC9: f(0, w.glance, 0); break;
        // VISE's own, for the light of the picture: the game wants 2 and 1
        case 0x5649534554435647: CHECK(n == 1 && (a[0] == 0xB455286E || a[0] == 0x30E855A4)); f(0, a[0] == 0xB455286E ? 2.f : 1.f, 0); break;
        case 0x5649534554435631: { CHECK(n == 2); float v; memcpy(&v, &a[1], 4); w.sun[a[0] != 0xB455286E] = v; r[0] = 1; break; }
        case 0x5649534554435630: CHECK(n == 1); w.sun[a[0] != 0xB455286E] = -1; r[0] = 1; break;
        default: CHECK(!"a function of the game nobody expected");
    }
}

// ---------------------------------------------------------------- the game's code

constexpr uint32_t kCall = 0x04A24896, kViewport = 0x00874E80;
struct Seen { float basis[12]; float place[4]; float fov; void* viewport; } g_seen;
static uint64_t realViewport(void* viewport, uint8_t* frame) {
    memcpy(g_seen.basis, frame, 48);
    memcpy(g_seen.place, frame + 0x30, 16);
    memcpy(&g_seen.fov, frame + 0x50, 4);
    g_seen.viewport = viewport;
    return 77;
}
static std::atomic<int> g_launcherCalls{0};
static uint64_t launcherFov(void* viewport, uint8_t* frame) {  // what Clancy does with the same call
    g_launcherCalls++;
    float v;
    memcpy(&v, frame + 0x50, 4);
    v += 1;
    memcpy(frame + 0x50, &v, 4);
    const uint64_t r = ((uint64_t(*)(void*, uint8_t*))(g_image + kViewport))(viewport, frame);
    v -= 1;
    memcpy(frame + 0x50, &v, 4);
    return r;
}
static void jumpTo(uint8_t* at, void* to) {
    at[0] = 0x48; at[1] = 0xB8; memcpy(at + 2, &to, 8); at[10] = 0xFF; at[11] = 0xE0;  // mov rax, to; jmp rax
}

static bool layOut(const wchar_t* file) {
    HANDLE h = CreateFileW(file, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) { printf("game not found: %ls\n", file); return false; }
    std::vector<uint8_t> b(GetFileSize(h, nullptr));
    DWORD got;
    ReadFile(h, b.data(), (DWORD)b.size(), &got, nullptr);
    CloseHandle(h);
    const auto* nt = (const IMAGE_NT_HEADERS64*)(b.data() + ((const IMAGE_DOS_HEADER*)b.data())->e_lfanew);
    g_image = (uint8_t*)VirtualAlloc(nullptr, nt->OptionalHeader.SizeOfImage, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!g_image) return false;
    memcpy(g_image, b.data(), nt->OptionalHeader.SizeOfHeaders);
    const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++)
        memcpy(g_image + s[i].VirtualAddress, b.data() + s[i].PointerToRawData, std::min<size_t>(s[i].SizeOfRawData, s[i].Misc.VirtualSize));

    jumpTo(g_image + kViewport, (void*)realViewport);
    // the object that holds the view: what the game's own search for it would return
    g_view = (uint8_t*)VirtualAlloc(nullptr, 0x1000, MEM_COMMIT, PAGE_READWRITE);
    void* const table = g_image + 0x065B7D70;
    memcpy(g_view, &table, 8);
    *(int32_t*)(g_view + 0xA8) = -1;
    static const uint8_t yes[] = {0xB0, 0x01, 0xC3};
    memcpy(g_image + 0x05073CD0, yes, 3);
    uint8_t* const found = g_image + 0x05073C40;
    found[0] = 0x48; found[1] = 0xB8; memcpy(found + 2, &g_view, 8); found[10] = 0xC3;
    return true;
}

// Enters the game's function just before the call, as if it had come from its beginning.
typedef void (*Enter)(void* viewport, uint8_t* frame);
static Enter makeEnter() {
    static const uint8_t code[] = {
        0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x48,  // push r14, rsi, rdi, rbx; sub rsp,48h
        0xC5, 0xF8, 0x29, 0x74, 0x24, 0x30,                    // vmovaps [rsp+30h],xmm6
        0x48, 0x89, 0xCE, 0x48, 0x89, 0xD7, 0x48, 0xB8};       // mov rsi,rcx; mov rdi,rdx; mov rax, ...
    uint8_t* p = (uint8_t*)VirtualAlloc(nullptr, 0x1000, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    memcpy(p, code, sizeof(code));
    uint8_t* const to = g_image + kCall - 13;
    memcpy(p + sizeof(code), &to, 8);
    p[sizeof(code) + 8] = 0xFF; p[sizeof(code) + 9] = 0xE0;
    return (Enter)p;
}

static Enter g_enter;
alignas(16) static uint8_t g_viewport[0x1000], g_frame[0x100];
static const float kStraight[12] = {1, 0, 0, 5, 0, 1, 0, 6, 0, 0, 1, 7};
static const float kPlace[4] = {12, 20, 5.9f, 4.2e-44f};  // the last one is no number: which square of the map
static float g_turnedLeft, g_fov, g_shake;  // g_shake: how much the FOV moved in the last half second
static float g_aside, g_stray;              // how far to the right of the car the picture was taken, and any other way

// Hair: the place the game's line reads, by the address written in it, as the processor would.
constexpr uint32_t kHairLine = 0x003B073B, kCameraPlace = 0x0A02CF70;
static const uint8_t* hairReads() {
    int32_t distance;
    memcpy(&distance, g_image + kHairLine + 4, 4);
    return g_image + kHairLine + 8 + distance;
}
static bool g_hairExpected;  // from the moment the mod has had time to take care of it
static int g_hairLoose;      // pictures in which it was elsewhere than the picture

static SHORT (*g_axis)(void*, int);  // the controller, read by the launcher at every picture

// Draws for a while and keeps what the picture was made from at the end.
static void drive(float forSeconds) {
    const double end = seconds() + forSeconds;
    float low = 1000, high = 0;
    while (seconds() < end) {
        memcpy(g_frame, kStraight, 48);
        const float fov = 43;
        memcpy(g_frame + 0x30, kPlace, 16);
        memcpy(g_frame + 0x50, &fov, 4);
        g_seen = {};
        memcpy(g_image + kCameraPlace, kPlace, 16);
        g_enter(g_viewport, g_frame);
        if (g_hairExpected && memcmp(hairReads(), g_seen.place, 16)) g_hairLoose++;
        if (g_axis) g_axis(nullptr, 2);
        float after;
        memcpy(&after, g_frame + 0x50, 4);
        if (memcmp(&g_seen.place[3], &kPlace[3], 4)) { CHECK(!"the square of the map was changed"); return; }
        if (memcmp(g_frame, kStraight, 48) || memcmp(g_frame + 0x30, kPlace, 16) || after != 43) { CHECK(!"the game's own camera was not put back"); return; }
        if (seconds() > end - 0.5) { low = std::min(low, g_seen.fov); high = std::max(high, g_seen.fov); }
        Sleep(7);
    }
    g_shake = high - low;
    CHECK(g_seen.viewport == g_viewport);
    g_turnedLeft = std::atan2(-g_seen.basis[4], g_seen.basis[5]) * 57.29578f;
    g_fov = g_seen.fov;
    // The car points east until it turns: its right is south.
    g_aside = kPlace[1] - g_seen.place[1];
    g_stray = std::fabs(g_seen.place[0] - kPlace[0]) + std::fabs(g_seen.place[2] - kPlace[2]);
}

// ---------------------------------------------------------------- the loaders

static void VISE_CALL log(void*, vise_log_level_t, vise_str_view_t) {}
static vise_script_fn g_script;
static vise_status_t VISE_CALL registerScript(void*, vise_script_fn f, void*, vise_handle_t* h) { g_script = f; *h = {1, 1}; return VISE_OK; }
static vise_status_t VISE_CALL unregisterScript(void*, vise_handle_t) { return VISE_OK; }
static vise_status_t VISE_CALL scriptWait(void*, double ms) { Sleep(ms < 7 ? 7 : (DWORD)ms); return VISE_OK; }
static vise_status_t VISE_CALL invoke(void*, uint64_t id, vise_native_ctx_v1* c) {
    if (c->size != sizeof(*c)) return VISE_ERR_INVALID_ARG;
    static int early = 0;
    if (early++ < 5) return VISE_ERR_UNAVAILABLE;  // the game is not ready to answer yet: the mod must ask again
    native(id, c->args, (int)c->arg_count, c->returns);
    return VISE_OK;
}
static vise_status_t VISE_CALL targetImage(void*, vise_target_image_info_v1* t) {
    static int later = 0;
    if (later++ < 2) return VISE_ERR_UNAVAILABLE;  // the game is still being loaded
    t->base_address = (uint64_t)g_image;
    t->build = {"1.0.2.1", 7};
    return VISE_OK;
}
static DWORD WINAPI scriptThread(void* f) { ((void (*)(void*))f)(nullptr); return 0; }

int wmain(int argc, wchar_t** argv) {
    if (argc < 4) return 2;
    setvbuf(stdout, nullptr, _IONBF, 0);
    const bool off = !wcscmp(argv[1], L"off"), vise = off || !wcscmp(argv[1], L"vise");  // off: as it is installed
    const std::wstring dir = argv[2];
    if (!layOut(argv[3])) return 1;
    g_enter = makeEnter();

    CreateDirectoryW((dir + L"\\DriveView").c_str(), nullptr);
    const std::wstring ini = dir + L"\\DriveView\\DriveView.ini";
    if (!off) WritePrivateProfileStringW(L"DriveView", L"Enabled", L"1", ini.c_str());
    WritePrivateProfileStringW(L"DriveView", L"ViewCar", L"1", ini.c_str());
    WritePrivateProfileStringW(L"DriveView", L"FovCarFirst", L"5", ini.c_str());

    WritePrivateProfileStringW(L"DriveView", L"CentreOnWheel", vise ? L"1" : L"0", ini.c_str());
    WritePrivateProfileStringW(L"DriveView", L"CameraSideCm", vise ? L"0" : L"-4", ini.c_str());
    WritePrivateProfileStringW(L"DriveView", L"FixedToCar", vise ? L"0" : L"1", ini.c_str());
    void (*stick)(SHORT) = nullptr;
    if (vise && !off) {
        WritePrivateProfileStringW(L"DriveView", L"LookThird", L"10", ini.c_str());
        WritePrivateProfileStringW(L"DriveView", L"ThirdReturn", L"2", ini.c_str());  // one second
        WritePrivateProfileStringW(L"DriveView", L"NodThird", L"1", ini.c_str());
        const HMODULE sdl = LoadLibraryW((dir + L"\\SDL3.dll").c_str());
        CHECK(sdl != nullptr);
        if (!sdl) return 1;
        g_axis = (decltype(g_axis))GetProcAddress(sdl, "SDL_GetGamepadAxis");
        stick = (decltype(stick))GetProcAddress(sdl, "fakeStick");
    }
    if (vise) WritePrivateProfileStringW(L"DriveView", L"SunReflections", L"25", ini.c_str());
    const auto sunHeld = [] { return w.sun[0] >= 0 || w.sun[1] >= 0; };

    FakeViceHook vh{};
    HANDLE script = nullptr;
    if (!vise) {
        // here a launcher has already redirected the call, as Clancy does
        uint8_t* near_ = nullptr;
        for (uint8_t* p = g_image + 0x0B100000; !near_ && p < g_image + 0x40000000; p += 0x10000)
            near_ = (uint8_t*)VirtualAlloc(p, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        jumpTo(near_, (void*)launcherFov);
        const int32_t rel = (int32_t)(near_ - (g_image + kCall + 5));
        memcpy(g_image + kCall + 1, &rel, 4);

        const HMODULE m = LoadLibraryW((dir + L"\\ViceHook.dll").c_str());
        vh.wait = [](DWORD ms) { Sleep(ms < 7 ? 7 : ms); };
        vh.native = native;
        vh.image = g_image;
        ((void (*)(FakeViceHook*))GetProcAddress(m, "fakeSetup"))(&vh);
    }
    const HMODULE mod = LoadLibraryW((dir + L"\\DriveView.asi").c_str());
    CHECK(mod != nullptr);
    if (!mod) return 1;
    static vise_host_api_v1 host{};
    if (vise) {
        host.size = sizeof(host); host.abi_major = 1; host.abi_minor = 10;
        host.log = log; host.register_script = registerScript; host.unregister_script = unregisterScript;
        host.script_wait = scriptWait; host.invoke_native = invoke; host.target_image = targetImage;
        vise_plugin_info_v1 info{};
        CHECK(((vise_plugin_entry_fn)GetProcAddress(mod, "vise_plugin_init"))(&host, &info) == VISE_OK);
        CHECK(info.name.len == 9 && g_script);
        script = CreateThread(nullptr, 0, scriptThread, (void*)g_script, 0, nullptr);
    } else {
        CHECK(vh.script != nullptr && vh.module == mod);
        script = CreateThread(nullptr, 0, scriptThread, (void*)vh.script, 0, nullptr);
    }
    for (int i = 0; i < 400 && w.asked < 50; i++) Sleep(50);  // a busy PC takes its time
    CHECK(w.asked >= 50);
    if (vise) Sleep(2500);
    const float extra = vise ? 0.f : 1.f;  // the launcher's own
    int32_t& now = *(int32_t*)(g_view + 0x98);
    int32_t& wanted = *(int32_t*)(g_view + 0xA8);

    // On foot, everything as in the game.
    drive(0.5f);
    CHECK(std::fabs(g_turnedLeft) < 0.01f && std::fabs(g_fov - 43 - extra) < 0.01f && wanted == -1);

    CHECK(!sunHeld());

    // The hair line now reads the mod's copy, the rest of the instruction and what follows are as they were.
    static const uint8_t line[] = {0xC5, 0x79, 0x6F, 0x05, 0x2D}, next[] = {0xC4, 0xC1, 0x20, 0xC6, 0xC2};
    CHECK(hairReads() != g_image + kCameraPlace && !((uintptr_t)hairReads() & 15));
    CHECK(!memcmp(g_image + kHairLine, line, 5) && !memcmp(g_image + kHairLine + 8, next, 5));
    g_hairExpected = true;

    if (off) {  // the same drive as below, and nothing of it is the mod's
        w.inside = w.first = true; now = 2;
        w.speed = 80; w.turning = 25; w.steer = -0.6f;
        drive(2.f);
        CHECK(g_turnedLeft == 0 && g_fov == 43 && wanted == -1 && !sunHeld() && g_aside == 0 && g_stray == 0);
        w.speed = 20;
        drive(0.5f);
        CHECK(g_fov == 43 && wanted == -1);
        CHECK(!g_hairLoose && !memcmp(hairReads(), kPlace, 16));
        printf("off: %d checks, %d failed\n", g_all, g_bad);
        TerminateProcess(GetCurrentProcess(), g_bad != 0);
    }

    // Into the car: first person is asked for, the game goes there.
    w.inside = true;
    drive(0.7f);
    CHECK(wanted == 2);
    now = 2; w.first = true;

    // The FOV chosen is the one seen, and it does not shake.
    drive(2.5f);
    printf("  standing:   fov %.2f, moving by %.2f\n", g_fov, g_shake);
    CHECK(std::fabs(g_fov - extra - dv::widerBy(43, 5)) < 0.05f && g_shake < 0.05f);
    // In front of the steering wheel, or by hand, and only to the side.
    printf("  aside:      %.1f cm\n", g_aside * 100);
    CHECK(std::fabs(g_aside - (vise ? 0.06f : -0.04f)) < 0.002f && g_stray < 0.0001f);
    if (vise) {  // another car, where the driver sits straight, then one that does not say, then back
        w.car = 40; w.aside = 0; drive(2.f); CHECK(std::fabs(g_aside) < 0.002f);
        w.car = 41; w.part = -1; w.aside = 0.06f; drive(1.5f); CHECK(std::fabs(g_aside) < 0.002f);
        w.car = 42; w.part = 57; w.aside = 1.5f; drive(1.5f); CHECK(std::fabs(g_aside) < 0.002f);  // cannot be
        w.driver = false; w.car = 43; w.aside = 0.06f; drive(1.5f); CHECK(std::fabs(g_aside) < 0.002f); w.driver = true;  // a taxi
        w.car = 20; drive(2.5f); CHECK(std::fabs(g_aside - 0.06f) < 0.002f);
    }
    w.speed = 80;
    drive(4.f);
    printf("  at 80 km/h: fov %.2f, moving by %.2f\n", g_fov, g_shake);
    CHECK(std::fabs(g_fov - extra - dv::widerBy(43, 5 + 8 * dv::smoothstep(30, 180, 80))) < 0.05f && g_shake < 0.05f);

    if (vise) CHECK(std::fabs(w.sun[0] - 1) < 0.001f && std::fabs(w.sun[1] - 0.5f) < 0.001f);  // a quarter of 2 x 1
    else CHECK(!sunHeld());                                                                  // left to the game by default

    // Braking hard closes the view in: 3 degrees by default, and the speed goes with it.
    const float before = g_fov;
    for (const double from = seconds(); w.speed > 28; drive(0.001f)) w.speed = 80 - 32 * (float)(seconds() - from);  // 0.9 g
    printf("  braking:    fov %.2f, was %.2f\n", g_fov, before);
    CHECK(g_fov < before - 1.5f);

    // A left bend at 80 km/h, then a right one.
    w.speed = 80; w.turning = 25; w.steer = -0.6f;
    drive(1.5f);
    printf("  left bend:  view %+.1f degrees, fov %.1f\n", g_turnedLeft, g_fov);
    CHECK(g_turnedLeft > 5 && g_turnedLeft < 12.1f && g_fov > 45 + extra && g_fov < 56);
    w.turning = -25; w.steer = 0.6f;
    drive(1.5f);
    printf("  right bend: view %+.1f degrees\n", g_turnedLeft);
    CHECK(g_turnedLeft < -5 && g_turnedLeft > -12.1f);

    // The game's head is late, still to the left by 5.7 degrees: made up for if asked, and otherwise left as it is.
    drive(1.5f);  // until it has settled
    const float bend = g_turnedLeft;
    w.glance = 0.1f; drive(1.f);
    printf("  head late:  view %+.1f degrees\n", g_turnedLeft);
    CHECK(std::fabs(g_turnedLeft - bend + (vise ? 0.f : 5.73f)) < 0.4f);
    w.glance = 0; drive(1.f);
    // The right stick has priority, and so does looking behind.
    w.glance = 1.2f; drive(1.2f); CHECK(std::fabs(g_turnedLeft) < 0.3f); w.glance = 0;
    drive(1.f); CHECK(g_turnedLeft < -5);
    w.behind = true; drive(1.2f); CHECK(std::fabs(g_turnedLeft) < 0.3f); w.behind = false;
    // The same bend from outside: around the car if asked for, and otherwise as the game shows it.
    now = 0; w.first = false; w.turning = 25; w.steer = -0.6f;
    drive(2.f);
    printf("  outside:    view %+.1f degrees, camera moved by %.2f m\n", g_turnedLeft, std::hypot(g_seen.place[0] - kPlace[0], g_seen.place[1] - kPlace[1]));
    if (vise) {
        const float reach = 0.75f * std::sqrt(40.f);
        CHECK(g_turnedLeft > 4 && g_turnedLeft < 10.1f && g_seen.place[0] > kPlace[0] + 0.3f);
        for (int i = 0; i < 3; i++) CHECK(std::fabs(g_seen.place[i] + g_seen.basis[4 + i] * reach - kPlace[i] - kStraight[4 + i] * reach) < 0.01f);
        // The player turns the camera, then lets go.
        w.turning = 0; w.steer = 0; drive(1.5f); CHECK(std::fabs(g_turnedLeft) < 0.1f && !w.returned);
        stick(20000); w.glance = 1.5f; w.turning = 25; w.steer = -0.6f; drive(1.5f); CHECK(std::fabs(g_turnedLeft) < 0.1f && !w.returned);
        stick(0); drive(2.f); CHECK(!w.returned);  // not in the middle of the bend
        w.turning = 0; w.steer = 0; drive(0.8f);
        printf("  let go:     asked %d time(s), back in %.1f s, tilt %.2f\n", (int)w.returned, (float)w.returnIn, (float)w.returnTilt);
        CHECK(w.returned == 1 && w.returnIn > 0.3f && w.returnIn < 1.f && std::fabs(w.returnTilt + 0.1f) < 0.01f);
        w.turning = 25; w.steer = -0.6f; drive(1.5f); CHECK(w.returned == 1 && g_turnedLeft > 4);  // and the corner is shown again
        // Braking from outside: the view dips around the car and closes in.
        w.turning = 0; w.steer = 0; drive(1.5f);
        const float fov = g_fov, level = g_seen.basis[6];
        for (const double from = seconds(); w.speed > 28; drive(0.001f)) w.speed = 80 - 32 * (float)(seconds() - from);
        printf("  brakes:     fov %.2f, was %.2f, dips by %.1f degrees\n", g_fov, fov, (level - g_seen.basis[6]) * 57.3f);
        CHECK(g_fov < fov - 1.5f && level - g_seen.basis[6] > 0.01f);
        for (int i = 0; i < 3; i++) CHECK(std::fabs(g_seen.place[i] + g_seen.basis[4 + i] * reach - kPlace[i] - kStraight[4 + i] * reach) < 0.01f);
        w.speed = 80; drive(1.5f);
    } else CHECK(g_turnedLeft == 0 && !memcmp(g_seen.place, kPlace, 16) && !w.returned);
    now = 2; w.first = true; w.glance = 0; w.turning = -25; w.steer = 0.6f;
    // Paused: back to the game's own view.
    drive(1.f); w.paused = true; drive(1.8f + 0.15f);  // it holds on for a moment first, in case it is only a picture without an answer
    CHECK(std::fabs(g_turnedLeft) < 0.2f && std::fabs(g_fov - 43 - extra) < 0.1f);
    w.paused = false;

    // Out of the car: third person again, then nothing is asked any more.
    w.speed = 0; w.turning = 0; w.steer = 0; w.inside = false;
    drive(0.6f); CHECK(wanted == 0 && !sunHeld());
    now = 0; w.first = false;
    drive(0.6f); CHECK(wanted == -1);
    CHECK(std::fabs(g_turnedLeft) < 0.01f && std::fabs(g_fov - 43 - extra) < 0.05f && g_aside == 0 && g_stray == 0);
    if (!vise) CHECK(g_launcherCalls > 100);

    if (vise) {  // unloaded in the middle of the game: the picture is the game's again
        w.inside = w.first = true; w.speed = 80; w.turning = 25; w.steer = -0.6f; drive(1.f);
        ((vise_plugin_shutdown_fn)GetProcAddress(mod, "vise_plugin_shutdown"))(&host);
        WaitForSingleObject(script, 2000);
        drive(2.f); CHECK(std::fabs(g_turnedLeft) < 0.2f && !sunHeld());
    }
    printf("  hair:       loose in %d pictures\n", g_hairLoose);
    CHECK(!g_hairLoose);
    printf("%ls: %d checks, %d failed\n", argv[1], g_all, g_bad);
    fflush(stdout);
    TerminateProcess(GetCurrentProcess(), g_bad != 0);  // the mod's threads never end by themselves
}
