// The camera's arithmetic, without the game.
#include "live.h"
#include "pads.h"
#include "view.h"
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace dv;

static int g_bad, g_all;
#define CHECK(what) do { g_all++; if (!(what)) { g_bad++; printf("FAILED line %d: %s\n", __LINE__, #what); } } while (0)

static Shift run(Camera& c, const Drive& d, const Tuning& t, float seconds, float fps = 60) {
    Shift s;
    for (int i = 0; i < seconds * fps; i++) s = c.step(d, t, 1 / fps);
    return s;
}

int main() {
    Tuning t;
    t.look = 12; t.fovSpeed = 8; t.nod = 1;
    Drive car;
    car.live = car.vehicle = car.first = true;

    {   // straight on: nothing moves
        Camera c; Drive d = car; d.speed = 100;
        const Shift s = run(c, d, t, 3);
        CHECK(std::fabs(s.yaw) < 0.01f && std::fabs(s.pitch) < 0.01f && s.fov > 1);
    }
    {   // left is left, right is right, never beyond the setting
        Camera a, b; Drive d = car; d.speed = 80;
        d.steer = -1; d.turning = 30; const float left = run(a, d, t, 2).yaw;
        d.steer = 1; d.turning = -30; const float right = run(b, d, t, 2).yaw;
        CHECK(left > 9 && left <= 12.01f && std::fabs(left + right) < 0.01f);
    }
    {   // parked, or in reverse: nothing
        Camera c; Drive d = car; d.steer = -1;
        CHECK(run(c, d, t, 2).yaw == 0);
        d.speed = -30; d.turning = 40;
        CHECK(run(c, d, t, 2).yaw == 0);
    }
    {   // third person, on foot, aiming, looking behind, paused: never turned
        for (int k = 0; k < 5; k++) {
            Camera c; Drive d = car; d.speed = 80; d.steer = -1; d.turning = 30;
            if (k == 0) d.first = false;
            if (k == 1) d.vehicle = false;
            if (k == 2 || k == 3) d.busy = true;
            if (k == 4) d.live = false;
            CHECK(run(c, d, t, 2).yaw == 0);
        }
    }
    {   // small corrections: nothing, and no jump when they grow into a corner
        Tuning z = t; z.still = 0.15f; z.smooth = 5;
        Camera c; Drive d = car; d.speed = 90;
        float most = 0;
        for (int i = 0; i < 600; i++) { d.steer = (i / 15) % 2 ? 0.12f : -0.12f; d.turning = d.steer * -40; most = std::fmax(most, std::fabs(c.step(d, z, 1 / 60.f).yaw)); }
        CHECK(most == 0);
        CHECK(beyond(0.15f, 0.15f) == 0 && beyond(0.2f, 0.15f) < 0.02f && std::fabs(beyond(-1, 0.15f) + 1) < 0.001f && beyond(0.5f, 0) < beyond(0.6f, 0));
        d.steer = -1; d.turning = 35; CHECK(run(c, d, z, 3).yaw > 11);  // a real corner is still a corner
    }
    {   // quick left-rights: far calmer than without, and never faster than a glide
        float widest[2] = {}, fastest[2] = {};
        for (int k = 0; k < 2; k++) {
            Tuning z = t; z.look = 20; z.lookFast = 7; z.lookBack = 6;
            if (k) { z.still = 0.15f; z.smooth = 5; }
            Camera c; Drive d = car; d.speed = 90;
            float last = 0;
            for (int i = 0; i < 900; i++) {  // half a second to each side
                d.steer = (i / 30) % 2 ? 0.7f : -0.7f; d.turning = d.steer * -30;
                const float y = c.step(d, z, 1 / 60.f).yaw;
                if (i > 120) { widest[k] = std::fmax(widest[k], std::fabs(y)); fastest[k] = std::fmax(fastest[k], std::fabs(y - last) * 60); }
                last = y;
            }
        }
        printf("  left-right: %.1f degrees at %.0f degrees per second, was %.1f at %.0f\n", widest[1], fastest[1], widest[0], fastest[0]);
        CHECK(widest[1] < widest[0] * 0.5f && fastest[1] <= 30.1f && fastest[1] < fastest[0] * 0.5f);
    }
    {   // the player looks to the side: the mod lets go, then comes back
        Camera c; Drive d = car; d.speed = 80; d.steer = -1; d.turning = 30;
        run(c, d, t, 2); d.glance = -60;
        CHECK(std::fabs(run(c, d, t, 2).yaw) < 0.05f);
        d.glance = 0;
        CHECK(run(c, d, t, 2).yaw > 9);
    }
    {   // no jolt, whatever the frame rate, and the same result at 30, 60 and 144
        float ends[3]; int k = 0;
        for (const float fps : {30.f, 60.f, 144.f}) {
            Camera c; Drive d = car; d.speed = 90; d.steer = -1; d.turning = 35;
            float last = 0, most = 0;
            for (int i = 0; i < fps; i++) { const float y = c.step(d, t, 1 / fps).yaw; most = std::fmax(most, std::fabs(y - last) * fps); CHECK(y <= 12.01f); last = y; }
            ends[k++] = last;
            CHECK(most < 90);  // degrees per second
        }
        CHECK(std::fabs(ends[0] - ends[2]) < 0.2f && std::fabs(ends[1] - ends[2]) < 0.1f);
    }
    {   // from one corner into the other: goes through the middle without swinging too far
        Camera c; Drive d = car; d.speed = 90; d.steer = -1; d.turning = 35; run(c, d, t, 2);
        d.steer = 1; d.turning = -35;
        float low = 0;
        for (int i = 0; i < 240; i++) low = std::fmin(low, c.step(d, t, 1 / 60.f).yaw);
        CHECK(low < -9 && low >= -12.01f);
    }
    {   // braking dips, accelerating rises
        Camera a, b; Drive d = car; d.speed = 60;
        d.pushing = -9; CHECK(run(a, d, t, 1).pitch < -0.8f);
        d.pushing = 9; CHECK(run(b, d, t, 1).pitch > 0.8f);
    }
    {   // speed widens the view, in third person only if wanted
        Camera a, b, c; Drive d = car; d.speed = 180;
        CHECK(std::fabs(run(a, d, t, 4).fov - 8) < 0.1f);
        d.first = false; CHECK(std::fabs(run(b, d, t, 4).fov - 8) < 0.1f);
        t.fovSpeedThird = false; CHECK(run(c, d, t, 4).fov < 0.01f); t.fovSpeedThird = true;
    }
    {   // braking hard closes the view in, lifting off does not, and it comes back without a jolt
        Tuning z = t; z.fovSpeed = 0; z.fovBrake = 5;
        Camera a; Drive d = car; d.speed = 90;
        d.pushing = -2; CHECK(run(a, d, z, 2).fov == 0);
        d.pushing = -9; const float in = run(a, d, z, 0.6f).fov, full = run(a, d, z, 2).fov;
        CHECK(in < -3 && full >= -5.01f && full < -4.9f);
        d.pushing = 0; d.speed = 0; float last = full, most = 0;
        for (int i = 0; i < 240; i++) { const float f = a.step(d, z, 1 / 60.f).fov; most = std::fmax(most, std::fabs(f - last) * 60); CHECK(f >= last - 0.001f && f <= 0.001f); last = f; }
        CHECK(last > -0.1f && most < 8);
        for (int k = 0; k < 3; k++) {  // reversing away, aiming, third person when not wanted
            Camera c; Drive e = car; e.speed = 60; e.pushing = -9; Tuning y = z;
            if (k == 0) e.speed = -20;
            if (k == 1) e.busy = true;
            if (k == 2) { e.first = false; y.fovBrakeThird = false; }
            CHECK(run(c, e, y, 1).fov == 0);
        }
    }
    {   // field of view: there and back, limits, scopes untouched
        for (float h = 25; h < 100; h += 5) CHECK(std::fabs(heightOf(widthOf(h)) - h) < 0.001f);
        CHECK(widerBy(50, 0) == 50 && widerBy(15, 20) == 15 && widerBy(43, 10) > 43 && widerBy(43, -5) < 43);
        CHECK(std::fabs(widthOf(widerBy(43, 10)) - widthOf(43) - 10) < 0.01f);
        CHECK(widthOf(widerBy(80, 50)) <= 140.1f);
    }
    {   // the picture's axes stay square, and turn the right way (x right, y forward, z up)
        float m[12] = {1, 0, 0, 7, 0, 1, 0, 8, 0, 0, 1, 9};
        Shift s; s.yaw = 10; turnBasis(m, s);
        CHECK(isBasis(m) && m[4] < -0.17f && m[5] > 0.98f && m[3] == 7 && m[7] == 8 && m[11] == 9);
        float n[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        s = {}; s.pitch = -5; turnBasis(n, s);
        CHECK(isBasis(n) && n[6] < -0.08f);
        float bike[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        spin(bike, bike + 8, 25);  // leaning
        CHECK(std::fabs(bike[2]) > 0.4f);
        s = {}; s.horizon = 1; turnBasis(bike, s);
        CHECK(isBasis(bike) && std::fabs(bike[2]) < 0.001f && bike[10] > 0.999f);
        const float nonsense[12] = {};
        CHECK(!isBasis(nonsense));
    }
    {   // in front of the steering wheel: only for the driver of a car, in first person, and never with a jolt
        Tuning z = t; z.centre = true;
        Camera c; Drive d = car; d.atWheel = true; d.speed = 50; run(c, d, z, 1);
        CHECK(run(c, d, z, 1).side == 0);  // not measured yet
        d.wheel = 0.06f;
        float last = 0, most = 0;
        for (int i = 0; i < 120; i++) { const float s = c.step(d, z, 1 / 60.f).side; most = std::fmax(most, std::fabs(s - last) * 60); CHECK(s >= last && s <= 0.0601f); last = s; }
        CHECK(last > 0.0595f && most < 0.2f);  // metres per second
        z.side = -0.02f; CHECK(std::fabs(run(c, d, z, 2).side - 0.04f) < 0.001f);
        z.centre = false; CHECK(std::fabs(run(c, d, z, 2).side + 0.02f) < 0.001f);
        z.centre = true; z.side = 0.15f; d.wheel = 0.29f; CHECK(run(c, d, z, 3).side <= 0.3001f);
        for (int k = 0; k < 5; k++) {
            Camera e; Drive o = d;
            if (k == 0) o.first = false;
            if (k == 1) o.atWheel = false;  // a passenger
            if (k == 2) o.bike = true;
            if (k == 3) o.busy = true;
            if (k == 4) o.live = false;
            CHECK(run(e, o, z, 2).side == 0);
        }
        Camera f; Drive o = d; o.first = false; run(f, o, z, 1); o.first = true;
        CHECK(std::fabs(f.step(o, z, 1 / 60.f).side) > 0.29f);  // from the other view: there at once
    }
    {   // third person: the camera swings around the car, only if wanted, and lets go for the player
        Tuning z = t; z.lookThird = 10;
        Drive d = car; d.first = false; d.away = 6; d.speed = 80; d.steer = -1; d.turning = 30; d.glance = -20;  // the game's camera trails
        Camera a; const Shift s = run(a, d, z, 2);
        CHECK(s.yaw > 7.5f && s.yaw <= 10.01f && std::fabs(s.reach - 4.5f) < 0.01f && s.pitch == 0);
        Drive e = d; e.steer = 1; e.turning = -30; Camera b; CHECK(std::fabs(run(b, e, z, 2).yaw + s.yaw) < 0.01f);
        for (int k = 0; k < 6; k++) {
            Camera c; Drive o = d; Tuning y = z;
            if (k == 0) y.lookThird = 0;
            if (k == 1) o.away = 0;       // not known how far
            if (k == 2) o.flying = true;
            if (k == 3) o.busy = true;
            if (k == 4) o.looking = true;
            if (k == 5) o.glance = 100;
            CHECK(run(c, o, y, 2).yaw == 0);
        }
        d.looking = true; float last = s.yaw, most = 0;  // the stick is touched in the middle of a corner
        for (int i = 0; i < 90; i++) { const Shift n = a.step(d, z, 1 / 60.f); most = std::fmax(most, std::fabs(n.yaw - last) * 60); CHECK(n.reach > 4.4f); last = n.yaw; }
        CHECK(std::fabs(last) < 0.1f && most <= 90.1f);
        d.looking = false; run(a, d, z, 2); d.first = true;
        CHECK(a.step(d, z, 1 / 60.f).yaw < 3 && a.step(d, z, 1 / 60.f).reach == 0);  // into the other view: starts afresh
    }
    {   // braking in third person: each of the two on its own
        Tuning z = t; z.fovSpeed = 0; z.fovBrake = 5; z.nod = 2;
        Drive d = car; d.first = false; d.away = 6; d.speed = 80; d.pushing = -9; d.steer = d.turning = 0;
        Camera a; Shift s = run(a, d, z, 2); CHECK(std::fabs(s.fov + 5) < 0.1f && s.pitch == 0);          // as before
        z.fovBrakeThird = false; Camera b; s = run(b, d, z, 2); CHECK(s.fov == 0 && s.pitch == 0);
        z.nodThird = true; Camera c; s = run(c, d, z, 2); CHECK(s.fov == 0 && std::fabs(s.pitch + 2) < 0.05f && s.reach > 4);
        z.fovSpeedThird = false; z.fovBrakeThird = true; Camera e; CHECK(std::fabs(run(e, d, z, 2).fov + 5) < 0.1f);  // without the speed
        d.away = 0; Camera f; CHECK(run(f, d, z, 2).pitch == 0);
        d.away = 6; d.busy = true; Camera g; s = run(g, d, z, 2); CHECK(s.pitch == 0 && std::fabs(s.fov) < 0.01f);
        d.busy = false; d.first = true; z.fovBrakeThird = z.nodThird = false; Camera h; s = run(h, d, z, 2);
        CHECK(std::fabs(s.fov + 5) < 0.1f && std::fabs(s.pitch + 2) < 0.05f && s.reach == 0);             // first person does not care
    }
    {   // in and out of corners, both views: no jolt, with pictures that come unevenly and a game that skips an answer
        for (const bool first : {false, true}) for (const float smooth : {0.f, 5.f, 10.f}) for (int k = 0; k < (first ? 3 : 4); k++) {
            Tuning z = t; z.look = z.lookThird = 20; z.still = 0.15f; z.smooth = smooth; z.fixed = first;
            Camera c; Clock clock; Drive d = car; d.first = first; d.away = first ? 0.f : 6.f; d.speed = 90;
            float last = 0, before = 0, most = 0, widest = 0;
            for (int i = 0; i < 720; i++) {
                const float s = i / 60.f, wanted = s < 1 ? 0.f : -0.8f * std::sin((s - 1) * 1.6f);
                d.steer += clampf(wanted - d.steer, -4 / 60.f, 4 / 60.f);
                d.turning += (-d.steer * 38 - d.turning) * 0.08f;
                d.glance = (first ? -0.1f : -0.6f) * d.turning;
                Drive now = d;
                if (k == 2 && i % 50 == 30) now.live = false;
                if (k == 3 && i % 50 == 30) now.away = 0;
                const float seen = k == 1 ? (1 + 0.35f * std::sin(i * 2.4f)) / 60.f : 1 / 60.f;
                const float yaw = c.step(now, z, clock.step(seen)).yaw, speed = (yaw - last) * 60;
                if (i > 60) most = std::fmax(most, std::fabs(speed - before));  // from one picture to the next
                widest = std::fmax(widest, std::fabs(yaw));
                last = yaw; before = speed;
            }
            CHECK(widest > 9 && most < 4);
        }
        Clock c; CHECK(c.step(0) == 0 && c.step(1 / 60.f) == 1 / 60.f && c.step(3) < 0.02f);  // a stop is not a picture
        for (int i = 0; i < 90; i++) c.step(1 / 30.f);
        CHECK(std::fabs(c.even - 1 / 30.f) < 0.0005f);
        Tuning z = t; z.lookThird = 20; Camera p; Drive d = car; d.first = false; d.away = 6; d.speed = 80; d.steer = -1; d.turning = 30;
        run(p, d, z, 2); d.live = false; CHECK(std::fabs(run(p, d, z, 1.5f).yaw) < 0.1f);  // a real pause still lets go
    }
    {   // fixed to the car: what the game's head is late by is taken away, not where the player looks
        Tuning z = t; z.look = 0; z.fixed = true;
        Drive d = car; d.speed = 60; d.turning = 45; d.glance = -6;  // the car turns left, the view is still to the right
        Camera a; CHECK(std::fabs(run(a, d, z, 2).yaw - 6) < 0.05f);
        float last = 6, most = 0;
        d.looking = true; d.glance = -20;
        for (int i = 0; i < 60; i++) { const float y = a.step(d, z, 1 / 60.f).yaw; most = std::fmax(most, y); last = y; }
        CHECK(std::fabs(last) < 0.2f && most < 20);
        for (int k = 0; k < 6; k++) {
            Camera c; Drive o = d; Tuning y = z; o.looking = false; o.glance = -6;
            if (k == 0) y.fixed = false;
            if (k == 1) o.first = false;
            if (k == 2) o.bike = true;
            if (k == 3) o.busy = true;
            if (k == 4) o.vehicle = false;
            if (k == 5) o.glance = 70;  // looking to the side
            CHECK(run(c, o, y, 2).yaw == 0);
        }
    }
    {   // how fast it turns: the same whether the pictures come evenly or not, and when the script runs twice for one
        Rate even, uneven, twice; float worst = 0;
        for (int i = 0; i < 240; i++) {
            const float dt = (1 + 0.5f * std::sin(i * 2.4f)) / 60.f;
            even.step(0.5f, 1 / 60.f, 200); const float a = uneven.step(30 * dt, dt, 200);
            twice.step(0.5f, 1 / 120.f, 200); const float b = twice.step(0, 1 / 120.f, 200);
            if (i > 60) worst = std::fmax(worst, std::fmax(std::fabs(a - 30), std::fabs(b - 30)));
        }
        CHECK(std::fabs(even.step(0.5f, 1 / 60.f, 200) - 30) < 0.1f && worst < 2);
        Rate crash; CHECK(crash.step(170, 1 / 60.f, 200) < 40); crash.forget(); CHECK(crash.step(0, 1 / 60.f, 200) == 0);
        CHECK(std::isfinite(crash.step(NAN, 1 / 60.f, 200)) && std::isfinite(crash.step(1, 0, 200)));
    }
    {   // what it swings around stays where it was in the picture, at the same distance
        float m[12] = {1, 0, 0, 7, 0, 1, 0, 8, 0, 0, 1, 9}, before[12], p[4] = {10, 20, 5, 1234};
        spin(m + 4, m + 8, -12);  // looking down a little
        memcpy(before, m, sizeof(m));
        Shift s; s.yaw = 10; turnBasis(m, s); orbit(p, before, m, 4.5f);
        for (int i = 0; i < 3; i++) CHECK(std::fabs(p[i] + m[4 + i] * 4.5f - ((i == 0 ? 10 : i == 1 ? 20 : 5) + before[4 + i] * 4.5f)) < 0.0001f);
        CHECK(p[0] > 10.7f && p[3] == 1234);  // looking left, from the right
        float q[3] = {1, 2, 3}; orbit(q, before, m, 0); CHECK(q[0] == 1 && q[1] == 2 && q[2] == 3);
    }
    {   // back behind the car: once the stick is let go, after the time chosen, and no more than needed
        const float dt = 1 / 60.f;
        ReturnKeeper k; int asked = 0; float in = 0;
        const auto go = [&](float seconds, bool touched, bool busy, float glance, float speed, float after) {
            asked = 0;
            for (int i = 0; i < seconds * 60; i++) if (const float r = k.step(touched, busy, glance, 0, speed, after, 5, dt)) { asked++; in = r; }
        };
        go(5, false, false, 60, 80, 1); CHECK(!asked);             // never touched: the game's own business
        go(1, true, false, 90, 80, 1); CHECK(!asked && k.looking());
        go(0.9f, false, false, 90, 80, 1); CHECK(!asked);
        go(0.2f, false, false, 90, 80, 1); CHECK(asked == 1 && in > 0.5f && in < 0.8f && !k.looking());
        go(0.5f, false, false, 3, 80, 1); CHECK(!asked && !k.turned);  // it is back
        go(1, true, false, 90, 80, 1); go(10, false, false, 90, 80, 1); CHECK(asked == 3 && !k.turned);  // it does not come: three times, no more
        go(1, true, false, 90, 80, 0); go(10, false, false, 90, 80, 0); CHECK(!asked && k.looking());     // left to the game
        go(0.1f, true, false, 90, 0, 1); go(10, false, false, 90, 0, 1); CHECK(!asked);                   // standing still
        go(0.1f, false, false, 90, 30, 1); CHECK(asked == 1);                                             // driving off
        go(0.3f, true, false, 90, 30, 1); go(3, false, true, 90, 30, 1); CHECK(!asked);                   // aiming
        go(0.9f, false, false, 90, 30, 1); CHECK(!asked); go(0.2f, false, false, 90, 30, 1); CHECK(asked == 1);
        ReturnKeeper slow, fast; float a = 0, b = 0;
        slow.step(true, false, 90, 0, 80, 0.5f, 1, dt); fast.step(true, false, 90, 0, 80, 0.5f, 10, dt);
        for (int i = 0; i < 40; i++) { a = std::fmax(a, slow.step(false, false, 90, 0, 80, 0.5f, 1, dt)); b = std::fmax(b, fast.step(false, false, 90, 0, 80, 0.5f, 10, dt)); }
        CHECK(a > 1.2f && a <= 2.5f && b >= 0.25f && b < 0.5f);
    }
    {   // ... and never over to the other side. As the game does it: its camera trails in a bend by itself, comes back after
        // it, and adds the return it is asked for to that. From the stick barely touched to turned right round.
        for (const float moved : {5.f, -20.f, 60.f, 170.f}) for (int pace = 1; pace <= 10; pace += 3) for (const float bendFor : {0.f, 0.8f, 2.5f, 7.f}) {
            const float dt = 1 / 60.f;
            ReturnKeeper k;
            float trail = bendFor > 0 ? 24.f : 0.f, from = 0, over = 1, took = 1, player = moved, other = 0;
            int asked = 0;
            for (int i = 0; i < 1200; i++) {
                const float s = i * dt, turning = s < bendFor ? -26.f : 0.f;
                trail += ((s < bendFor ? 24.f : 0.f) - trail) * (1 - std::exp(-dt / 0.4f));
                over = std::fmin(1.f, over + dt / took);
                const float glance = trail + player + from * smoothstep(0, 1, over);
                if (const float r = k.step(i < 6, false, glance, turning, 70, 0.5f, (float)pace, dt)) {
                    asked++; took = r; player += from * smoothstep(0, 1, over); from = -glance; over = 0;
                }
                if (s > 0.2f) other = std::fmax(other, moved > 0 ? -glance : glance - 24);
            }
            CHECK(!k.turned && std::fabs(k.glance) < 10);                      // it does end up behind the car
            if (bendFor < 3) CHECK(other < 9 && asked <= 1);
            else CHECK(other < 25 && asked <= 2);                              // brought back in the bend, then once more after it
        }
    }
    {   // the right stick, not the left one, not a worn one
        uint8_t ds5[64] = {1, 128, 128, 128, 128}, bt[78] = {0x31, 0, 128, 128, 128, 128};
        CHECK(!isLooking(PAD_DUALSENSE, ds5, 64) && !isLooking(PAD_DUALSENSE, bt, 78) && !isLooking(PAD_NONE, ds5, 64));
        ds5[1] = 0; ds5[3] = 140; CHECK(!isLooking(PAD_DUALSENSE, ds5, 64));
        ds5[3] = 190; bt[5] = 40; CHECK(isLooking(PAD_DUALSENSE, ds5, 64) && isLooking(PAD_DUALSENSE, bt, 78));
        CHECK(!isLooking(3000, -3000) && isLooking(-32768, -32768) && isLooking(0, 12000));
    }
    {   // to the right of the car, whichever way it points and wherever the player looks
        const float level[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        float p[4] = {31.98f, 7, 3, 1234}; const float north[3] = {0, 1, 0};
        slide(p, north, level, 0.06f);
        CHECK(std::fabs(p[0] - 32.04f) < 0.0001f && p[1] == 7 && p[2] == 3 && p[3] == 1234);
        float q[3] = {0, 0, 0}; const float west[3] = {-1, 0, 0};
        slide(q, west, level, 0.1f);
        CHECK(std::fabs(q[1] - 0.1f) < 0.0001f && std::fabs(q[0]) < 0.0001f);
        float looking[12]; memcpy(looking, level, sizeof(looking)); spin(looking, looking + 4, 70);  // to the side
        float s[3] = {0, 0, 0}; slide(s, north, looking, 0.1f);
        CHECK(std::fabs(s[0] - 0.1f) < 0.0001f && std::fabs(s[1]) < 0.0001f);
        float n[3] = {1, 2, 3}; const float nothing[3] = {};
        slide(n, nothing, level, 0.1f); CHECK(n[0] == 1 && n[1] == 2 && n[2] == 3);
    }
    {   // the steering wheel's place: an average, without what cannot be
        WheelGauge g;
        for (int i = 0; i < 3; i++) g.step(0.06f, 0.5f, 0.05f);
        CHECK(!g.known());
        for (int i = 0; i < 100; i++) g.step(0.06f + (i % 2 ? 0.01f : -0.01f), 0.5f, 0.05f);
        CHECK(g.known() && std::fabs(g.at - 0.06f) < 0.002f);
        g.step(2.f, 0.5f, 0.05f); g.step(0.06f, -1.f, 0.05f); g.step(NAN, 0.5f, 0.05f);
        CHECK(std::fabs(g.at - 0.06f) < 0.002f);
        g.forget(); CHECK(!g.known() && g.at == 0);
    }
    {   // steering counted the other way round is noticed, normal steering is not touched
        SteeringSign a, b;
        for (int i = 0; i < 200; i++) { a.learn(0.6f, -20, 50, 1 / 60.f); b.learn(0.6f, 20, 50, 1 / 60.f); }
        CHECK(a.sign == 1 && b.sign == -1);
        SteeringSign drift;  // a short slide against the steering is not a proof
        for (int i = 0; i < 60; i++) drift.learn(0.6f, 20, 50, 1 / 60.f);
        CHECK(drift.sign == 1);
    }
    {   // the view: asked for, handed back, F7 respected
        ViewKeeper v; int32_t now = 0, wanted = -1; uint32_t t0 = 1000;
        v.step(false, now, wanted, t0); CHECK(wanted == -1 && !v.busy());
        v.step(true, now, wanted, t0); CHECK(wanted == 2);
        now = 2; v.step(true, now, wanted, t0 += 100); CHECK(wanted == 2);
        v.step(false, now, wanted, t0 += 100); CHECK(wanted == 0 && v.busy());
        now = 0; v.step(false, now, wanted, t0 += 100); CHECK(wanted == -1 && !v.busy());
        // F7 holds first person: the request is still handed back, and the view left alone
        v.step(true, now, wanted, t0); now = 2; v.step(false, now, wanted, t0 += 100); CHECK(wanted == 0);
        v.step(false, now, wanted, t0 += 2100); CHECK(wanted == -1 && !v.busy() && now == 2);
        // back in the car before it was over
        v.step(true, now, wanted, t0); v.step(false, now, wanted, t0 += 10); v.step(true, now, wanted, t0 += 10);
        CHECK(wanted == 2); v.step(false, now, wanted, t0 += 10); now = 0; v.step(false, now, wanted, t0 += 10); CHECK(wanted == -1);
    }
    {   // what the script has just said counts at once, at any moment of the clock
        Live live; Drive d = car; int lost = 0;
        CHECK(!live.read().live);  // nothing said yet
        for (const DWORD t0 = GetTickCount(); GetTickCount() - t0 < 300;) { live.write(d); if (!live.read().live) lost++; }
        CHECK(lost == 0);
        Sleep(600); CHECK(!live.read().live);  // the script has stopped
    }
    printf("camera: %d checks, %d failed\n", g_all, g_bad);
    return g_bad != 0;
}
