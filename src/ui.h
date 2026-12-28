// DriveView - drawing of the menu (GDI+). Deliberately plain, like ForceInput's: a list, a highlighted line, values
// on the right.
#pragma once
#include "state.h"
#include "text.h"
#include <string>
#include <vector>

namespace dv {

struct MenuRow {
    std::wstring label, value;
    bool sub = false;     // opens another page
    bool gap = false;     // a line above it
    bool dim = false;     // cannot be changed
    bool arrows = false;  // left and right change it
};
struct MenuView {
    std::wstring title, right, help, hint;
    std::vector<MenuRow> rows;
    int row = 0;
};

HBITMAP drawMenu(const MenuView& v, float scale, SIZE& size);  // the caller frees it with DeleteObject
std::wstring keyName(int vk);
extern int g_textsCut;  // texts that did not fit since the start, for tests/

// menu.cpp, for tests/: any page, without a game.
enum Page { P_MAIN, P_CORNERS, P_FOV, P_VIEW, P_THIRD, P_CENTRE, P_MODS, P_OPTIONS, P_COUNT };
enum Action { A_UP = 1, A_DOWN = 2, A_LEFT = 4, A_RIGHT = 8, A_OK = 16, A_BACK = 32 };
HBITMAP previewPage(int page, int row, float scale, SIZE& size);
int previewRows(int page);
void previewAct(int page, int row, int action);

}  // namespace dv
