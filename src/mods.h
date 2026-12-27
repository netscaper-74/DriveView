// DriveView - LoronsoDev's mods, switched from the menu.
//
// Each of them (MIT, https://github.com/LoronsoDev) has a settings file with an Enabled line, and reads it again
// within two seconds. So this mod only writes that line: nothing of theirs is changed or replaced.
#pragma once
#include "state.h"
#include <cstdio>
#include <cwchar>
#include <string>
#include <vector>

namespace dv {

enum ModState { MOD_ABSENT, MOD_NO_SWITCH, MOD_OFF, MOD_ON };
struct KnownMod { const wchar_t* name; int label, help; };

inline std::wstring modIni(const std::wstring& plugins, const wchar_t* name) {
    return plugins + name + L"\\" + name + L".ini";
}

// An older version without the Enabled line would ignore it: the line is in the settings file the mod carries.
inline bool modHasSwitch(const std::wstring& file) {
    const HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    const DWORD size = GetFileSize(h, nullptr);
    std::vector<char> b(size < 8u << 20 ? size : 0);
    DWORD got = 0;
    const bool ok = !b.empty() && ReadFile(h, b.data(), size, &got, nullptr) && got == size;
    CloseHandle(h);
    if (!ok) return false;
    static const char line[] = "\nEnabled=";
    const size_t n = sizeof(line) - 1;
    for (size_t i = 0; i + n <= b.size(); i++) if (b[i] == '\n' && !memcmp(&b[i], line, n)) return true;
    return false;
}

inline ModState modState(const std::wstring& plugins, const wchar_t* name) {
    const std::wstring file = plugins + name + L".asi";
    if (GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES) return MOD_ABSENT;
    if (!modHasSwitch(file)) return MOD_NO_SWITCH;
    wchar_t v[16];
    GetPrivateProfileStringW(name, L"Enabled", L"1", v, 16, modIni(plugins, name).c_str());
    return wcstod(v, nullptr) >= 0.5 ? MOD_ON : MOD_OFF;
}
inline bool switchMod(const std::wstring& plugins, const wchar_t* name, bool on) {
    CreateDirectoryW((plugins + name).c_str(), nullptr);
    return WritePrivateProfileStringW(name, L"Enabled", on ? L"1" : L"0", modIni(plugins, name).c_str());
}

}  // namespace dv
