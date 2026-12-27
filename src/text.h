// DriveView - everything the menu says. One file per language in lang/, with the same lines in each.
#pragma once
#include <windows.h>

namespace dv {

enum Text {
#define T(id, words) T_##id,
#include "lang/en.h"
#undef T
    T_COUNT
};

constexpr int kLanguageCount = 2;
extern const wchar_t* const kLanguages[kLanguageCount];  // as its speakers write it
const wchar_t* text(int language, int id);
int languageOf(WORD windows);  // English if there is none closer
int language();                // the one in use (menu.cpp)

}  // namespace dv
