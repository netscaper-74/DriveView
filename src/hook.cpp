// DriveView - the one place where the picture is changed.
//
// Once per frame the game makes its main viewport from the camera, with a single call. That call goes through
// here first: the direction, the place and the width of the view are changed for the picture, then put back. The game's own
// camera never moves, so aiming, the right stick and the launcher's options keep working as before.
//
// Clancy, LarpMoreBetter and others redirect the same call for their own field of view. Whatever is there when
// the mod starts is kept and called in turn.
#include "camera.h"
#include "live.h"
#include <cstring>
#include <emmintrin.h>
#include <initializer_list>

namespace dv {

std::atomic<bool> g_cameraHooked{false};
Live g_live;

constexpr uint32_t kCall = 0x04A24896, kViewport = 0x00874E80;
// mov rcx,rsi; mov rdx,rdi; mov [rsi+870h],rax; call ....; vmovaps xmm6,[rsp+30h]
static const uint8_t kBefore[] = {0x48, 0x89, 0xF1, 0x48, 0x89, 0xFA, 0x48, 0x89, 0x86, 0x70, 0x08, 0x00, 0x00};
static const uint8_t kAfter[] = {0xC5, 0xF8, 0x28, 0x74, 0x24, 0x30};
constexpr int kPlaceAt = 0x30, kFovAt = 0x50;

// Hair and beards are the one thing in the picture that the game does not place with this viewport: it counts them from
// its own camera, then draws them with the viewport. With the camera moved they came loose from the head, by as much as it
// had moved. The one line that reads the camera's place for them reads the place shown instead.
// (Which function draws the hair is known from larp-more-better's notes.)
constexpr uint32_t kHairReads = 0x003B073B, kCameraPlace = 0x0A02CF70;
static const uint8_t kHairLine[] = {0xC5, 0x79, 0x6F, 0x05};  // vmovdqa xmm8,[rip+....]
static __m128i* g_placeShown;        // null until there is room for it
static std::atomic<bool> g_placeKnown{false};

typedef uint64_t (*MakeViewport)(void* viewport, uint8_t* frame, uint64_t c, uint64_t d);
static MakeViewport g_next;

static Tuning tuningFor(const Drive& d) {
    const Settings& s = g_settings;
    Tuning t;
    t.look = (float)(d.bike ? s.lookBike : s.lookCar);
    t.lookThird = (float)s.lookThird;
    t.lookFast = (float)s.lookFast;
    t.lookBack = (float)s.lookBack;
    t.lookFrom = (float)s.lookFrom;
    t.still = s.lookStill / 100.f;
    t.smooth = (float)s.lookSmooth;
    t.fov = (float)(d.vehicle ? (d.first ? s.fovCarFirst : s.fovCarThird) : (d.first ? s.fovFootFirst : s.fovFootThird));
    t.fovSpeed = (float)s.fovSpeed;
    t.fovSpeedAt = (float)s.fovSpeedAt;
    t.fovBrake = (float)s.fovBrake;
    t.fovSpeedThird = s.fovSpeedThird;
    t.fovBrakeThird = s.brakeThird;
    t.nodThird = s.nodThird;
    t.nod = s.nod * 0.5f;
    t.horizon = s.horizon / 100.f;
    t.centre = s.wheelCentre;
    t.side = s.side / 100.f;
    t.fixed = s.carFixed;
    return t;
}

// All 16 bytes at once: the fourth number says in which square of the map the three others are counted.
static void show(const uint8_t* place) {
    if (!g_placeShown) return;
    _mm_store_si128(g_placeShown, _mm_loadu_si128((const __m128i*)place));
    g_placeKnown = true;
}

static float secondsSinceLast() {
    static LARGE_INTEGER rate, last;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!rate.QuadPart) { QueryPerformanceFrequency(&rate); last = now; }
    const float dt = (float)((double)(now.QuadPart - last.QuadPart) / (double)rate.QuadPart);
    last = now;
    return dt;
}

static uint64_t makeViewport(void* viewport, uint8_t* frame, uint64_t c, uint64_t d) {
    const MakeViewport next = g_next;
    static Camera camera;
    static Clock clock;
    const Drive drive = g_live.read();
    const Shift shift = camera.step(drive, tuningFor(drive), clock.step(secondsSinceLast()));

    float basis[12], place[3], fov;
    if (!frame) return next(viewport, frame, c, d);
    memcpy(basis, frame, sizeof(basis));
    memcpy(place, frame + kPlaceAt, sizeof(place));
    memcpy(&fov, frame + kFovAt, 4);
    if (!std::isfinite(fov) || !isBasis(basis)) { show(frame + kPlaceAt); return next(viewport, frame, c, d); }

    float turned[12];
    memcpy(turned, basis, sizeof(turned));
    turnBasis(turned, shift);
    static float ahead[3];  // the last known: it still counts while the view slides back, in a pause or on the way out
    if (drive.vehicle) memcpy(ahead, drive.ahead, sizeof(ahead));
    float moved[3];
    memcpy(moved, place, sizeof(moved));
    slide(moved, ahead, basis, shift.side);
    orbit(moved, basis, turned, shift.reach);
    const float wider = widerBy(fov, shift.fov);
    g_live.shownYaw = shift.yaw;
    g_live.shownSide = shift.side;
    g_live.gameFov = fov;
    g_live.shownFov = wider;

    memcpy(frame, turned, sizeof(turned));
    memcpy(frame + kPlaceAt, moved, sizeof(moved));
    memcpy(frame + kFovAt, &wider, 4);
    show(frame + kPlaceAt);
    const uint64_t r = next(viewport, frame, c, d);
    memcpy(frame, basis, sizeof(basis));
    memcpy(frame + kPlaceAt, place, sizeof(place));
    memcpy(frame + kFovAt, &fov, 4);
    return r;
}

