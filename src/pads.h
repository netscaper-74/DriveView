// DriveView - PlayStation HID input reports: read the buttons, put the report at rest. From ForceInput.
// Pure functions on a buffer, so tests/ can check them without a controller.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include "state.h"
#include <xinput.h>

namespace dv {

enum PadKind { PAD_NONE = 0, PAD_DUALSENSE, PAD_DUALSHOCK4 };

inline PadKind padKindFromIds(uint16_t vid, uint16_t pid) {
    if (vid != 0x054C) return PAD_NONE;
    switch (pid) {
        case 0x0CE6: case 0x0DF2: return PAD_DUALSENSE;                 // DualSense, Edge
        case 0x05C4: case 0x09CC: case 0x0BA0: return PAD_DUALSHOCK4;   // DS4 v1, v2, USB adapter
        default: return PAD_NONE;
    }
}

inline uint32_t crc32(uint32_t crc, const uint8_t* p, size_t n) {
    crc = ~crc;
    while (n--) {
        crc ^= *p++;
        for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
    }
    return ~crc;
}

// Bluetooth reports end with a CRC over the 0xA1 HID header and the report.
inline void sealBluetooth(uint8_t* r, size_t size) {
    const uint8_t header = 0xA1;
    uint32_t c = crc32(crc32(0, &header, 1), r, size - 4);
    memcpy(r + size - 4, &c, 4);
}

struct ReportLayout {
    int base = -1;      // left stick X
    bool shortForm = false;   // 10-byte Bluetooth report: same order as a DualShock 4
    bool bluetooth = false;
};

inline ReportLayout layoutOf(PadKind kind, const uint8_t* r, size_t len) {
    ReportLayout l;
    if (kind == PAD_DUALSENSE) {
        if (r[0] == 0x31 && len >= 78) { l.base = 2; l.bluetooth = true; }
        else if (r[0] == 0x01 && len >= 64) l.base = 1;
        else if (r[0] == 0x01 && len >= 10) { l.base = 1; l.shortForm = true; }
    } else if (kind == PAD_DUALSHOCK4) {
        if (r[0] == 0x11 && len >= 78) { l.base = 3; l.bluetooth = true; }
        else if (r[0] == 0x01 && len >= 10) { l.base = 1; l.shortForm = len < 64; }
    }
    return l;
}

inline uint32_t readButtons(PadKind kind, const uint8_t* r, size_t len) {
    const ReportLayout l = layoutOf(kind, r, len);
    if (l.base < 0) return 0;
    const uint8_t* p = r + l.base;
    const bool ds5 = kind == PAD_DUALSENSE && !l.shortForm;
    const uint8_t* b = p + (ds5 ? 7 : 4);
    uint32_t out = 0;
    const int hat = b[0] & 0x0F;  // 0 up, clockwise, 8 at rest
    if (hat == 7 || hat == 0 || hat == 1) out |= PB_UP;
    if (hat >= 1 && hat <= 3) out |= PB_RIGHT;
    if (hat >= 3 && hat <= 5) out |= PB_DOWN;
    if (hat >= 5 && hat <= 7) out |= PB_LEFT;
    if (p[0] < 48) out |= PB_LEFT;
    if (p[0] > 208) out |= PB_RIGHT;
    if (p[1] < 48) out |= PB_UP;
    if (p[1] > 208) out |= PB_DOWN;
    if (b[0] & 0x20) out |= PB_ACCEPT;  // cross
    if (b[0] & 0x40) out |= PB_BACK;    // circle
    if (hat == 7 || hat == 0 || hat == 1) out |= PB_DPAD_UP;
    if (b[1] & 0x01) out |= PB_L1;
    if (b[1] & 0x02) out |= PB_R1;
    return out;
}

// The right stick is held to a side: the player turns the camera. A worn stick at rest does not count.
inline bool isLooking(PadKind kind, const uint8_t* r, size_t len) {
    const ReportLayout l = layoutOf(kind, r, len);
    if (l.base < 0) return false;
    const int x = r[l.base + 2] - 128, y = r[l.base + 3] - 128;
    return x * x + y * y > 32 * 32;
}
inline bool isLooking(int x, int y) { return (int64_t)x * x + (int64_t)y * y > 8200ll * 8200; }  // -32768 .. 32767

// Sticks centred, triggers and buttons released, no finger on the touchpad. The rest (battery,
// motion, counters) stays, so the host still sees a healthy, connected controller.
inline bool putAtRest(PadKind kind, uint8_t* r, size_t len) {
    const ReportLayout l = layoutOf(kind, r, len);
    if (l.base < 0) return false;
    uint8_t* p = r + l.base;
    memset(p, 0x80, 4);
    if (kind == PAD_DUALSENSE && !l.shortForm) {
        p[4] = p[5] = 0;
        p[7] = 0x08; p[8] = 0; p[9] = 0; p[10] = 0;
        p[32] |= 0x80; p[36] |= 0x80;
    } else {
        p[4] = 0x08; p[5] = 0; p[6] &= 0xFC;
        p[7] = p[8] = 0;
        if (!l.shortForm && kind == PAD_DUALSHOCK4) { p[34] |= 0x80; p[38] |= 0x80; }
    }
    if (l.bluetooth) sealBluetooth(r, 78);
    return true;
}

// Xbox controllers, and everything else that speaks XInput.
inline uint32_t readButtons(const XINPUT_GAMEPAD& g) {
    uint32_t b = 0;
    if ((g.wButtons & XINPUT_GAMEPAD_DPAD_UP) || g.sThumbLY > 20000) b |= PB_UP;
    if ((g.wButtons & XINPUT_GAMEPAD_DPAD_DOWN) || g.sThumbLY < -20000) b |= PB_DOWN;
    if ((g.wButtons & XINPUT_GAMEPAD_DPAD_LEFT) || g.sThumbLX < -20000) b |= PB_LEFT;
    if ((g.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) || g.sThumbLX > 20000) b |= PB_RIGHT;
    if (g.wButtons & XINPUT_GAMEPAD_A) b |= PB_ACCEPT;
    if (g.wButtons & XINPUT_GAMEPAD_B) b |= PB_BACK;
    if (g.wButtons & XINPUT_GAMEPAD_DPAD_UP) b |= PB_DPAD_UP;
    if (g.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) b |= PB_L1;
    if (g.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) b |= PB_R1;
    return b;
}

}  // namespace dv
