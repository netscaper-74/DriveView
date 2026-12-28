// Stands in for SDL3.dll in test_loaders: a controller whose right stick the test program holds.
#include <windows.h>
#define FAKE extern "C" __declspec(dllexport)
static SHORT g_stick;
FAKE void fakeStick(SHORT v) { g_stick = v; }
FAKE SHORT SDL_GetGamepadAxis(void*, int axis) { return axis == 2 ? g_stick : 0; }
FAKE bool SDL_GetGamepadButton(void*, int button) { return button > 100; }
FAKE SHORT SDL_GetJoystickAxis(void*, int axis) { return axis > 100; }
FAKE bool SDL_GetJoystickButton(void*, int button) { return button > 200; }