// DriveView - small decisions about the view and the steering, without the game: tests/ checks them.
#pragma once
#include "camera.h"
#include <cstdint>

namespace dv {

// In the game's view object: the view now, and the one a script asks for. -1: none, 0: third person, 2: first.
constexpr int kViewNow = 0x98, kViewWanted = 0xA8;
constexpr int32_t kThird = 0, kFirst = 2;

// Asks for first person as long as wanted, then hands back what was there before.
struct ViewKeeper {
    bool asking = false, leaving = false;
    int32_t before = -1;
    uint32_t leaveBy = 0;

    bool busy() const { return asking || leaving; }
    void step(bool first, const int32_t& now, int32_t& wanted, uint32_t ms) {
        if (first) {
            if (!asking && !leaving) before = wanted == kFirst ? -1 : wanted;
            asking = true; leaving = false;
            if (wanted != kFirst) wanted = kFirst;
            return;
        }
        if (asking) {
            asking = false;
            if (wanted != kFirst) return;      // somebody else has asked for another view since: leave it
            wanted = kThird;
            leaving = before != kThird;
            leaveBy = ms + 2000;
        }
        // Third person is asked for until it is there, or until F7 has clearly decided otherwise.
        if (leaving && (now != kFirst || (int32_t)(ms - leaveBy) >= 0)) {
            leaving = false;
            if (wanted == kThird) wanted = before;
        }
    }
};

// Which way the game counts the steering, checked against the way the vehicle really turns.
struct SteeringSign {
    float sign = 1, sum = 0;
    float learn(float steer, float turning, float speed, float dt) {
        if (speed > 20.f && speed < 90.f && std::fabs(steer) > 0.25f && std::fabs(turning) > 6.f) {
            // steering + is right, turning + is left: they should disagree
            sum = clampf(sum + (steer * turning < 0 ? dt : -dt), -2.f, 2.f);
            if (sum <= -1.5f && sign > 0) sign = -1;
            if (sum >= 1.5f && sign < 0) sign = 1;
        }
        return sign;
    }
};

// Where the steering wheel is from the camera, which is not the same in every car. The driver's head moves a little
// all the time: an average over two seconds is kept, one car at a time.
struct WheelGauge {
    float at = 0, seen = 0;
    void forget() { at = seen = 0; }
    bool known() const { return seen >= 0.2f; }
    // right and ahead: from the camera to the wheel, metres
    static bool likely(float right, float ahead) { return std::fabs(right) < 0.3f && ahead > 0.05f && ahead < 1.3f; }
    void step(float right, float ahead, float dt) {
        if (!likely(right, ahead) || dt <= 0) return;
        seen = seen + dt < 2.f ? seen + dt : 2.f;
        at += (right - at) * clampf(dt / seen, 0.f, 1.f);
    }
};

// Third person: the player has moved the camera with the stick or the mouse. Some time after they let go, the game is
// asked to bring it back behind the vehicle, by its own means.
struct ReturnKeeper {
    bool turned = false;
    float quiet = 0;  // seconds since the last touch, or less while a return is under way
    int asked = 0;
    float glance = 0;

    bool looking() const { return turned && (quiet < 0.6f || std::fabs(glance) > 25.f) && !asked; }
    // after: seconds, 0 leaves it to the game. pace: 1 .. 10. The answer: 0, or in how many seconds it has to be back.
    float step(bool touched, bool busy, float aside, float speed, float after, float pace, float dt) {
        glance = aside;
        if (touched) { turned = true; quiet = 0; asked = 0; return 0; }
        if (busy) { quiet = 0; return 0; }
        quiet += dt;
        if (!turned || quiet < 0.25f) return 0;
        if (std::fabs(glance) < 8.f) { turned = false; return 0; }
        if (after <= 0 || speed < 10.f || quiet < after) return 0;  // standing still, they may look at their car
        if (asked == 3) { turned = false; return 0; }               // this game does not do it: leave it alone
        asked++;
        const float seconds = clampf(std::fabs(glance) / (40.f + 20.f * clampf(pace, 1.f, 10.f)), 0.25f, 2.5f);
        quiet = after - seconds - 0.3f;
        return seconds;
    }
};

}  // namespace dv
