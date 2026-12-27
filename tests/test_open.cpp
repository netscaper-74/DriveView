// The menu in a real window, with real key presses, next to ForceInput. Takes the screen for a few seconds, so it is
// not part of build.ps1 -Test.
//   test_open <folder with DriveView.asi and ViceHook.dll> [other.asi loaded before] [other.asi loaded after]
#include "fake.h"
#include <atomic>
#include <cstdio>
#include <string>

static int g_bad, g_all;
#define CHECK(what) do { g_all++; if (!(what)) { g_bad++; printf("FAILED line %d: %s\n", __LINE__, #what); } } while (0)

static std::atomic<int> g_keys[256];
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_KEYDOWN && a < 256) g_keys[a]++;
    return DefWindowProcW(w, m, a, b);
}
static void pump(DWORD ms) {
    const DWORD t = GetTickCount();
    while (GetTickCount() - t < ms) {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        Sleep(5);
    }
}
static HWND g_window;
static void press(WORD vk) {
    if (GetForegroundWindow() != g_window) {  // never type into somebody else's window
        printf("the window lost the front: stopped\n");
        TerminateProcess(GetCurrentProcess(), 3);
    }
    INPUT i{};
    i.type = INPUT_KEYBOARD;
    i.ki.wVk = vk;
    i.ki.wScan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    i.ki.dwFlags = vk >= VK_PRIOR && vk <= VK_DOWN ? KEYEVENTF_EXTENDEDKEY : 0;
    SendInput(1, &i, sizeof(i));
    pump(70);
    i.ki.dwFlags |= KEYEVENTF_KEYUP;
    SendInput(1, &i, sizeof(i));
    pump(120);
}
static bool menuShown() {
    struct Found { bool yes; } f{};
    EnumWindows([](HWND w, LPARAM p) -> BOOL {
        DWORD pid;
        wchar_t c[64];
        GetWindowThreadProcessId(w, &pid);
        if (pid == GetCurrentProcessId() && GetClassNameW(w, c, 64) && !wcscmp(c, L"DriveViewOverlay") && IsWindowVisible(w)) ((Found*)p)->yes = true;
        return TRUE;
    }, (LPARAM)&f);
    return f.yes;
}

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) return 2;
    setvbuf(stdout, nullptr, _IONBF, 0);
    const std::wstring dir = argv[1];
    WNDCLASSW c{};
    c.lpfnWndProc = proc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"pretend-game";
    c.hbrBackground = (HBRUSH)GetStockObject(GRAY_BRUSH);
    RegisterClassW(&c);
    HWND w = CreateWindowExW(WS_EX_TOPMOST, L"pretend-game", L"DriveView test", WS_POPUP | WS_VISIBLE, 200, 150, 1280, 720, nullptr, nullptr, c.hInstance, nullptr);

    g_window = w;
    static uint8_t image[0x1000];
    static FakeViceHook vh{};
    vh.wait = [](DWORD ms) { Sleep(ms < 7 ? 7 : ms); };
    vh.native = [](uint64_t, const uint64_t*, int, uint64_t*) {};
    vh.image = image;
    const HMODULE m = LoadLibraryW((dir + L"\\ViceHook.dll").c_str());
    ((void (*)(FakeViceHook*))GetProcAddress(m, "fakeSetup"))(&vh);
    if (argc > 2 && argv[2][0] != L'-') CHECK(LoadLibraryW(argv[2]) != nullptr);
    CHECK(LoadLibraryW((dir + L"\\DriveView.asi").c_str()) != nullptr);
    if (argc > 3) CHECK(LoadLibraryW(argv[3]) != nullptr);

    pump(2500);
    SetForegroundWindow(w);
    pump(300);
    if (GetForegroundWindow() != w) { printf("the test window did not get the front: nothing tested\n"); TerminateProcess(GetCurrentProcess(), 3); }

    const std::wstring ini = dir + L"\\DriveView\\DriveView.ini";
    auto value = [&](const wchar_t* k) { return (int)GetPrivateProfileIntW(L"DriveView", k, -1, ini.c_str()); };
    CHECK(!menuShown());
    press('W');
    CHECK(g_keys['W'] == 1);                       // closed: keys belong to the game
    press(VK_F6);
    CHECK(menuShown() && g_keys[VK_F6] == 0);
    press(VK_RIGHT);                               // Normal -> Strong
    CHECK(value(L"LookCar") == 20 && g_keys[VK_RIGHT] == 0);
    press('W');
    CHECK(g_keys['W'] == 1);                       // open: they do not
    press(VK_LEFT);
    CHECK(value(L"LookCar") == 12);
    press(VK_DOWN); press(VK_DOWN); press(VK_DOWN); press(VK_RETURN);  // the page of the views
    press(VK_DOWN); press(VK_RIGHT);
    CHECK(value(L"ViewCar") == 1 && value(L"ViewFoot") == 0);
    press(VK_LEFT);
    CHECK(value(L"ViewCar") == 0);
    press(VK_ESCAPE);
    CHECK(menuShown());
    press(VK_ESCAPE);
    pump(400);
    CHECK(!menuShown() && g_keys[VK_ESCAPE] == 0);
    press('W');
    CHECK(g_keys['W'] == 2);                       // closed again
    press(VK_F6); CHECK(menuShown());
    press(VK_F6); pump(400); CHECK(!menuShown());
    printf("open: %d checks, %d failed\n", g_all, g_bad);
    TerminateProcess(GetCurrentProcess(), g_bad != 0);
}
