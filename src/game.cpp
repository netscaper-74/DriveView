// DriveView - the script that runs in the game, once per frame: reads how the player drives, keeps the chosen view.
//
// The functions of the game are called by their hash, as every mod does. Where they come from:
//   - which ones, and how: VISE's documentation, LoronsoDev's mods and benzobak83's GTA6Wheel (all MIT)
//   - the view that the game remembers as "requested": VISE Menu, after ACDevkit's Kerosene and
//     ChuangHoward902's first-person-native (all MIT)
#include "live.h"
#include "view.h"
#include <cstring>

namespace dv {

std::atomic<int> g_gameState{GAME_WAITING};
static std::atomic<bool> g_stop{false};
static const Host* g_host;
static uint8_t* g_image;

// ---------------------------------------------------------------- the game's functions

struct Native { uint64_t hash; const char* name; DWORD silent = 0; bool said = false; };
static Native
    nPlayer{0x6471F11FF69D8A77, "PLAYER_PED_ID"}, nInside{0xE2DA35F466854298, "IS_PED_IN_ANY_VEHICLE"},
    nVehicle{0xE5D157829F6B52FE, "GET_VEHICLE_PED_IS_USING"}, nExists{0xD1F0E9882BD42914, "DOES_ENTITY_EXIST"},
    nSeat{0x8F49AC9944BF22DD, "GET_PED_IN_VEHICLE_SEAT"}, nClass{0xB9A1D69F41F0839E, "GET_VEHICLE_CLASS"},
    nForward{0xA44F6468DBED263F, "GET_ENTITY_FORWARD_VECTOR"}, nVelocity{0x95BE623A0D24F67E, "GET_ENTITY_SPEED_VECTOR"},
    nInput{0x2FB102F52A8CC950, "TRY_GET_VEHICLE_CONTROL_INPUT_VALUE"},
    nPause{0x720E1FEEB8C2F549, "_GET_PAUSE_STATE_FLAGS"}, nLoading{0x6F9A64F38E2B40A7, "GET_IS_LOADING_SCREEN_ACTIVE"},
    nSwitch{0xAD6886E212DF34E0, "IS_PLAYER_SWITCH_IN_PROGRESS"}, nCutscene{0x5729033625EDA6F2, "_IS_CUTSCENE_PLAYING"},
    nCamera{0xB7CB1BED799F158E, "IS_GAMEPLAY_CAM_RENDERING"}, nFirst{0xE391F2AC5DB3E2CB, "IS_FIRST_PERSON_CAMERA_ACTIVE"},
    nBehind{0x02FB2A5D701F2DB0, "IS_GAMEPLAY_CAM_LOOKING_BEHIND"}, nAim{0x46F61F889670BA90, "IS_AIM_CAM_ACTIVE"},
    nGlance{0xFB7667553B540AC9, "GET_GAMEPLAY_CAM_RELATIVE_HEADING"},
    nPart{0x3893EDB145357016, "GET_ENTITY_BONE_INDEX_BY_NAME"}, nPartAt{0xCB97E35A7D305AF1, "GET_WORLD_POSITION_OF_ENTITY_BONE"},
    nCameraAt{0xF467A691A6ACDFDF, "GET_GAMEPLAY_CAM_COORD"}, nFrom{0xD3651963B68394E5, "GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS"},
    nTilt{0x57FC07D866552144, "GET_GAMEPLAY_CAM_RELATIVE_PITCH"}, nReturn{0x9DE5429C2D9AB686, "_CAM_SET_GAMEPLAY_RELATIVE_HEADING_AND_PITCH"};
constexpr uint32_t kSteering = 0x74D5E091, kSteeringWheel = 0x4EFA9C74;  // the game's hashes of "steering" and "steeringwheel"
constexpr int kMotorcycle = 8, kBicycle = 13, kHelicopter = 15, kPlane = 16;

struct Entity {  // 16 bytes in this game
    uint64_t a = 0, b = 0;
    bool any() const { return a || b; }
    bool operator==(const Entity& o) const { return a == o.a && b == o.b; }
};

// One that fails is left alone for two seconds, then tried again: the game may only be loading. The rest of the mod
// goes on without it.
static bool call(Native& n, const uint64_t* args, int count, uint64_t (&r)[4]) {
    memset(r, 0, sizeof(r));
    if (n.silent && (LONG)(GetTickCount() - n.silent) < 2000) return false;
    if (g_host->call(n.hash, args, count, r)) {
        if (n.silent) logLine("game: %s answers again", n.name);
        n.silent = 0;
        n.said = false;
        return true;
    }
    n.silent = GetTickCount() | 1;
    if (!n.said) logLine("game: %s does not answer", n.name);
    n.said = true;
    return false;
}
static bool yes(Native& n, const Entity* e = nullptr, int blanks = 0) {
    uint64_t args[8] = {}, r[4];
    int count = 0;
    if (e) { args[0] = e->a; args[1] = e->b; count = 2; }
    return call(n, args, count + blanks, r) && (r[0] & 0xFF);
}
static bool vec(Native& n, const Entity& e, int blanks, float (&v)[3]) {  // two cells: x and y, then z
    const uint64_t args[4] = {e.a, e.b, 0, 0};
    uint64_t r[4];
    if (!call(n, args, 2 + blanks, r)) return false;
    memcpy(v, r, sizeof(v));
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}

// ---------------------------------------------------------------- the view the game is asked for

// The game keeps the requested view in the same object as the current one, and goes to it by its own means, with
// its own transitions. F7 of the launchers holds the current view directly: it still wins, whatever is asked here.
constexpr uint32_t kViewObject = 0x05073C20, kViewTable = 0x065B7D70;
static const uint8_t kViewCode[] = {0x48, 0x83, 0xEC, 0x28, 0xE8, 0xA7, 0x00, 0x00, 0x00, 0x84, 0xC0, 0x74, 0x09,
                                    0x48, 0x83, 0xC4, 0x28, 0xE9, 0x0A, 0x00, 0x00, 0x00, 0x31, 0xC0};
static bool g_viewKnown;

static uint8_t* viewObject() {
    if (!g_viewKnown) return nullptr;
    uint8_t* const o = ((uint8_t * (*)())(g_image + kViewObject))();
    if (!o || *(uint8_t**)o != g_image + kViewTable) return nullptr;
    return o;
}

static ViewKeeper g_view;

static void keepView(bool first, DWORD now) {
    static bool said = false;
    if (!first && !g_view.busy()) return;  // nothing asked, nothing to put back: the game is not even looked at
    uint8_t* const o = viewObject();
    if (!o) {
        if (first && !said) { said = true; logLine("view: this game does not let the mod choose it"); }
        return;
    }
    g_view.step(first, *(int32_t*)(o + kViewNow), *(int32_t*)(o + kViewWanted), now);
}

// ---------------------------------------------------------------- the sun in reflections

// VISE can hold one of the values the game lights its picture with (its documentation: "Timecycle variables"). The
// two that weigh the sun in reflections are held at a part of what the game wants, only in first person at the wheel.
static Native nLightSet{0x5649534554435631, "VISE::_SET_TIMECYCLE_VAR_OVERRIDE"},
    nLightClear{0x5649534554435630, "VISE::_CLEAR_TIMECYCLE_VAR_OVERRIDE"}, nLightGet{0x5649534554435647, "VISE::_GET_TIMECYCLE_VAR"};
static const uint32_t kSunLights[] = {0xB455286E, 0x30E855A4};  // reflection_tweak_directional, .._directional_mult

static void dimSun(int percent, DWORD now) {
    static bool held = false, said = false;
    static DWORD last = 0;
    uint64_t r[4];
    if (percent >= 100) {
        if (!held) return;
        held = false;
        for (const uint64_t var : kSunLights) call(nLightClear, &var, 1, r);
        return;
    }
    if (held && now - last < 100) return;  // the game's own value moves with the weather
    last = now;
    float game[2] = {};
    for (int i = 0; i < 2; i++) {
        const uint64_t var = kSunLights[i];
        if (!call(nLightGet, &var, 1, r)) return;
        memcpy(&game[i], r, 4);
        if (!std::isfinite(game[i])) continue;
        const float wanted = game[i] * std::sqrt(percent / 100.f);  // one multiplies the other: together, the percentage
        uint64_t args[2] = {var, 0};
        memcpy(&args[1], &wanted, 4);
        if (call(nLightSet, args, 2, r) && (r[0] & 0xFF)) held = true;
    }
    if (!said) { said = true; logLine("sun in reflections: the game's %.2f and %.2f, now at %d %%", game[0], game[1], percent); }
}

// ---------------------------------------------------------------- the steering wheel

// How far it is to the right of the camera, in metres, 0 as long as it is not known. Both places are asked at the same
// moment and seen from the car, so its speed and the slope of the road do not count.
static float wheelAside(const Entity& vehicle, const Drive& d, DWORD now) {
    static Entity last;
    static WheelGauge gauge;
    static int part = -1, lines = 0;
    static bool asked = false, said = false;
    static DWORD at = 0;
    uint64_t r[4];
    if (!(vehicle == last)) { last = vehicle; gauge.forget(); asked = said = false; }
    if (!asked) {
        const uint64_t args[3] = {vehicle.a, vehicle.b, kSteeringWheel};
        if (!call(nPart, args, 3, r)) return 0;
        asked = true;
        part = (int32_t)r[0];
        if (part < 0 && lines < 30) { lines++; logLine("wheel: this vehicle does not say where it is"); }
    }
    if (part < 0) return 0;
    // Only with the head at rest: straight on, eyes on the road.
    const DWORD since = now - at;
    if (since < 50) return gauge.known() ? gauge.at : 0;
    at = now;
    if (!d.busy && std::fabs(d.glance) < 6 && std::fabs(d.turning) < 5 && std::fabs(d.pushing) < 5) {
        float seen[2][3];  // the wheel, the camera
        for (int i = 0; i < 2; i++) {
            const uint64_t which[3] = {vehicle.a, vehicle.b, (uint64_t)(uint32_t)part};
            if (!(i ? call(nCameraAt, nullptr, 0, r) : call(nPartAt, which, 3, r))) return gauge.known() ? gauge.at : 0;
            const uint64_t from[4] = {vehicle.a, vehicle.b, r[0], r[1]};
            if (!call(nFrom, from, 4, r)) return gauge.known() ? gauge.at : 0;
            memcpy(seen[i], r, sizeof(seen[i]));
        }
        const float right = seen[0][0] - seen[1][0], ahead = seen[0][1] - seen[1][1], up = seen[0][2] - seen[1][2];
        gauge.step(right, ahead, (since < 100 ? since : 100) / 1000.f);
        const bool odd = !WheelGauge::likely(right, ahead);
        if (!said && lines < 30 && (gauge.known() || odd)) {
            said = true; lines++;
            logLine("wheel: %+.1f cm to the right of the camera, %.1f ahead, %+.1f up%s", right * 100, ahead * 100, up * 100, odd ? ", not believed" : "");
        }
    }
    return gauge.known() ? gauge.at : 0;
}

// ---------------------------------------------------------------- third person

static float number(Native& n) {  // one that answers with a single number, 0 if it does not
    uint64_t r[4];
    float v = 0;
    if (call(n, nullptr, 0, r)) memcpy(&v, r, 4);
    return std::isfinite(v) ? v : 0.f;
}

// How far the camera is from the vehicle, and the way back behind it once the player has let go of the stick. That
// way is the game's own: it keeps clear of walls, and the stick takes over whenever it is touched.
static void fromOutside(const Entity& vehicle, Drive& d, DWORD now, float dt) {
    static Entity last;
    static ReturnKeeper keeper;
    static float away = 0, tilt = 0;
    static bool tiltKnown = false, tried = false;
    static DWORD tiltAt = 0;
    static int lines = 0;
    const Settings& s = g_settings;
    if (!(vehicle == last)) { last = vehicle; keeper = {}; away = 0; tiltKnown = false; }
    const bool swings = s.lookThird || (s.nodThird && s.nod);  // the picture turns around the vehicle
    if (!s.enabled || d.first || d.flying || !d.live || (!swings && !s.backAfter)) { keeper = {}; away = 0; return; }

    d.glance = number(nGlance) * kDeg;
    uint64_t r[4];
    if (swings) {
        float far_ = 0;
        if (call(nCameraAt, nullptr, 0, r)) {
            const uint64_t from[4] = {vehicle.a, vehicle.b, r[0], r[1]};
            float v[3];
            if (call(nFrom, from, 4, r)) { memcpy(v, r, sizeof(v)); far_ = std::sqrt(dot3(v, v)); }
        }
        if (!(far_ > 1.f && far_ < 25.f)) away = 0;  // not the camera behind the vehicle
        else away = away > 0 ? away + (far_ - away) * (1.f - std::exp(-dt / 0.15f)) : far_;
        d.away = away;
    }

    const DWORD moved = g_lookAt;
    const bool touched = moved && (LONG)(now - moved) < 120;
    const float seconds = keeper.step(touched, d.busy, d.glance, d.speed, s.backAfter * 0.5f, (float)s.backPace, dt);
    d.looking = keeper.looking();
    if (tried && !keeper.turned && lines < 30) { lines++; logLine("behind the car: the camera is at %+.0f deg", d.glance); }
    if (!keeper.turned) tried = false;
    if (seconds > 0) {
        // As high as it was before the player moved it.
        const float to[3] = {0.f, tiltKnown ? tilt : number(nTilt), seconds};
        uint64_t args[3] = {};
        for (int i = 0; i < 3; i++) memcpy(&args[i], &to[i], 4);
        const bool ok = call(nReturn, args, 3, r);
        tried = true;
        if (lines < 30) { lines++; logLine("behind the car: from %+.0f deg in %.1f s, at %.0f km/h%s", d.glance, seconds, d.speed, ok ? "" : ", refused"); }
    } else if (s.backAfter && !keeper.turned && !d.busy && std::fabs(d.glance) < 10 && d.speed > 20 && now - tiltAt >= 100) {
        tiltAt = now;
        const float t = clampf(number(nTilt), -0.6f, 0.6f);
        tilt = tiltKnown ? tilt + (t - tilt) * 0.1f : t;
        tiltKnown = true;
    }
}

// ---------------------------------------------------------------- every frame

static Drive look(DWORD now) {
    static Entity lastVehicle;
    static float lastHeading, lastSpeed, turning, pushing, lastSign = 1;
    static SteeringSign sign;
    static LARGE_INTEGER rate, last;

    Drive d;
    if (yes(nPause) || yes(nLoading) || yes(nSwitch) || yes(nCutscene)) return d;
    uint64_t r[4];
    if (!call(nPlayer, nullptr, 0, r)) return d;
    const Entity ped{r[0], r[1]};
    if (!ped.any()) return d;
    d.live = yes(nCamera) || nCamera.silent;
    d.first = yes(nFirst, nullptr, 3);
    d.busy = yes(nBehind) || yes(nAim);
    d.vehicle = yes(nInside, &ped, 3);

    Entity vehicle;
    if (d.vehicle) {
        const uint64_t args[3] = {ped.a, ped.b, 0};
        if (call(nVehicle, args, 3, r)) vehicle = {r[0], r[1]};
        if (vehicle.any() && !yes(nExists, &vehicle)) vehicle = {};
    }

    LARGE_INTEGER ticks;
    QueryPerformanceCounter(&ticks);
    if (!rate.QuadPart) { QueryPerformanceFrequency(&rate); last = ticks; }
    const float dt = clampf((float)((double)(ticks.QuadPart - last.QuadPart) / (double)rate.QuadPart), 0.f, 0.25f);
    last = ticks;

    if (!vehicle.any()) { lastVehicle = {}; return d; }
    const uint64_t self[2] = {vehicle.a, vehicle.b};
    if (call(nClass, self, 2, r)) { const int c = (int)r[0]; d.bike = c == kMotorcycle || c == kBicycle; d.flying = c == kHelicopter || c == kPlane; }

    float f[3], v[3];
    if (!vec(nForward, vehicle, 0, f) || !vec(nVelocity, vehicle, 1, v)) return d;
    memcpy(d.ahead, f, sizeof(d.ahead));
    d.speed = dot3(f, v) * 3.6f;
    const float heading = std::atan2(f[1], f[0]) * kDeg;  // grows to the left
    if (!(vehicle == lastVehicle) || dt <= 0.0005f) { lastVehicle = vehicle; turning = pushing = 0; }
    else {
        const float turned = std::remainder(heading - lastHeading, 360.f) / dt, pushed = (d.speed - lastSpeed) / 3.6f / dt;
        const float keep = std::exp(-dt / 0.09f);
        // A crash or a respawn is not a corner.
        turning = keep * turning + (1 - keep) * clampf(turned, -200.f, 200.f);
        pushing = keep * pushing + (1 - keep) * clampf(pushed, -14.f, 14.f);
    }
    lastHeading = heading; lastSpeed = d.speed;
    d.turning = turning; d.pushing = pushing;

    // The player's own steering, never a taxi driver's.
    const uint64_t driverSeat[3] = {vehicle.a, vehicle.b, ~0ull};
    if (call(nSeat, driverSeat, 3, r) && Entity{r[0], r[1]} == ped) {
        d.atWheel = !d.bike;
        uint64_t value = 0;
        const uint64_t args[4] = {vehicle.a, vehicle.b, kSteering, (uint64_t)&value};
        float s;
        if (call(nInput, args, 4, r) && (r[0] & 0xFF)) {
            memcpy(&s, &value, 4);
            if (std::isfinite(s)) d.steer = clampf(s, -1.f, 1.f);
        }
        d.steer *= sign.learn(d.steer, d.turning, d.speed, dt);
        if (sign.sign != lastSign) { lastSign = sign.sign; logLine("steering: the other way round in this game, corrected"); }
    }
    if (d.first && call(nGlance, nullptr, 0, r)) {
        float g;
        memcpy(&g, r, 4);
        if (std::isfinite(g)) d.glance = g * kDeg;  // the game answers in radians, -pi .. pi
    }
    if (d.first && d.atWheel && g_settings.enabled && g_settings.wheelCentre) d.wheel = wheelAside(vehicle, d, now);
    fromOutside(vehicle, d, now, dt);
    return d;
}

// Enough in the log to see from a report what the camera did, not enough to fill a disk.
static void report(const Drive& d, DWORD now) {
    static DWORD at = 0;
    static int lines = 0, lastFirst = -1;
    if (!d.live) return;
    if (d.vehicle && (int)d.first != lastFirst) { lastFirst = d.first; logLine("view: %s person in a vehicle", d.first ? "first" : "third"); }
    if (!d.vehicle || std::fabs(d.speed) < 15 || now - at < 4000 || lines >= 90) return;
    at = now; lines++;
    logLine("drive: %3.0f km/h, steering %+.2f, turning %+.0f deg/s, pushing %+.1f, glance %+.0f%s | camera %+.1f deg, %+.1f cm, fov %.1f -> %.1f",
            d.speed, d.steer, d.turning, d.pushing, d.glance, d.busy ? " (busy)" : "", (float)g_live.shownYaw, g_live.shownSide * 100, (float)g_live.gameFov, (float)g_live.shownFov);
}

void scriptStop() {
    g_stop = true;
    g_live.write({});
}

void scriptMain(const Host& host, uint8_t* image) {
    g_host = &host;
    g_image = image;
    g_stop = false;
    g_viewKnown = !memcmp(image + kViewObject, kViewCode, sizeof(kViewCode));
    if (!g_viewKnown) logLine("view: the game's code is not what the mod knows");
    installCameraHook(image);
    g_gameState = GAME_READY;
    logLine("script: running, through %s", host.name);

    bool wantedFirst = false, hair = false;
    DWORD changed = 0;
    while (!g_stop) {
        host.wait(0);
        const DWORD now = GetTickCount();
        if (!hair) hair = installHairFix(image);
        const Drive d = look(now);
        const bool on = g_settings.enabled;
        g_live.write(on ? d : Drive{});  // off: the view goes back to the game's, as in a pause
        dimSun(on && d.live && d.vehicle && d.first ? (int)g_settings.sunGlass : 100, now);
        if (!d.live) continue;
        const Settings& s = g_settings;
        const bool first = on && (d.vehicle ? (d.bike ? s.viewBike : s.viewCar) : s.viewFoot) == VIEW_FIRST;
        if (first != wantedFirst) { wantedFirst = first; changed = now; }
        if (now - changed >= 250) keepView(first, now);  // getting in or out settles first
        if (on) report(d, now);
    }
    dimSun(100, GetTickCount());
    if (g_view.busy()) keepView(false, GetTickCount());
}

}  // namespace dv
