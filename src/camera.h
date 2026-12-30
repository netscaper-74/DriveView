// DriveView - the camera's movements, as plain arithmetic: nothing of the game here, so tests/ can check it.
//
// Angles are in degrees. Yaw: + is left. Pitch: + is up. Steering: + is right.
#pragma once
#include <cmath>

namespace dv {

constexpr float kDeg = 57.29577951f;

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
inline float smoothstep(float a, float b, float v) {
    if (b <= a) return v >= b ? 1.f : 0.f;
    const float t = clampf((v - a) / (b - a), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

// Moves towards a target without ever jumping. A bigger pace is quicker.
struct Follow {
    float at = 0, speed = 0, aim = 0;
    void step(float target, float pace, float dt, float most = 1e6f) {  // most: units per second
        const float x = pace * dt, e = 1.f / (1.f + x + 0.48f * x * x + 0.235f * x * x * x);
        const float off = at - target, t = (speed + pace * off) * dt;
        speed = (speed - pace * t) * e;
        const float next = clampf(target + (off + t) * e, at - most * dt, at + most * dt);
        speed = clampf(speed, -most, most);
        // Arrived, unless it is the target that came by: stopping dead there would be felt.
        if ((target - at > 0) == (next > target) && std::fabs(target - aim) < 0.0001f) { at = target; speed = 0; }
        else at = next;
        aim = target;
    }
    void set(float v) { at = aim = v; speed = 0; }
};

// Pictures never come quite evenly, and a movement timed by each one of them trembles. Timed by their average, it does not.
struct Clock {
    float even = 0;
    float step(float measured) {
        if (!(measured > 0.f) || measured > 0.25f) return even;  // the first one, or a stop
        if (even <= 0) return even = clampf(measured, 0.001f, 0.1f);
        return even += (clampf(measured, even * 0.5f, even * 2.f) - even) * (1.f - std::exp(-measured / 0.25f));
    }
};

struct Drive {            // what the game says, once per frame
    bool live = false;    // playing, not paused, no cutscene
    bool vehicle = false, bike = false, first = false;
    bool busy = false;    // looking behind or aiming: the view belongs to the player
    float steer = 0;      // -1 .. 1
    float speed = 0;      // km/h, below zero in reverse
    float turning = 0;    // how fast the vehicle turns, degrees per second, + is left
    float pushing = 0;    // acceleration, m/s2, below zero when braking
    float glance = 0;     // where the player looks with the stick or the mouse, degrees from straight ahead
    bool atWheel = false; // driving a car, not riding in it
    float wheel = 0;      // how far the steering wheel is to the right of the camera, metres; 0 when not known
    float ahead[3] = {};  // where the vehicle points
    bool flying = false;  // a helicopter or a plane
    bool looking = false; // the player has just moved the camera, it is theirs
    float away = 0;       // third person: from the camera to the vehicle, metres; 0 when not known
};

struct Tuning {
    float look = 0;              // the most the camera turns, for this vehicle
    float lookThird = 0;         // ... and how far it swings around the vehicle in third person
    float lookFast = 5, lookBack = 5;   // 1 .. 10
    float lookFrom = 10;         // km/h
    float still = 0;             // dead zone, 0 .. 1
    float smooth = 0;            // 0 .. 10
    float fov = 0;               // for this view
    float fovSpeed = 0, fovSpeedAt = 180;
    float fovBrake = 0;          // degrees taken away when braking hard
    bool fovSpeedThird = true, fovBrakeThird = true, nodThird = false;  // which of these in third person too
    float nod = 0;               // degrees
    float horizon = 0;           // 0 .. 1
    bool centre = false;         // in a car, in front of the steering wheel
    float side = 0;              // ... and this much further to the right, metres
    bool fixed = false;          // in a car, first person: the view turns with the car, not after it
};

struct Shift { float yaw = 0, pitch = 0, fov = 0, horizon = 0, side = 0, reach = 0; };

// In third person the camera turns around a point a little before the vehicle: more of the corner, less of the car.
constexpr float kReach = 0.75f;

inline float paceOf(float setting) { return 1.6f + 1.15f * clampf(setting, 1.f, 10.f); }  // 1: lazy, 10: at once

// How much of the corner there is, -1 .. 1, + is left. The steering says it first; the turning of the vehicle
// itself keeps it up in a long bend, where the steering hardly moves.
inline float cornerOf(const Drive& d) {
    float s = std::fabs(d.steer) < 0.04f ? 0.f : d.steer;
    return clampf(-0.6f * clampf(s, -1.f, 1.f) + 0.6f * clampf(d.turning / 40.f, -1.f, 1.f), -1.f, 1.f);
}

// Small corrections do nothing, and past them the view starts from rest instead of catching up at once.
inline float beyond(float corner, float still) {
    const float x = (std::fabs(corner) - still) / (1.f - still);
    return x <= 0 ? 0.f : std::copysign(x * x * 1.25f / (x + 0.25f), corner);
}

struct Camera {
    Follow yaw, nod, base, faster, braking, level, across, fixed, late;
    float corner = 0, reach = 0, silent = 0, lost = 0;
    bool wasFirst = false;
    Drive held;

    // Now and then the game does not answer for a picture or two. What it said just before still holds then: letting go
    // of the view and taking it again would be a jolt.
    Drive steady(const Drive& now, float dt) {
        if (!now.live) return held.live && (silent += dt) < 0.15f ? held : now;
        Drive d = now;
        silent = 0;
        if (d.away > 0) lost = 0;
        else if (held.away > 0 && d.vehicle && !d.first && !d.flying && (lost += dt) < 0.3f) d.away = held.away;
        return held = d;
    }

    Shift step(const Drive& now, const Tuning& t, float dt) {
        dt = clampf(dt, 0.f, 0.1f);
        const Drive d = steady(now, dt);
        const bool inside = d.live && d.vehicle && d.first;
        const bool outside = d.live && d.vehicle && !d.first && !d.flying && d.away > 0;
        const float forward = d.speed > 0 ? d.speed : 0.f;

        float look = 0, most = 120;  // degrees per second
        if ((inside || outside) && !d.busy) {
            // Averaged over a moment, a quick left-right cancels itself out while a real corner stays.
            corner += (cornerOf(d) - corner) * (t.smooth > 0 ? 1.f - std::exp(-dt / (0.06f * t.smooth)) : 1.f);
            look = (d.first ? t.look : t.lookThird) * beyond(corner, t.still) * smoothstep(t.lookFrom, t.lookFrom + 35.f, forward);
            if (d.first) {
                look *= 1.f - smoothstep(12.f, 35.f, std::fabs(d.glance));  // the player looks elsewhere: let them
                if (std::fabs(d.glance) < 12.f) most = 90.f / (1.f + 0.4f * t.smooth);
            } else {
                // The game's own camera trails behind in a corner: only what is far aside is the player's doing.
                look *= d.looking ? 0.f : 1.f - smoothstep(35.f, 70.f, std::fabs(d.glance));
                most = 90.f / (1.f + 0.4f * t.smooth);
            }
        } else corner = 0;
        const bool out = std::fabs(look) > std::fabs(yaw.at) && look * yaw.at >= 0;
        yaw.step(look, paceOf(out ? t.lookFast : t.lookBack), dt, most);

        // The game's head turns after the car, by a few degrees in a corner. That is taken away, unless the player looks around.
        const bool rides = inside && t.fixed && !d.bike && !d.busy && !d.looking && std::fabs(d.glance) < 25.f;
        fixed.step(rides ? 1.f : 0.f, 7.f, dt);
        if (rides) late.step(d.glance, 20.f, dt);  // evened out a little: an answer that comes a picture late would show

        nod.step((inside || (outside && t.nodThird)) && !d.busy ? t.nod * clampf(d.pushing / 9.f, -1.f, 1.f) : 0.f, 6.f, dt);
        level.step(inside && d.bike && !d.busy ? t.horizon : 0.f, 6.f, dt);

        // Never further than a head can lean: past that, something was measured wrong.
        const float seat = inside && d.atWheel && !d.bike && !d.busy ? clampf((t.centre ? d.wheel : 0.f) + t.side, -0.3f, 0.3f) : 0.f;

        if (d.first != wasFirst) {  // the game cuts from one view to the other: no glide between the two
            wasFirst = d.first;
            base.set(d.live ? t.fov : 0.f);
            across.set(seat);
            yaw.set(0); nod.set(0); level.set(0); fixed.set(0); late.set(0);
            reach = 0;
        }
        if (outside) reach = reach > 0 ? reach + (d.away * kReach - reach) * (1.f - std::exp(-dt / 0.1f)) : d.away * kReach;
        base.step(d.live && !d.busy ? t.fov : 0.f, 7.f, dt);
        const bool drives = d.live && d.vehicle && !d.busy;
        const bool widens = drives && (d.first || t.fovSpeedThird), closes = drives && (d.first || t.fovBrakeThird);
        faster.step(widens ? t.fovSpeed * smoothstep(30.f, t.fovSpeedAt > 40 ? t.fovSpeedAt : 40.f, forward) : 0.f, 2.5f, dt);
        // Thrown forward by the brakes: quickly there, slowly back. Letting go of the throttle is not braking.
        const float hard = closes && forward > 3 ? t.fovBrake * smoothstep(2.5f, 9.f, -d.pushing) : 0.f;
        braking.step(-hard, -hard < braking.at ? 5.f : 2.f, dt);
        across.step(seat, 5.f, dt);

        Shift s;
        s.side = across.at;
        s.reach = d.first ? 0.f : reach;  // the last known counts while the view swings back
        s.yaw = yaw.at - fixed.at * late.at; s.pitch = nod.at; s.fov = base.at + faster.at + braking.at; s.horizon = level.at;
        return s;
    }
};

// ---- the game's own numbers

// The game keeps the height of the view; players know its width on a 16:9 screen.
inline float widthOf(float height) { return 2.f * std::atan(std::tan(height / 2.f / kDeg) * (16.f / 9.f)) * kDeg; }
inline float heightOf(float width) { return 2.f * std::atan(std::tan(width / 2.f / kDeg) * (9.f / 16.f)) * kDeg; }
inline float widerBy(float height, float degrees) {
    if (!(height > 20.f && height < 110.f) || std::fabs(degrees) < 0.01f) return height;  // scopes and zooms stay as they are
    const float w = widthOf(height);
    return heightOf(clampf(w + degrees, 30.f, w > 140.f ? w : 140.f));
}

// Three rows of four: right, forward, up.
inline float dot3(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline bool isBasis(const float* m) {
    const float *r = m, *f = m + 4, *u = m + 8;
    for (int i = 0; i < 3; i++) if (!std::isfinite(r[i]) || !std::isfinite(f[i]) || !std::isfinite(u[i])) return false;
    return std::fabs(dot3(r, r) - 1) < 0.02f && std::fabs(dot3(f, f) - 1) < 0.02f && std::fabs(dot3(u, u) - 1) < 0.02f &&
           std::fabs(dot3(r, f)) < 0.02f && std::fabs(dot3(r, u)) < 0.02f && std::fabs(dot3(f, u)) < 0.02f;
}
inline void spin(float* a, float* b, float degrees) {  // a towards b
    const float c = std::cos(degrees / kDeg), s = std::sin(degrees / kDeg);
    for (int i = 0; i < 3; i++) {
        const float x = a[i], y = b[i];
        a[i] = x * c + y * s;
        b[i] = y * c - x * s;
    }
}
inline void turnBasis(float* m, const Shift& s) {
    float *r = m, *f = m + 4, *u = m + 8;
    if (s.horizon > 0.001f && u[2] > 0.3f) {            // leaning, not upside down
        const float lean = std::atan2(r[2], u[2]) * kDeg;
        spin(r, u, -lean * clampf(s.horizon, 0.f, 1.f));
    }
    if (std::fabs(s.yaw) > 0.001f) spin(r, f, s.yaw);   // forward goes to the left, away from right
    if (std::fabs(s.pitch) > 0.001f) spin(f, u, s.pitch);
}
// To the right of the vehicle, wherever the player looks. Only x, y and z are touched: what follows them says in
// which 32 m square of the map they are counted.
inline void slide(float* place, const float* ahead, const float* basis, float metres) {
    const float *a = ahead, *u = basis + 8;
    const float r[3] = {a[1] * u[2] - a[2] * u[1], a[2] * u[0] - a[0] * u[2], a[0] * u[1] - a[1] * u[0]};
    const float length = std::sqrt(dot3(r, r));
    if (!(length > 0.5f && length < 1.1f) || std::fabs(metres) < 0.0005f) return;
    for (int i = 0; i < 3; i++) place[i] += r[i] / length * metres;
}
// The view has turned from one basis to the other: moves the camera so that what is that far ahead stays where it was.
inline void orbit(float* place, const float* before, const float* after, float metres) {
    if (!(metres > 0.f && metres < 40.f)) return;
    for (int i = 0; i < 3; i++) place[i] += (before[4 + i] - after[4 + i]) * metres;
}

}  // namespace dv