// A call only reaches 2 GB away: a small jump placed near the game's code does the rest.
static uint8_t* pageNear(uint8_t* site) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    const uintptr_t step = si.dwAllocationGranularity, at = (uintptr_t)site & ~(step - 1);
    for (uintptr_t far_ = step; far_ < 0x70000000; far_ += step) {
        for (const uintptr_t p : {at - far_, at + far_}) {
            if (p < 0x10000 || (p > at) != (p == at + far_)) continue;
            MEMORY_BASIC_INFORMATION m;
            if (!VirtualQuery((void*)p, &m, sizeof(m)) || m.State != MEM_FREE) continue;
            if (void* got = VirtualAlloc((void*)p, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) return (uint8_t*)got;
        }
    }
    return nullptr;
}

// All five bytes at once: the game may be running this very line.
static bool replaceCall(uint8_t* site, int32_t to) {
    uint8_t* const block = (uint8_t*)((uintptr_t)site & ~(uintptr_t)15);
    const size_t at = (size_t)(site - block);
    if (at + 5 > 16) return false;
    DWORD old;
    if (!VirtualProtect(block, 16, PAGE_EXECUTE_READWRITE, &old)) return false;
    bool done = false;
    for (int i = 0; i < 16 && !done; i++) {
        unsigned __int128 now, want;
        memcpy(&now, block, 16);
        want = now;
        memcpy((uint8_t*)&want + at + 1, &to, 4);
        done = __sync_bool_compare_and_swap((unsigned __int128*)block, now, want);
    }
    DWORD ignored;
    VirtualProtect(block, 16, old, &ignored);
    FlushInstructionCache(GetCurrentProcess(), block, 16);
    return done;
}

bool installCameraHook(uint8_t* image) {
    if (g_cameraHooked) return true;
    uint8_t* const site = image + kCall;
    if (memcmp(site - sizeof(kBefore), kBefore, sizeof(kBefore)) || *site != 0xE8 || memcmp(site + 5, kAfter, sizeof(kAfter))) {
        logLine("camera: the game's code is not what the mod knows, the camera and the FOV stay as they are");
        return false;
    }
    int32_t distance;
    memcpy(&distance, site + 1, 4);
    uint8_t* const target = site + 5 + distance;

    uint8_t* const jump = pageNear(site);
    if (!jump) { logLine("camera: no room near the game's code"); return false; }
    static const uint8_t indirect[] = {0xFF, 0x25, 0, 0, 0, 0};  // jmp [next 8 bytes]
    void* const mine = (void*)makeViewport;
    memcpy(jump, indirect, 6);
    memcpy(jump + 6, &mine, 8);
    DWORD old;
    VirtualProtect(jump, 0x1000, PAGE_EXECUTE_READ, &old);
    FlushInstructionCache(GetCurrentProcess(), jump, 14);

    g_next = (MakeViewport)target;
    if (uint8_t* const room = pageNear(image + kHairReads)) g_placeShown = (__m128i*)(room + (kCameraPlace & 0xFF));
    if (!replaceCall(site, (int32_t)(jump - (site + 5)))) { logLine("camera: the game's code could not be changed"); return false; }
    g_cameraHooked = true;
    logLine("camera: ready%s", target == image + kViewport ? "" : ", after the launcher's own field of view");
    return true;
}

// Once the place shown is known. The new address ends with the same byte as the old one, so that what changes lies within
// eight aligned bytes and is written at once: the game may be drawing hair at this very moment.
bool installHairFix(uint8_t* image) {
    static bool done = false;
    if (done || !g_cameraHooked) return true;
    if (g_placeShown && !g_placeKnown) return false;  // no picture yet: ask again
    done = true;
    uint8_t* const line = image + kHairReads;
    uint8_t* const after = line + 8;
    int32_t distance;
    memcpy(&distance, line + 4, 4);
    if (memcmp(line, kHairLine, sizeof(kHairLine)) || after + distance != image + kCameraPlace) {
        logLine("hair: the game's code is not what the mod knows, hair may come loose when the camera swings around the car");
        return true;
    }
    const int64_t to = (uint8_t*)g_placeShown - after;
    if (!g_placeShown || to != (int32_t)to || (uint8_t)to != (uint8_t)distance) { logLine("hair: no room near the game's code"); return true; }
    const int32_t to32 = (int32_t)to;
    static_assert(((kHairReads + 5) & 7) == 0);
    uint8_t* const block = line + 5;
    uint64_t want;
    memcpy(&want, block, 8);
    memcpy(&want, (const uint8_t*)&to32 + 1, 3);
    DWORD old, ignored;
    if (!VirtualProtect(block, 8, PAGE_EXECUTE_READWRITE, &old)) { logLine("hair: the game's code could not be changed"); return true; }
    InterlockedExchange64((volatile LONG64*)block, (LONG64)want);
    VirtualProtect(block, 8, old, &ignored);
    FlushInstructionCache(GetCurrentProcess(), line, 8);
    logLine("hair: follows the camera");
    return true;
}

}  // namespace dv
