// DriveView - while the menu is open, the keyboard, the mouse and the controller are for the menu only.
//
// Taken from ForceInput, whose filters work in every launcher, and cut down to that one job. When the menu is
// closed everything goes straight through. Both mods can run together: each one calls the next.
#include "pads.h"
#include "MinHook.h"
#include <hidsdi.h>

namespace dv {

static decltype(&GetRawInputData) oGetRawInputData;
static decltype(&GetRawInputBuffer) oGetRawInputBuffer;
static decltype(&GetAsyncKeyState) oGetAsyncKeyState;
static decltype(&GetKeyState) oGetKeyState;
static decltype(&GetKeyboardState) oGetKeyboardState;
static decltype(&PeekMessageW) oPeekMessageW;
static decltype(&PeekMessageA) oPeekMessageA;
static decltype(&GetMessageW) oGetMessageW;
static decltype(&GetMessageA) oGetMessageA;
static decltype(&GetCursorPos) oGetCursorPos;
static decltype(&SetCursorPos) oSetCursorPos;
static decltype(&ReadFile) oReadFile;
static decltype(&GetOverlappedResult) oGetOverlappedResult;
static decltype(&GetOverlappedResultEx) oGetOverlappedResultEx;
typedef DWORD(WINAPI* XInputGetState_t)(DWORD, XINPUT_STATE*);
typedef DWORD(WINAPI* XInputGetKeystroke_t)(DWORD, DWORD, PXINPUT_KEYSTROKE);

SHORT realKeyState(int vk) { return oGetAsyncKeyState ? oGetAsyncKeyState(vk) : GetAsyncKeyState(vk); }

// ---------------------------------------------------------------- keyboard and mouse

// Keys held at the moment the menu opens: their release still goes through once, so nothing stays pressed in the
// game. 0: not held, 1: held, otherwise the time its release was let through.
static std::atomic<DWORD> g_held[256];
static std::atomic<LONG> g_frozenX{0}, g_frozenY{0};
static std::atomic<bool> g_wasCut{false};

void applyBlockChange() {
    const bool now = inputCut();
    if (now == g_wasCut.exchange(now) || !now) return;
    for (int vk = 1; vk < 255; vk++) g_held[vk] = (realKeyState(vk) & 0x8000) ? 1 : 0;
    POINT p{};
    if (oGetCursorPos && oGetCursorPos(&p)) { g_frozenX = p.x; g_frozenY = p.y; }
}
static bool releaseGoesThrough(int vk) {
    if (vk <= 0 || vk > 255) return false;
    const DWORD s = g_held[vk];
    if (s == 0) return false;
    const DWORD now = GetTickCount() | 2;  // never 0 or 1
    if (s == 1) { g_held[vk] = now; return true; }
    if ((LONG)(now - s) < 150) return true;  // the other readers of the same release
    g_held[vk] = 0;
    return false;
}
static bool keyIsCut(int vk) { return vk == g_settings.menuKey || inputCut(); }

static void blank(RAWINPUT* r) {
    const DWORD room = r->header.dwSize > sizeof(RAWINPUTHEADER) ? r->header.dwSize - (DWORD)sizeof(RAWINPUTHEADER) : 0;
    memset(&r->data, 0, room < sizeof(r->data) ? room : sizeof(r->data));
    r->header.dwType = RIM_TYPEHID;
}
static void playerLooks() { if (!inputCut()) g_lookAt = GetTickCount() | 1; }

static void filterRaw(RAWINPUT* r) {
    if (r->header.dwType == RIM_TYPEMOUSE && !(r->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) &&
        abs(r->data.mouse.lLastX) + abs(r->data.mouse.lLastY) >= 3) playerLooks();
    if (r->header.dwType == RIM_TYPEKEYBOARD) {
        const int vk = r->data.keyboard.VKey;
        if (!keyIsCut(vk) || ((r->data.keyboard.Flags & RI_KEY_BREAK) && releaseGoesThrough(vk))) return;
        blank(r);
    } else if (r->header.dwType == RIM_TYPEMOUSE && inputCut()) {
        static const struct { USHORT flag; int vk; } ups[] = {
            {RI_MOUSE_LEFT_BUTTON_UP, VK_LBUTTON}, {RI_MOUSE_RIGHT_BUTTON_UP, VK_RBUTTON}, {RI_MOUSE_MIDDLE_BUTTON_UP, VK_MBUTTON},
            {RI_MOUSE_BUTTON_4_UP, VK_XBUTTON1}, {RI_MOUSE_BUTTON_5_UP, VK_XBUTTON2}};
        USHORT keep = 0;
        for (auto& u : ups) if ((r->data.mouse.usButtonFlags & u.flag) && releaseGoesThrough(u.vk)) keep |= u.flag;
        if (!keep) { blank(r); return; }
        memset(&r->data.mouse, 0, sizeof(r->data.mouse));
        r->data.mouse.usButtonFlags = keep;
    }
}
static UINT WINAPI hGetRawInputData(HRAWINPUT h, UINT cmd, LPVOID data, PUINT size, UINT header) {
    const UINT n = oGetRawInputData(h, cmd, data, size, header);
    if (data && cmd == RID_INPUT && n != (UINT)-1 && n > sizeof(RAWINPUTHEADER)) filterRaw((RAWINPUT*)data);
    return n;
}
static UINT WINAPI hGetRawInputBuffer(PRAWINPUT data, PUINT size, UINT header) {
    const UINT n = oGetRawInputBuffer(data, size, header);
    if (data && n != (UINT)-1) {
        RAWINPUT* r = data;
        for (UINT i = 0; i < n; i++) {
            RAWINPUT* next = (RAWINPUT*)(((ULONG_PTR)r + r->header.dwSize + 7) & ~(ULONG_PTR)7);
            filterRaw(r);
            r = next;
        }
    }
    return n;
}

static SHORT WINAPI hGetAsyncKeyState(int vk) { return keyIsCut(vk) ? 0 : oGetAsyncKeyState(vk); }
static SHORT WINAPI hGetKeyState(int vk) {
    const SHORT s = oGetKeyState(vk);
    return keyIsCut(vk) ? (SHORT)(s & 1) : s;  // keep the Caps Lock style toggle bit
}
static BOOL WINAPI hGetKeyboardState(PBYTE keys) {
    const BOOL ok = oGetKeyboardState(keys);
    if (ok && keys) for (int vk = 0; vk < 256; vk++) if (keyIsCut(vk)) keys[vk] &= 1;
    return ok;
}
static BOOL WINAPI hGetCursorPos(LPPOINT p) {
    if (!p || !inputCut()) return oGetCursorPos(p);
    *p = {g_frozenX, g_frozenY};
    return TRUE;
}
static BOOL WINAPI hSetCursorPos(int x, int y) {
    if (inputCut()) { g_frozenX = x; g_frozenY = y; }  // whoever recentres the cursor must read that back
    return oSetCursorPos(x, y);
}

static void filterMessage(MSG* m) {
    const UINT id = m->message;
    bool cut = false;
    if (id >= WM_KEYFIRST && id <= WM_KEYLAST) {
        const int vk = (int)m->wParam;
        switch (id) {
            case WM_SYSKEYDOWN: case WM_SYSKEYUP:
                if (vk == VK_F4 || vk == VK_RETURN || vk == VK_TAB) return;  // Alt+F4, Alt+Enter, Alt+Tab always work
                [[fallthrough]];
            case WM_KEYDOWN: case WM_KEYUP:
                cut = keyIsCut(vk) && !((id == WM_KEYUP || id == WM_SYSKEYUP) && releaseGoesThrough(vk));
                break;
            default: cut = inputCut();  // characters
        }
    } else if (id >= WM_MOUSEFIRST && id <= WM_MOUSELAST && inputCut()) {
        const int vk = id == WM_LBUTTONUP ? VK_LBUTTON : id == WM_RBUTTONUP ? VK_RBUTTON : id == WM_MBUTTONUP ? VK_MBUTTON
                     : id == WM_XBUTTONUP ? (HIWORD(m->wParam) == XBUTTON1 ? VK_XBUTTON1 : VK_XBUTTON2) : 0;
        cut = !(vk && releaseGoesThrough(vk));
    }
    if (cut) { m->message = WM_NULL; m->wParam = 0; m->lParam = 0; }
}
static BOOL WINAPI hPeekMessageW(LPMSG m, HWND w, UINT a, UINT b, UINT f) { const BOOL r = oPeekMessageW(m, w, a, b, f); if (r && m) filterMessage(m); return r; }
static BOOL WINAPI hPeekMessageA(LPMSG m, HWND w, UINT a, UINT b, UINT f) { const BOOL r = oPeekMessageA(m, w, a, b, f); if (r && m) filterMessage(m); return r; }
static BOOL WINAPI hGetMessageW(LPMSG m, HWND w, UINT a, UINT b) { const BOOL r = oGetMessageW(m, w, a, b); if (r > 0 && m) filterMessage(m); return r; }
static BOOL WINAPI hGetMessageA(LPMSG m, HWND w, UINT a, UINT b) { const BOOL r = oGetMessageA(m, w, a, b); if (r > 0 && m) filterMessage(m); return r; }

// ---------------------------------------------------------------- PlayStation controllers (HID reports)

struct KnownHandle { HANDLE h; PadKind kind; DWORD tick; };
struct PendingRead { OVERLAPPED* ov; uint8_t* buffer; PadKind kind; };
static SRWLOCK g_hidLock = SRWLOCK_INIT;
static KnownHandle g_handles[32];
static PendingRead g_reads[32];
static unsigned g_nextHandle, g_nextRead;

// Which controller, if any, a handle is. Windows hands the same values out again: asked again regularly.
static PadKind kindOfHandle(HANDLE h) {
    const DWORD now = GetTickCount();
    AcquireSRWLockShared(&g_hidLock);
    for (auto& k : g_handles)
        if (k.h == h && now - k.tick < (k.kind == PAD_NONE ? 250u : 3000u)) {
            const PadKind r = k.kind;
            ReleaseSRWLockShared(&g_hidLock);
            return r;
        }
    ReleaseSRWLockShared(&g_hidLock);

    PadKind kind = PAD_NONE;
    const DWORD type = GetFileType(h);
    if (type != FILE_TYPE_DISK && type != FILE_TYPE_PIPE) {
        HIDD_ATTRIBUTES a{};
        a.Size = sizeof(a);
        if (HidD_GetAttributes(h, &a)) kind = padKindFromIds(a.VendorID, a.ProductID);
    }
    AcquireSRWLockExclusive(&g_hidLock);
    KnownHandle* slot = nullptr;
    for (auto& k : g_handles) if (k.h == h) slot = &k;
    if (!slot) slot = &g_handles[g_nextHandle++ % ARRAYSIZE(g_handles)];
    *slot = {h, kind, now};
    ReleaseSRWLockExclusive(&g_hidLock);
    return kind;
}
static void controllerGone(HANDLE h) {
    bool known = false;
    AcquireSRWLockExclusive(&g_hidLock);
    for (auto& k : g_handles) if (k.h == h && k.kind != PAD_NONE) { k = {}; known = true; }
    ReleaseSRWLockExclusive(&g_hidLock);
    if (known) { g_padHid = 0; g_padHidSeen = 0; g_padSeen = 0; }
}
static bool isGone(DWORD err) {
    return err == ERROR_DEVICE_NOT_CONNECTED || err == ERROR_GEN_FAILURE || err == ERROR_INVALID_HANDLE ||
           err == ERROR_DEVICE_REMOVED || err == ERROR_FILE_NOT_FOUND || err == ERROR_BAD_COMMAND;
}
static void rememberRead(OVERLAPPED* ov, void* buffer, PadKind kind) {
    AcquireSRWLockExclusive(&g_hidLock);
    PendingRead* slot = nullptr;
    for (auto& r : g_reads) if (r.ov == ov) { slot = &r; break; }
    if (!slot) for (auto& r : g_reads) if (!r.ov) { slot = &r; break; }
    if (!slot) slot = &g_reads[g_nextRead++ % ARRAYSIZE(g_reads)];
    *slot = {ov, (uint8_t*)buffer, kind};
    ReleaseSRWLockExclusive(&g_hidLock);
}
static bool takeRead(OVERLAPPED* ov, PendingRead& out) {
    bool found = false;
    AcquireSRWLockExclusive(&g_hidLock);
    for (auto& r : g_reads) if (r.ov == ov) { out = r; r = {}; found = true; break; }
    ReleaseSRWLockExclusive(&g_hidLock);
    return found;
}
static void filterReport(PadKind kind, uint8_t* report, DWORD len) {
    if (!report || len < 10) return;
    g_padHid = readButtons(kind, report, len);
    if (isLooking(kind, report, len)) playerLooks();
    g_padHidSeen = g_padSeen = GetTickCount();
    if (inputCut()) putAtRest(kind, report, len);
}
static BOOL WINAPI hReadFile(HANDLE h, LPVOID buffer, DWORD want, LPDWORD got, LPOVERLAPPED ov) {
    // Controller reports are small, overlapped reads: everything else goes straight on.
    if (!ov || want < 10 || want > 1024 || !buffer) return oReadFile(h, buffer, want, got, ov);
    const PadKind kind = kindOfHandle(h);
    if (kind == PAD_NONE) return oReadFile(h, buffer, want, got, ov);
    rememberRead(ov, buffer, kind);
    const BOOL ok = oReadFile(h, buffer, want, got, ov);
    const DWORD err = GetLastError();
    PendingRead r;
    if (ok) {
        if (takeRead(ov, r)) filterReport(kind, r.buffer, got && *got ? *got : (DWORD)ov->InternalHigh);
    } else if (err != ERROR_IO_PENDING) {
        takeRead(ov, r);
        if (isGone(err)) controllerGone(h);
    }
    SetLastError(err);
    return ok;
}
static void finishRead(HANDLE h, BOOL ok, LPOVERLAPPED ov, LPDWORD got) {
    if (!ov) return;
    const DWORD err = GetLastError();
    PendingRead r;
    if (!ok) { if (isGone(err)) controllerGone(h); }
    else if (takeRead(ov, r)) filterReport(r.kind, r.buffer, got ? *got : (DWORD)ov->InternalHigh);
    SetLastError(err);
}
static BOOL WINAPI hGetOverlappedResult(HANDLE h, LPOVERLAPPED ov, LPDWORD got, BOOL wait) {
    const BOOL ok = oGetOverlappedResult(h, ov, got, wait);
    finishRead(h, ok, ov, got);
    return ok;
}
static BOOL WINAPI hGetOverlappedResultEx(HANDLE h, LPOVERLAPPED ov, LPDWORD got, DWORD ms, BOOL alert) {
    const BOOL ok = oGetOverlappedResultEx(h, ov, got, ms, alert);
    finishRead(h, ok, ov, got);
    return ok;
}

// ---------------------------------------------------------------- Xbox controllers (XInput)

static std::atomic<DWORD> g_packet[4];

template <int N>
struct XInputHook {
    static XInputGetState_t original;
    static DWORD WINAPI hook(DWORD user, XINPUT_STATE* s) {
        const DWORD r = original(user, s);
        if (user >= 4 || !s) return r;
        if (r != ERROR_SUCCESS) { g_padXInput[user] = 0; return r; }
        g_padXInput[user] = readButtons(s->Gamepad);
        if (isLooking(s->Gamepad.sThumbRX, s->Gamepad.sThumbRY)) playerLooks();
        g_padSeen = GetTickCount();
        if (inputCut()) {
            memset(&s->Gamepad, 0, sizeof(s->Gamepad));
            s->dwPacketNumber = g_packet[user];  // nothing new
        } else g_packet[user] = s->dwPacketNumber;
        return r;
    }
};
template <int N> XInputGetState_t XInputHook<N>::original;

static XInputGetKeystroke_t oXInputGetKeystroke;
static DWORD WINAPI hXInputGetKeystroke(DWORD user, DWORD reserved, PXINPUT_KEYSTROKE k) {
    const DWORD r = oXInputGetKeystroke(user, reserved, k);
    if (r == ERROR_SUCCESS && inputCut()) { if (k) memset(k, 0, sizeof(*k)); return ERROR_EMPTY; }
    return r;
}

// ---------------------------------------------------------------- SDL3, where the launcher uses it

typedef SHORT(__cdecl* SdlAxis_t)(void*, int);
typedef bool(__cdecl* SdlButton_t)(void*, int);
static SdlAxis_t oSdlGamepadAxis, oSdlJoystickAxis;
static SdlButton_t oSdlGamepadButton, oSdlJoystickButton;

static void sdlBit(uint32_t bit, bool on) { if (on) g_padSdl.fetch_or(bit); else g_padSdl.fetch_and(~bit); }
static SHORT __cdecl hSdlGamepadAxis(void* p, int i) {
    const SHORT v = oSdlGamepadAxis(p, i);
    if ((i == 2 || i == 3) && isLooking(v, 0)) playerLooks();  // SDL_GamepadAxis: the right stick
    return inputCut() ? 0 : v;
}
static bool __cdecl hSdlGamepadButton(void* p, int i) {
    const bool v = oSdlGamepadButton(p, i);
    if (!p) return v;
    g_padSeen = GetTickCount();
    switch (i) {  // SDL_GamepadButton
        case 0: sdlBit(PB_ACCEPT, v); break;
        case 1: sdlBit(PB_BACK, v); break;
        case 9: sdlBit(PB_L1, v); break;
        case 10: sdlBit(PB_R1, v); break;
        case 11: sdlBit(PB_UP | PB_DPAD_UP, v); break;
        case 12: sdlBit(PB_DOWN, v); break;
        case 13: sdlBit(PB_LEFT, v); break;
        case 14: sdlBit(PB_RIGHT, v); break;
    }
    return !inputCut() && v;
}
static SHORT __cdecl hSdlJoystickAxis(void* p, int i) { const SHORT v = oSdlJoystickAxis(p, i); return inputCut() ? 0 : v; }
static bool __cdecl hSdlJoystickButton(void* p, int i) { const bool v = oSdlJoystickButton(p, i); return !inputCut() && v; }

// ---------------------------------------------------------------- install

static bool hookAt(void* target, void* detour, void** original, const char* name) {
    if (!target) return false;
    MH_STATUS s = MH_CreateHook(target, detour, original);
    if (s == MH_OK) s = MH_EnableHook(target);
    if (s != MH_OK) logLine("filter %s: %s", name, MH_StatusToString(s));
    return s == MH_OK;
}
#define HOOK(module, name) hookAt((void*)GetProcAddress(module, #name), (void*)h##name, (void**)&o##name, #name)

bool installFilters() {
    if (MH_Initialize() != MH_OK) { logLine("MinHook could not start"); return false; }
    const HMODULE user = GetModuleHandleW(L"user32.dll"), base = GetModuleHandleW(L"kernelbase.dll");
    if (!user || !base) return false;
    int keyboard = 0, pad = 0;
    keyboard += HOOK(user, GetAsyncKeyState);
    keyboard += HOOK(user, GetKeyState);
    keyboard += HOOK(user, GetKeyboardState);
    keyboard += HOOK(user, GetCursorPos);
    keyboard += HOOK(user, SetCursorPos);
    keyboard += HOOK(user, GetRawInputData);
    keyboard += HOOK(user, GetRawInputBuffer);
    keyboard += HOOK(user, PeekMessageW);
    keyboard += HOOK(user, PeekMessageA);
    keyboard += HOOK(user, GetMessageW);
    keyboard += HOOK(user, GetMessageA);
    pad += HOOK(base, GetOverlappedResult);
    pad += HOOK(base, GetOverlappedResultEx);
    pad += HOOK(base, ReadFile);

    // The real XInput libraries, by full path: a mod loader's proxy of the same name ends up here.
    wchar_t dir[MAX_PATH];
    const UINT n = GetSystemDirectoryW(dir, MAX_PATH);
    auto load = [&](const wchar_t* file) -> HMODULE {
        wchar_t path[MAX_PATH + 32];
        lstrcpynW(path, dir, (int)n + 1);
        lstrcatW(path, file);
        return LoadLibraryW(path);
    };
    if (HMODULE x = load(L"\\xinput1_4.dll")) {
        pad += hookAt((void*)GetProcAddress(x, "XInputGetState"), (void*)XInputHook<0>::hook, (void**)&XInputHook<0>::original, "XInputGetState (1.4)");
        pad += hookAt((void*)GetProcAddress(x, (LPCSTR)100), (void*)XInputHook<1>::hook, (void**)&XInputHook<1>::original, "XInputGetStateEx (1.4)");
        pad += HOOK(x, XInputGetKeystroke);
    }
    if (HMODULE x = load(L"\\xinput9_1_0.dll"))
        pad += hookAt((void*)GetProcAddress(x, "XInputGetState"), (void*)XInputHook<2>::hook, (void**)&XInputHook<2>::original, "XInputGetState (9.1.0)");
    logLine("filters: keyboard and mouse %d/11, controller %d/7", keyboard, pad);
    return keyboard == 11 && pad >= 3;
}

void installLateFilters() {
    static bool sdl = false;
    const HMODULE m = sdl ? nullptr : GetModuleHandleW(L"SDL3.dll");
    if (!m) return;
    sdl = true;
    int k = 0;
    k += hookAt((void*)GetProcAddress(m, "SDL_GetGamepadAxis"), (void*)hSdlGamepadAxis, (void**)&oSdlGamepadAxis, "SDL_GetGamepadAxis");
    k += hookAt((void*)GetProcAddress(m, "SDL_GetGamepadButton"), (void*)hSdlGamepadButton, (void**)&oSdlGamepadButton, "SDL_GetGamepadButton");
    k += hookAt((void*)GetProcAddress(m, "SDL_GetJoystickAxis"), (void*)hSdlJoystickAxis, (void**)&oSdlJoystickAxis, "SDL_GetJoystickAxis");
    k += hookAt((void*)GetProcAddress(m, "SDL_GetJoystickButton"), (void*)hSdlJoystickButton, (void**)&oSdlJoystickButton, "SDL_GetJoystickButton");
    logLine("filters: SDL3 %d/4", k);
}

}  // namespace dv
