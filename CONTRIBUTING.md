# Contributing

Everyone is welcome, in English or French.

**Most useful right now:** driving with it on your launcher and saying what happened in an issue, with `DriveView.log`.

## Changing the code

1. Build and test: `.\build.ps1 -Toolchain <llvm-mingw>\bin -Test`, with `-Game <your game_scarlett_master.exe>` if you change what happens in the game.
2. Add a check in `tests` when you change the camera.
3. Keep the menu plain: a list, values on the right, no decoration.
4. New text goes in every file of `src/lang`: the compiler refuses a missing line, and the tests refuse a text that does not fit in the menu.

| File | What it does |
|---|---|
| `src/camera.h` | The camera's arithmetic, without the game |
| `src/hook.cpp` | The one place where the picture is changed |
| `src/game.cpp`, `src/view.h` | Reads how you drive, keeps the chosen view |
| `src/mods.h` | The Car page: LoronsoDev's mods on and off |
| `src/filters.cpp`, `src/pads.h` | Keyboard, mouse and controller while the menu is open |
| `src/menu.cpp`, `src/ui.cpp` | The menu and its drawing |
| `src/text.cpp`, `src/lang` | The languages |
| `src/main.cpp` | Loading, settings, log |

## What will not be accepted

- Files, code or pictures taken from a game, a launcher or another mod without its licence
- Anything that gives an advantage online
- Network access, or recording what people type
- A view that changes by itself: it is chosen in the menu
