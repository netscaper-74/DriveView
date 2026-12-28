// DriveView - what the script reads from the game, handed to the camera, which runs on another thread.
#pragma once
#include "camera.h"
#include "state.h"

namespace dv {

struct Live {
    void write(const Drive& d) {
        flags = (d.live ? 1 : 0) | (d.vehicle ? 2 : 0) | (d.bike ? 4 : 0) | (d.first ? 8 : 0) | (d.busy ? 16 : 0) | (d.atWheel ? 32 : 0) | (d.flying ? 64 : 0) | (d.looking ? 128 : 0);
        steer = d.steer; speed = d.speed; turning = d.turning; pushing = d.pushing; glance = d.glance; wheel = d.wheel; away = d.away;
        for (int i = 0; i < 3; i++) ahead[i] = d.ahead[i];
        at = GetTickCount();
    }
    Drive read() const {
        Drive d;
        const int f = flags;
        d.vehicle = f & 2; d.bike = f & 4; d.first = f & 8; d.busy = f & 16; d.atWheel = f & 32; d.flying = f & 64; d.looking = f & 128;
        // Paused, loading or unloaded: the script does not run, so what it last said no longer counts.
        // Signed: the script may write between the two, and then it is newer than now.
        d.live = (f & 1) && (LONG)(GetTickCount() - at) < 400;
        d.steer = steer; d.speed = speed; d.turning = turning; d.pushing = pushing; d.glance = glance; d.wheel = wheel; d.away = away;
        for (int i = 0; i < 3; i++) d.ahead[i] = ahead[i];
        return d;
    }
    std::atomic<float> shownYaw{0}, shownSide{0}, gameFov{0}, shownFov{0};  // for the log

private:
    std::atomic<int> flags{0};
    std::atomic<float> steer{0}, speed{0}, turning{0}, pushing{0}, glance{0}, wheel{0}, away{0}, ahead[3] = {};
    std::atomic<DWORD> at{0};
};
extern Live g_live;

}  // namespace dv
