// DriveView - the languages of the menu.
// Each file in lang/ becomes a switch, so the compiler refuses a missing or a doubled line.
#include "text.h"
#pragma clang diagnostic error "-Wswitch"

namespace dv {

#define T(id, words) case T_##id: return words;
static const wchar_t* en(Text t) { switch (t) {
#include "lang/en.h"
    case T_COUNT: break; } return L""; }
static const wchar_t* fr(Text t) { switch (t) {
#include "lang/fr.h"
    case T_COUNT: break; } return L""; }
#undef T

const wchar_t* const kLanguages[kLanguageCount] = {L"English", L"Français"};
const wchar_t* text(int language, int id) { return language == 1 ? fr((Text)id) : en((Text)id); }
int languageOf(WORD windows) { return PRIMARYLANGID(windows) == LANG_FRENCH ? 1 : 0; }

}  // namespace dv
