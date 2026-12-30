// Every page of the menu in both languages, without a game: nothing cut, values and the switches of LoronsoDev's mods work.
//   test_menu <folder>   also leaves pictures of the pages there
#include "mods.h"
#include "ui.h"
#include <objidl.h>
#include <algorithm>
#include <initializer_list>
using std::max;
using std::min;
#include <gdiplus.h>
using namespace dv;

static int g_bad, g_all;
#define CHECK(what) do { g_all++; if (!(what)) { g_bad++; printf("FAILED line %d: %s\n", __LINE__, #what); } } while (0)

static void save(HBITMAP b, const std::wstring& file) {
    static const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
    Gdiplus::Bitmap image(b, nullptr);
    image.Save(file.c_str(), &png, nullptr);
}
static void put(const std::wstring& file, const char* words) {
    if (FILE* f = _wfopen(file.c_str(), L"wb")) { fwrite(words, 1, strlen(words), f); fclose(f); }
}

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) return 2;
    const std::wstring dir = std::wstring(argv[1]) + L"\\";
    Gdiplus::GdiplusStartupInput in;
    ULONG_PTR token;
    Gdiplus::GdiplusStartup(&token, &in, nullptr);
    wcscpy(g_plugins, dir.c_str());
    wcscpy(g_ini, (dir + L"DriveView.ini").c_str());
    loadSettings();
    CHECK(g_settings.lookCar == 12 && g_settings.menuKey == VK_F6 && g_settings.viewFoot == VIEW_GAME && g_settings.viewCar == VIEW_GAME);

    // Off for somebody new, still on for whoever had 0.1.0, which had no switch.
    CHECK(!g_settings.enabled);
    WritePrivateProfileStringW(L"DriveView", L"LookCar", L"12", g_ini);
    loadSettings();
    CHECK(g_settings.enabled == 1);
    previewAct(P_MAIN, 0, A_OK);
    CHECK(!g_settings.enabled);
    loadSettings();
    CHECK(!g_settings.enabled);  // switched off by hand: it stays off
    previewAct(P_MAIN, 0, A_RIGHT);
    CHECK(g_settings.enabled == 1);

    // one mod with the switch, one too old for it, two absent
    put(dir + L"AutoIndicators.asi", "xx\r\nEnabled=1\r\nxx");
    put(dir + L"RadioVolume.asi", "xx\r\nPadUp=Y\r\nxx");
    CHECK(modState(g_plugins, L"AutoIndicators") == MOD_ON && modState(g_plugins, L"RadioVolume") == MOD_NO_SWITCH && modState(g_plugins, L"ImmersiveLights") == MOD_ABSENT);
    CreateDirectoryW((dir + L"AutoIndicators").c_str(), nullptr);
    put(dir + L"AutoIndicators\\AutoIndicators.ini", "; notes\r\n[AutoIndicators]\r\nEnabled=1\r\nTurnDeg=20\r\n");
    previewAct(P_MODS, 0, A_RIGHT);
    CHECK(modState(g_plugins, L"AutoIndicators") == MOD_OFF);
    CHECK(GetPrivateProfileIntW(L"AutoIndicators", L"TurnDeg", 0, modIni(g_plugins, L"AutoIndicators").c_str()) == 20);  // the rest of their file is kept
    previewAct(P_MODS, 0, A_OK);
    CHECK(modState(g_plugins, L"AutoIndicators") == MOD_ON);
    previewAct(P_MODS, 1, A_OK); previewAct(P_MODS, 2, A_OK);  // absent and too old: nothing is written
    CHECK(GetFileAttributesW(modIni(g_plugins, L"ImmersiveLights").c_str()) == INVALID_FILE_ATTRIBUTES);
    CHECK(GetFileAttributesW(modIni(g_plugins, L"RadioVolume").c_str()) == INVALID_FILE_ATTRIBUTES);

    // styles, limits, saving
    previewAct(P_MAIN, 1, A_RIGHT);
    CHECK(g_settings.lookCar == 20 && g_settings.fovSpeed == 14);
    previewAct(P_MAIN, 1, A_RIGHT);
    CHECK(g_settings.lookCar == 20);
    for (int i = 0; i < 3; i++) previewAct(P_MAIN, 1, A_LEFT);
    CHECK(g_settings.lookCar == 0 && g_settings.lookBike == 0 && g_settings.fovSpeed == 0 && g_settings.nod == 0);
    previewAct(P_CORNERS, 0, A_LEFT);
    CHECK(g_settings.lookCar == 0);
    previewAct(P_VIEW, 1, A_RIGHT);
    CHECK(g_settings.viewCar == VIEW_FIRST && g_settings.viewFoot == VIEW_GAME);
    g_settings.viewCar = 0;
    loadSettings();
    CHECK(g_settings.viewCar == VIEW_FIRST);  // it was saved at once

    // third person: the game's own until somebody asks, and "Off" means off there too
    CHECK(g_settings.lookThird == 0 && g_settings.backAfter == 0 && g_settings.backPace == 5);
    CHECK(g_settings.brakeThird == 1 && g_settings.nodThird == 0);
    for (int i = 0; i < 40; i++) previewAct(P_THIRD, 0, A_RIGHT);
    CHECK(g_settings.lookThird == 25);
    previewAct(P_THIRD, 1, A_RIGHT); previewAct(P_THIRD, 1, A_RIGHT); previewAct(P_THIRD, 2, A_RIGHT);
    previewAct(P_THIRD, 3, A_RIGHT); previewAct(P_THIRD, 4, A_RIGHT);
    CHECK(g_settings.brakeThird == 0 && g_settings.nodThird == 1);
    g_settings.brakeThird = 1; g_settings.nodThird = 0;
    loadSettings();
    CHECK(g_settings.brakeThird == 0 && g_settings.nodThird == 1);
    // a file from 0.1.3 has one line for speed and braking
    WritePrivateProfileStringW(L"DriveView", L"FovBrakeThird", nullptr, g_ini);
    WritePrivateProfileStringW(L"DriveView", L"FovSpeedThird", L"0", g_ini);
    loadSettings(); CHECK(g_settings.brakeThird == 0);
    WritePrivateProfileStringW(L"DriveView", L"FovSpeedThird", L"1", g_ini);
    loadSettings(); CHECK(g_settings.brakeThird == 1);
    g_settings.nodThird = 0; saveSettings();
    g_settings.backAfter = g_settings.backPace = 0;
    loadSettings();
    CHECK(g_settings.lookThird == 25 && g_settings.backAfter == 2 && g_settings.backPace == 6);
    for (int i = 0; i < 4; i++) previewAct(P_MAIN, 1, A_LEFT);
    CHECK(g_settings.lookThird == 0 && g_settings.lookCar == 0);

    // the camera's place: the game's until somebody asks, 15 cm at most, and kept
    CHECK(g_settings.side == 0 && g_settings.wheelCentre == 0);
    for (int i = 0; i < 40; i++) previewAct(P_CENTRE, 0, A_RIGHT);
    CHECK(g_settings.side == 15);
    for (int i = 0; i < 40; i++) previewAct(P_CENTRE, 0, A_LEFT);
    CHECK(g_settings.side == -15);
    for (int i = 0; i < 21; i++) previewAct(P_CENTRE, 0, A_RIGHT);
    previewAct(P_CENTRE, 1, A_OK);
    CHECK(g_settings.carFixed == 0);
    previewAct(P_CENTRE, 2, A_RIGHT);
    g_settings.side = g_settings.wheelCentre = g_settings.carFixed = 0;
    loadSettings();
    CHECK(g_settings.side == 6 && g_settings.wheelCentre == 1 && g_settings.carFixed == 1);
    resetSettings();
    CHECK(g_settings.side == 0 && g_settings.wheelCentre == 0 && g_settings.carFixed == 0);
    CHECK(g_settings.viewCar == VIEW_GAME && g_settings.lookCar == 12 && g_settings.enabled == 1);

    // The pictures: as in the game, with the three mods.
    g_gameState = GAME_READY;
    g_cameraHooked = true;
    for (const wchar_t* m : {L"AutoIndicators", L"ImmersiveLights", L"RadioVolume"}) put(dir + m + L".asi", "\r\nEnabled=1\r\n");
    switchMod(g_plugins, L"ImmersiveLights", false);
    g_settings.lookThird = 10; g_settings.backAfter = 2;  // so that the pictures show what they do
    for (int lang = 1; lang <= kLanguageCount; lang++) {
        g_settings.language = lang;
        g_settings.enabled = 0;  // the first thing a new player sees
        {
            SIZE s;
            HBITMAP b = previewPage(P_MAIN, 0, 1.5f, s);
            save(b, dir + (lang == 1 ? L"off-en.png" : L"off-fr.png"));
            DeleteObject(b);
        }
        for (int page = 0; page < P_COUNT; page++) {
            const int rows = previewRows(page);
            for (int row = 0; row < rows * 2; row++) {  // off, then on
                g_settings.enabled = row >= rows;
                SIZE s;
                const int before = g_textsCut;
                HBITMAP b = previewPage(page, row % rows, 1.f, s);
                CHECK(b != nullptr);
                if (g_textsCut != before) { g_bad++; printf("cut text: language %d, page %d, row %d\n", lang, page, row); }
                DeleteObject(b);
            }
            SIZE s;
            HBITMAP b = previewPage(page, min(page == P_MAIN || page == P_THIRD || page == P_CENTRE ? 0 : 1, rows - 1), 1.5f, s);
            static const wchar_t* const names[P_COUNT] = {L"main", L"corners", L"fov", L"view", L"third", L"centre", L"car", L"options"};
            save(b, dir + names[page] + (lang == 1 ? L"-en.png" : L"-fr.png"));
            DeleteObject(b);
        }
    }
    printf("menu: %d checks, %d failed\n", g_all, g_bad);
    return g_bad != 0;
}
