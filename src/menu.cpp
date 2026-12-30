// DriveView - the menu's own thread: hotkey, pages, values. Taken from ForceInput and cut down.
#include "live.h"
#include "mods.h"
#include "overlay.h"
#include "ui.h"
#include <cstdarg>
#include <objidl.h>
#include <gdiplus.h>

namespace dv {

static Overlay g_menu;

int language() {
    static const int automatic = languageOf(GetUserDefaultUILanguage());
    return g_settings.language > 0 ? g_settings.language - 1 : automatic;
}
static const wchar_t* tr(int id) { return text(language(), id); }
static std::wstring format(const wchar_t* f, ...) {
    wchar_t b[300];
    va_list a;
    va_start(a, f);
    if (vswprintf(b, 300, f, a) < 0) b[299] = 0;
    va_end(a);
    return b;
}

// ---------------------------------------------------------------- styles: several settings in one

struct Style { int name, lookCar, lookBike, lookFast, lookBack, fovSpeed, fovBrake, nod; };
static const Style kStyles[] = {
    {T_OFF, 0, 0, 5, 5, 0, 0, 0},
    {T_LIGHT, 7, 5, 4, 5, 4, 1, 1},
    {T_NORMAL, 12, 8, 5, 5, 8, 3, 2},
    {T_STRONG, 20, 14, 7, 6, 14, 5, 4},
};
constexpr int kStyleCount = ARRAYSIZE(kStyles);

static int currentStyle() {
    const Settings& s = g_settings;
    for (int k = 0; k < kStyleCount; k++) {
        const Style& t = kStyles[k];
        if (s.lookCar == t.lookCar && s.lookBike == t.lookBike && s.fovSpeed == t.fovSpeed && s.fovBrake == t.fovBrake &&
            s.nod == t.nod && (k != 0 || s.lookThird == 0) &&
            (k == 0 || (s.lookFast == t.lookFast && s.lookBack == t.lookBack))) return k;
    }
    return -1;
}
static void setStyle(int k) {
    const Style& t = kStyles[k];
    Settings& s = g_settings;
    s.lookCar = t.lookCar; s.lookBike = t.lookBike; s.lookFast = t.lookFast; s.lookBack = t.lookBack;
    s.fovSpeed = t.fovSpeed; s.fovBrake = t.fovBrake; s.nod = t.nod;
    if (!k) s.lookThird = 0;  // off is off, from outside too
}

// ---------------------------------------------------------------- pages

static const KnownMod kMods[] = {
    {L"AutoIndicators", T_INDICATORS, T_INDICATORS_H},
    {L"ImmersiveLights", T_LIGHTS, T_LIGHTS_H},
    {L"RadioVolume", T_VOLUME, T_VOLUME_H},
};
static ModState g_mods[ARRAYSIZE(kMods)];  // read when the page opens
static void readMods() { for (size_t k = 0; k < ARRAYSIZE(kMods); k++) g_mods[k] = modState(g_plugins, kMods[k].name); }

enum Id { I_NONE, I_STYLE, I_PAGE, I_RESET, I_CLOSE, I_VALUE, I_MOD, I_KEY };
struct Item {
    MenuRow row;
    int id = I_NONE, index = 0, help = 0;
    std::atomic<int>* value = nullptr;
    int min = 0, max = 0, step = 1;
};

static int g_page, g_rows[P_COUNT];
static std::vector<Item> g_items;
static int g_note;           // result of the last action, shown until the next one
static bool g_confirm, g_capturing;
static DWORD g_lastAction;

static Item& add(int id, int label, int help) {
    Item i;
    i.id = id; i.row.label = tr(label); i.help = help;
    g_items.push_back(i);
    return g_items.back();
}
static void addPage(int page, int label, int help) {
    Item& i = add(I_PAGE, label, help);
    i.index = page; i.row.sub = true;
}
static Item& addValue(int label, int help, std::atomic<int>& v, int min, int max, int step, const std::wstring& shown) {
    Item& i = add(I_VALUE, label, help);
    i.value = &v; i.min = min; i.max = max; i.step = step;
    i.row.value = shown; i.row.arrows = true;
    return i;
}
static Item& addChoice(int label, int help, std::atomic<int>& v, std::initializer_list<int> names) {
    return addValue(label, help, v, 0, (int)names.size() - 1, 1, tr(names.begin()[std::clamp((int)v, 0, (int)names.size() - 1)]));
}
static void addLook(int label, int help, std::atomic<int>& v) { addValue(label, help, v, 0, 30, 1, v ? format(L"%d°", (int)v) : tr(T_OFF)); }
static void addFov(int label, std::atomic<int>& v) { addValue(label, T_FOV_VIEW_H, v, -10, 50, 1, v ? format(L"%+d°", (int)v) : tr(T_GAME)); }

static void build() {
    Settings& s = g_settings;
    g_items.clear();
    switch (g_page) {
        case P_MAIN: {
            const bool off = !s.enabled;  // what does nothing then is greyed, and can still be set
            addChoice(T_POWER, T_POWER_H, s.enabled, {T_OFF, T_ON});
            Item& style = add(I_STYLE, T_STYLE, T_STYLE_H);
            style.row.gap = true;
            style.row.dim = off;
            const int now = currentStyle();
            style.row.value = tr(now < 0 ? T_CUSTOM : kStyles[now].name);
            style.row.arrows = true;
            addPage(P_CORNERS, T_CORNERS, T_CORNERS_H);
            g_items.back().row.dim = off;
            addPage(P_FOV, T_FOV, T_FOV_H);
            g_items.back().row.dim = off;
            addPage(P_VIEW, T_VIEW, T_VIEW_H);
            g_items.back().row.dim = off;
            addPage(P_THIRD, T_OUTSIDE, T_OUTSIDE_H);
            g_items.back().row.dim = off;
            addPage(P_CENTRE, T_CENTRE, T_CENTRE_H);
            g_items.back().row.dim = off;
            addPage(P_MODS, T_MODS, T_MODS_H);
            addPage(P_OPTIONS, T_OPTIONS, T_OPTIONS_H);
            Item& reset = add(I_RESET, T_RESET, T_RESET_H);
            reset.row.gap = true;
            if (g_confirm) reset.row.value = tr(T_CONFIRM);
            add(I_CLOSE, T_CLOSE, T_CLOSE_H);
            break;
        }
        case P_CORNERS:
            addLook(T_CAR, T_CAR_H, s.lookCar);
            addLook(T_BIKE, T_BIKE_H, s.lookBike);
            addValue(T_FAST, T_FAST_H, s.lookFast, 1, 10, 1, format(L"%d", (int)s.lookFast));
            addValue(T_BACK, T_BACK_H, s.lookBack, 1, 10, 1, format(L"%d", (int)s.lookBack));
            addValue(T_SMOOTH, T_SMOOTH_H, s.lookSmooth, 0, 10, 1, s.lookSmooth ? format(L"%d", (int)s.lookSmooth) : tr(T_OFF));
            addValue(T_STILL, T_STILL_H, s.lookStill, 0, 50, 5, s.lookStill ? format(L"%d %%", (int)s.lookStill) : tr(T_OFF));
            addValue(T_FROM, T_FROM_H, s.lookFrom, 0, 80, 5, format(L"%d km/h", (int)s.lookFrom));
            addValue(T_NOD, T_NOD_H, s.nod, 0, 10, 1, s.nod ? format(L"%.1f°", s.nod * 0.5) : tr(T_OFF)).row.gap = true;
            addValue(T_HORIZON, T_HORIZON_H, s.horizon, 0, 100, 10, format(L"%d %%", (int)s.horizon));
            break;
        case P_FOV:
            addFov(T_FOV_CAR1, s.fovCarFirst);
            addFov(T_FOV_CAR3, s.fovCarThird);
            addFov(T_FOV_FOOT1, s.fovFootFirst);
            addFov(T_FOV_FOOT3, s.fovFootThird);
            addValue(T_SPEED, T_SPEED_H, s.fovSpeed, 0, 25, 1, s.fovSpeed ? format(L"+%d°", (int)s.fovSpeed) : tr(T_OFF)).row.gap = true;
            addValue(T_SPEED_AT, T_SPEED_AT_H, s.fovSpeedAt, 80, 300, 10, format(L"%d km/h", (int)s.fovSpeedAt));
            addChoice(T_SPEED_3, T_SPEED_3_H, s.fovSpeedThird, {T_NO, T_YES});
            addValue(T_BRAKE, T_BRAKE_H, s.fovBrake, 0, 15, 1, s.fovBrake ? format(L"-%d°", (int)s.fovBrake) : tr(T_OFF));
            break;
        case P_VIEW:
            addChoice(T_ON_FOOT, T_VIEW_ROW_H, s.viewFoot, {T_THIRD, T_FIRST});
            addChoice(T_CAR, T_VIEW_ROW_H, s.viewCar, {T_THIRD, T_FIRST});
            addChoice(T_BIKE, T_VIEW_ROW_H, s.viewBike, {T_THIRD, T_FIRST});
            addValue(T_SUN, T_SUN_H, s.sunGlass, 0, 100, 10, s.sunGlass < 100 ? format(L"%d %%", (int)s.sunGlass) : tr(T_GAME)).row.gap = true;
            break;
        case P_THIRD:
            addValue(T_CORNERS, T_OUT_LOOK_H, s.lookThird, 0, 25, 1, s.lookThird ? format(L"%d°", (int)s.lookThird) : tr(T_OFF));
            addValue(T_OUT_BACK, T_OUT_BACK_H, s.backAfter, 0, 10, 1, s.backAfter ? format(tr(T_AFTER), s.backAfter / 2, s.backAfter % 2 * 5) : tr(T_GAME)).row.gap = true;
            addValue(T_OUT_PACE, T_OUT_PACE_H, s.backPace, 1, 10, 1, format(L"%d", (int)s.backPace));
            g_items.back().row.dim = !s.backAfter;
            addChoice(T_BRAKE, T_OUT_BRAKE_H, s.brakeThird, {T_NO, T_YES}).row.gap = true;
            g_items.back().row.dim = !s.fovBrake;
            addChoice(T_OUT_NOD, T_OUT_NOD_H, s.nodThird, {T_NO, T_YES});
            g_items.back().row.dim = !s.nod;
            break;
        case P_CENTRE:
            addValue(T_SIDE, T_SIDE_H, s.side, -15, 15, 1, s.side ? format(tr(s.side < 0 ? T_TO_LEFT : T_TO_RIGHT), std::abs((int)s.side)) : tr(T_GAME));
            addChoice(T_WHEEL, T_WHEEL_H, s.wheelCentre, {T_NO, T_YES});
            addChoice(T_FIXED, T_FIXED_H, s.carFixed, {T_NO, T_YES}).row.gap = true;
            break;
        case P_MODS:
            for (int k = 0; k < (int)ARRAYSIZE(kMods); k++) {
                static const int values[] = {T_ABSENT, T_NO_SWITCH, T_NO, T_YES};
                const ModState m = g_mods[k];
                Item& i = add(I_MOD, kMods[k].label, m == MOD_ABSENT ? T_ABSENT_H : m == MOD_NO_SWITCH ? T_NO_SWITCH_H : kMods[k].help);
                i.index = k; i.row.value = tr(values[m]);
                i.row.dim = m <= MOD_NO_SWITCH; i.row.arrows = !i.row.dim;
            }
            break;
        case P_OPTIONS:
            add(I_KEY, T_KEY, T_KEY_H).row.value = g_capturing ? std::wstring(tr(T_PRESS_KEY)) : keyName(s.menuKey);
            addChoice(T_PAD, T_PAD_H, s.padShortcut, {T_NO, T_YES});
            addChoice(T_SIZE, T_SIZE_H, s.menuSize, {T_SMALL, T_MEDIUM, T_LARGE});
            addValue(T_LANGUAGE, T_LANGUAGE_H, s.language, 0, kLanguageCount, 1, s.language ? kLanguages[s.language - 1] : tr(T_AUTO));
            break;
    }
    g_rows[g_page] = std::clamp(g_rows[g_page], 0, max(0, (int)g_items.size() - 1));
}

static MenuView currentView() {
    build();
    static const int titles[P_COUNT] = {0, T_CORNERS, T_FOV, T_VIEW, T_OUTSIDE, T_CENTRE, T_MODS, T_OPTIONS};
    MenuView v;
    v.title = g_page == P_MAIN ? L"DriveView" : tr(titles[g_page]);
    const int state = g_gameState;
    v.right = tr(state == GAME_WAITING ? T_WAITING : state == GAME_OTHER_BUILD ? T_OTHER_BUILD : !g_cameraHooked ? T_NO_CAMERA : g_settings.enabled ? T_READY : T_OFF);
    v.row = g_rows[g_page];
    for (auto& i : g_items) v.rows.push_back(i.row);
    v.help = tr(g_note ? g_note : g_items[(size_t)v.row].help);
    v.hint = format(tr(T_HINT), keyName(g_settings.menuKey).c_str());
    return v;
}

static void drawNow() {
    RECT r;
    float scale;
    if (!gameArea(r, scale)) return;
    static const float sizes[] = {0.8f, 1.f, 1.3f};
    scale *= sizes[std::clamp((int)g_settings.menuSize, 0, 2)];
    scale = min(scale, min((r.right - r.left) / 620.f, (r.bottom - r.top) / 514.f));  // always fits
    SIZE s;
    // On the left: the middle of the screen stays free, to see the effect of what is being changed.
    if (HBITMAP b = drawMenu(currentView(), scale, s))
        g_menu.show(b, s, {r.left + (LONG)(40 * scale), r.top + (r.bottom - r.top - s.cy) / 2});
}

// ---------------------------------------------------------------- actions

static bool g_was[256];
static bool pressed(int vk) {  // since the last look
    const bool down = realKeyState(vk) & 0x8000, edge = down && !g_was[vk];
    g_was[vk] = down;
    return edge;
}
static void syncKeys() { for (int vk = 1; vk < 256; vk++) g_was[vk] = realKeyState(vk) & 0x8000; }

static bool canBeMenuKey(int vk) {
    if (vk < 8 || vk == VK_ESCAPE || vk == VK_RETURN || vk == VK_SPACE || (vk >= VK_LEFT && vk <= VK_DOWN)) return false;
    return !(vk >= VK_SHIFT && vk <= VK_MENU) && !(vk >= VK_LSHIFT && vk <= VK_RMENU) && vk != VK_LWIN && vk != VK_RWIN && vk != VK_PACKET;
}

static void openMenu() {
    g_page = P_MAIN;
    g_rows[P_MAIN] = 0;
    g_capturing = g_confirm = false;
    g_note = 0;
    g_lastAction = GetTickCount();
    g_menuOpen = true;
    applyBlockChange();
    syncKeys();
    drawNow();
}
static void closeMenu() {
    g_capturing = false;
    g_drainUntil = (GetTickCount() + 250) | 1;  // the press that closed it is not for the game
    g_menuOpen = false;
    g_menu.hide();
    saveSettings();
}
static void goBack() {
    if (g_page == P_MAIN) { closeMenu(); return; }
    g_page = P_MAIN;
}

static void change(const Item& i, int dir, bool wrap) {
    if (i.id == I_STYLE) {
        const int now = currentStyle();
        setStyle(now < 0 ? (dir > 0 ? 2 : 1) : wrap ? (now + dir + kStyleCount) % kStyleCount : std::clamp(now + dir, 0, kStyleCount - 1));
    } else if (i.id == I_MOD) {
        ModState& m = g_mods[i.index];
        if (m <= MOD_NO_SWITCH) return;
        const bool on = m == MOD_OFF;
        if (switchMod(g_plugins, kMods[i.index].name, on)) { m = on ? MOD_ON : MOD_OFF; g_note = T_SOON; }
        else g_note = T_FAILED;
        logLine("mods: %ls %s%s", kMods[i.index].name, on ? "on" : "off", g_note == T_FAILED ? ", could not be written" : "");
        return;
    } else if (i.id == I_VALUE) {
        int v = *i.value + dir * i.step;
        if (v > i.max) v = wrap ? i.min : i.max;
        if (v < i.min) v = wrap ? i.max : i.min;
        *i.value = v;
        if (i.value == &g_settings.enabled) logLine("menu: DriveView %s", v ? "on" : "off");
    } else return;
    saveSettings();
}

static void activate(const Item& i) {
    if (i.id == I_RESET && !g_confirm) { g_confirm = true; return; }  // twice for what cannot be undone
    g_confirm = false;
    switch (i.id) {
        case I_PAGE:
            g_page = i.index;
            g_rows[g_page] = 0;
            if (g_page == P_MODS) readMods();
            break;
        case I_RESET: resetSettings(); g_note = T_RESET_DONE; break;
        case I_CLOSE: closeMenu(); break;
        case I_KEY: g_capturing = true; syncKeys(); break;
        default: change(i, 1, true);
    }
}

static void act(uint32_t a) {
    if (!a) return;
    g_lastAction = GetTickCount();
    g_note = 0;
    int& row = g_rows[g_page];
    const int count = (int)g_items.size();
    if (!(a & A_OK)) g_confirm = false;
    if (a & A_BACK) goBack();
    else if (a & A_UP) row = (row + count - 1) % count;
    else if (a & A_DOWN) row = (row + 1) % count;
    else {
        const Item item = g_items[(size_t)row];
        if (a & A_OK) activate(item);
        else change(item, a & A_RIGHT ? 1 : -1, item.id == I_VALUE && item.max - item.min <= 3);
    }
    if (g_menuOpen) drawNow();
}

HBITMAP previewPage(int page, int row, float scale, SIZE& size) {
    g_page = page;
    g_rows[page] = row;
    if (page == P_MODS) readMods();
    return drawMenu(currentView(), scale, size);
}
int previewRows(int page) { g_page = page; build(); return (int)g_items.size(); }
void previewAct(int page, int row, int action) {
    g_page = page;
    g_rows[page] = row;
    if (page == P_MODS) readMods();
    build();
    act((uint32_t)action);
}

// ---------------------------------------------------------------- loop

static uint32_t padButtons() {
    const DWORD t = g_padSeen;
    if (!t || GetTickCount() - t > 1500) return 0;
    uint32_t b = g_padHid | g_padSdl;
    for (auto& x : g_padXInput) b |= x;
    return b;
}

DWORD WINAPI menuThread(void*) {
    Gdiplus::GdiplusStartupInput in;
    ULONG_PTR token;
    if (Gdiplus::GdiplusStartup(&token, &in, nullptr) != Gdiplus::Ok) { logLine("GDI+ could not start: no menu"); return 0; }
    g_menu.create(L"DriveView");

    uint32_t padWas = 0, dirsWas = 0;
    DWORD late = 0, repeatAt = 0;
    bool wasFront = false;
    const DWORD self = GetCurrentProcessId();
    logLine("menu: ready, %ls opens it", keyName(g_settings.menuKey).c_str());

    for (;;) {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        Sleep(g_menu.visible() ? 8 : 15);
        const DWORD now = GetTickCount();
        if (now - late > 1000) { late = now; installLateFilters(); }

        // Only listen while the game is the window in front.
        const HWND front = GetForegroundWindow();
        DWORD pid = 0;
        if (front) GetWindowThreadProcessId(front, &pid);
        const bool isFront = pid == self && front != g_menu.handle();
        if (isFront && g_gameWindow != front) {
            RECT r;
            if (GetClientRect(front, &r) && r.right >= 640 && r.bottom >= 360) g_gameWindow = front;
        }
        if (g_drainUntil && !g_menuOpen && (LONG)(now - g_drainUntil) >= 0) { g_drainUntil = 0; applyBlockChange(); }
        if (!isFront) {
            if (g_menuOpen) closeMenu();
            wasFront = false;
            g_menu.animate();
            continue;
        }
        if (!wasFront) {  // back in the game: what is held now is not a new press
            wasFront = true;
            syncKeys();
            padWas = ~0u;
        }

        const uint32_t pad = padButtons(), padNew = pad & ~padWas;
        padWas = pad;

        // a held arrow, stick or D-pad repeats
        uint32_t dirs = pad & (PB_UP | PB_DOWN | PB_LEFT | PB_RIGHT), repeated = 0;
        if (g_menuOpen) {
            static const struct { int vk; uint32_t b; } arrows[] = {{VK_UP, PB_UP}, {VK_DOWN, PB_DOWN}, {VK_LEFT, PB_LEFT}, {VK_RIGHT, PB_RIGHT}};
            for (auto& k : arrows) if (realKeyState(k.vk) & 0x8000) dirs |= k.b;
        }
        if (dirs != dirsWas) repeatAt = now + 420;
        else if (g_menuOpen && dirs && (LONG)(now - repeatAt) >= 0) {
            repeatAt = now + 110;
            const Item& at = g_items[(size_t)g_rows[g_page]];
            repeated = at.id == I_VALUE && at.max - at.min > 3 ? dirs : dirs & (PB_UP | PB_DOWN);  // a switch flips once
        }
        dirsWas = dirs;

        if (g_menuOpen && g_capturing) {
            if (pressed(VK_ESCAPE) || (padNew & PB_BACK)) { g_capturing = false; g_lastAction = now; drawNow(); }
            for (int vk = 8; vk < 255 && g_capturing; vk++)
                if (canBeMenuKey(vk) && pressed(vk)) {
                    g_settings.menuKey = vk;
                    g_capturing = false;
                    g_lastAction = now;
                    saveSettings();
                    drawNow();
                }
        } else {
            const bool chord = g_settings.padShortcut && (pad & PB_OPEN) == PB_OPEN && (padNew & PB_OPEN);
            if (pressed(g_settings.menuKey) || chord) {
                if (g_menuOpen) closeMenu(); else openMenu();
            } else {
                uint32_t a = 0;
                static const struct { int vk; uint32_t a; } keys[] = {
                    {VK_UP, A_UP}, {VK_DOWN, A_DOWN}, {VK_LEFT, A_LEFT}, {VK_RIGHT, A_RIGHT},
                    {VK_RETURN, A_OK}, {VK_SPACE, A_OK}, {VK_ESCAPE, A_BACK}, {VK_BACK, A_BACK}};
                for (auto& k : keys) if (pressed(k.vk)) a |= k.a;
                static const struct { uint32_t b, a; } buttons[] = {
                    {PB_UP, A_UP}, {PB_DOWN, A_DOWN}, {PB_LEFT, A_LEFT}, {PB_RIGHT, A_RIGHT}, {PB_ACCEPT, A_OK}, {PB_BACK, A_BACK}};
                for (auto& k : buttons) if ((padNew | repeated) & k.b) a |= k.a;
                if (g_menuOpen) act(a);
            }
        }
        if (g_menuOpen && GetTickCount() - g_lastAction > 60000) closeMenu();  // the time now: an action may be newer than this turn
        g_menu.animate();
    }
}

}  // namespace dv
