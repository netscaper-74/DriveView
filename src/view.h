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

// How fast something changes, per second, over the last tenth of a second. What changed is added up, and so is the time it
// took: pictures that come unevenly, or a script that runs twice for one of them, do not show.
struct Rate {
    float sum = 0, time = 0.09f;
    void forget() { sum = 0; time = 0.09f; }
    float step(float change, float dt, float most) {  // most: per second, more than that is not believed
        if (!(dt > 0.f) || !std::isfinite(change)) return sum / time;
        const float keep = std::exp(-dt / 0.09f);
        sum = sum * keep + clampf(change, -most * dt, most * dt);
        time = time * keep + dt;
        return sum / time;
    }
};

// Third person: the player has moved the camera with the stick or the mouse. Some time after they let go, the game is
// asked to bring it back behind the vehicle, by its own means.
//
// The game adds that movement to what its camera does by itself: in a bend it trails to one side, and comes back after it.
// Asked for at that moment, the two add up, and the camera swings over to the other side. So the end of the bend is waited for.
struct ReturnKeeper {
    bool turned = false;
    bool theirs = false;  // the same, until the view has been ahead again, be it for a moment
    float quiet = 0;  // seconds since the last touch, or less while a return is under way
    int asked = 0;
    float glance = 0;
    float straight = 0, closing = 0;  // seconds without a bend; how fast it comes back by itself, degrees per second

    bool looking() const { return theirs && (quiet < 0.6f || std::fabs(glance) > 25.f) && !asked; }
    // after: seconds, 0 leaves it to the game. pace: 1 .. 10. The answer: 0, or in how many seconds it has to be back.
    float step(bool touched, bool busy, float aside, float turning, float speed, float after, float pace, float dt) {
        if (dt > 0) closing += (clampf((std::fabs(glance) - std::fabs(aside)) / dt, -200.f, 200.f) - closing) * (1.f - std::exp(-dt / 0.1f));
        straight = std::fabs(turning) < 8.f ? straight + dt : 0.f;
        glance = aside;
        if (touched) { turned = theirs = true; quiet = 0; asked = 0; return 0; }
        if (busy) { quiet = 0; return 0; }
        quiet += dt;
        if (!turned || quiet < 0.25f) return 0;
        const float far_ = std::fabs(glance);
        if (far_ < 8.f) theirs = false;
        const bool still = straight >= 0.3f && std::fabs(closing) < 12.f;  // no bend, and it does not move by itself any more
        if (far_ < (asked ? 15.f : 8.f) && still) { turned = theirs = false; return 0; }  // near enough
        if (after <= 0 || speed < 10.f || quiet < after || far_ < 8.f) return 0;  // standing still, they may look at their car
        // Otherwise wait. Not for ever if it is far to the side, a roundabout can be long.
        if (!still && (far_ < 40.f || quiet < after + 3.f)) return 0;
        if (asked == 3) { turned = theirs = false; return 0; }      // this game does not do it: leave it alone
        asked++;
        pace = clampf(pace, 1.f, 10.f);
        const float seconds = clampf(far_ / (40.f + 20.f * pace), 0.9f - 0.06f * pace, 2.5f);
        quiet = after - seconds - 0.3f;
        return seconds;
    }
};

}  // namespace dv
