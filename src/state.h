// DriveView - what the parts of the mod share.
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <atomic>
#include <cstdint>

#define DV_VERSION "3.1.0"

namespace dv {

// What the menu understands from any controller.
enum PadButton : uint32_t {
    PB_UP = 1 << 0, PB_DOWN = 1 << 1, PB_LEFT = 1 << 2, PB_RIGHT = 1 << 3,
    PB_ACCEPT = 1 << 4, PB_BACK = 1 << 5,
    PB_L1 = 1 << 6, PB_R1 = 1 << 7, PB_DPAD_UP = 1 << 8,  // held together: opens the menu
};
constexpr uint32_t PB_OPEN = PB_L1 | PB_R1 | PB_DPAD_UP;

enum View : int { VIEW_GAME = 0, VIEW_FIRST = 1 };

// Every setting is a small number, described once in kFields (main.cpp).
struct Settings {
    std::atomic<int> enabled;                                                       // off: the game is left as it is
    std::atomic<int> lookCar, lookBike, lookFast, lookBack, lookFrom;               // the camera turns into corners
    std::atomic<int> lookStill, lookSmooth;                                         // ... not for small corrections, calmly
    std::atomic<int> lookThird, backAfter, backPace;                                // third person: corners, back behind the car
    std::atomic<int> brakeThird, nodThird;                                          // ... and braking, as in first person
    std::atomic<int> fovCarFirst, fovCarThird, fovFootFirst, fovFootThird;          // degrees added to the game's
    std::atomic<int> fovSpeed, fovSpeedAt, fovBrake, fovSpeedThird;                 // ... more with speed, less when braking
    std::atomic<int> nod, horizon;                                                  // braking, motorcycles
    std::atomic<int> viewFoot, viewCar, viewBike;                                   // View
    std::atomic<int> wheelCentre, side, carFixed;                                   // in front of the steering wheel, centimetres; turns with the car
    std::atomic<int> sunGlass;                                                      // sun in reflections, percent of the game's
    std::atomic<int> padShortcut, menuKey, menuSize, language;                      // the menu itself
};
struct Field {
    const wchar_t* key;
    std::atomic<int> Settings::*value;
    int min, max, fallback;
};
extern const Field kFields[];
extern const int kFieldCount;
extern Settings g_settings;

extern std::atomic<bool> g_menuOpen;     // keyboard, mouse and controller belong to the menu
extern std::atomic<DWORD> g_drainUntil;  // ... and stay cut a moment after it closes
extern std::atomic<HWND> g_gameWindow;

// Last state seen from the controllers, before any filtering.
extern std::atomic<uint32_t> g_padHid, g_padXInput[4], g_padSdl;
extern std::atomic<DWORD> g_padSeen, g_padHidSeen;
extern std::atomic<DWORD> g_lookAt;      // when the right stick or the mouse last turned the camera, 0: never

// main.cpp
void logLine(const char* fmt, ...);
void loadSettings();
void saveSettings();
void resetSettings();
extern wchar_t g_ini[MAX_PATH];
extern wchar_t g_plugins[MAX_PATH];      // the folder the mods are in, with its last backslash
bool inputCut();

// filters.cpp
bool installFilters();
void installLateFilters();               // SDL3, once somebody loads it
void applyBlockChange();                 // call after the menu opens or closes
SHORT realKeyState(int vk);

// menu.cpp
DWORD WINAPI menuThread(void*);

// game.cpp - what differs between mod loaders, and the script that runs in the game
struct Host {
    const char* name;
    bool (*call)(uint64_t native, const uint64_t* args, int count, uint64_t (&result)[4]);
    void (*wait)(unsigned ms);
};
void scriptMain(const Host& host, uint8_t* image);
void scriptStop();                       // the loader unloads us: give everything back
enum GameState { GAME_WAITING, GAME_READY, GAME_OTHER_BUILD };
extern std::atomic<int> g_gameState;

// hook.cpp
bool installCameraHook(uint8_t* image);
bool installHairFix(uint8_t* image);     // after the first picture; false: ask again
extern std::atomic<bool> g_cameraHooked;

}  // namespace dv
