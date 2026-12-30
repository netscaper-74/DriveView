![DriveView V3: see into the corner, in first and third person](docs/cover.png)

# DriveView

**See into the corner.**

A small plugin for GTA VI on PC. In first person, the view turns a little to the side you turn to, so you see where you are going. It also sets the field of view, the first or third person view, and switches the indicators, brake lights and radio volume on and off, all from one menu in the game.

**[Download](https://github.com/netscaper-74/DriveView/releases/latest)** · [Français](README.fr.md)

> Version 3.1.0. See [what has been tested](#what-has-been-tested) before you install it.

> **It is off when you install it**, and the game stays as it is. Press **F6** in the game and set **DriveView** to **On**.

## What it does

![Main menu](docs/main-en.png)

- **Corners.** In first person, the view turns towards the corner with your steering and the car. Quick left-rights are smoothed out and small corrections ignored. It lets go when you use the right stick, aim, look behind, park or reverse.
- **Field of view.** Separate settings on foot and driving, in first and third person, and wider with speed.
- **First or third person.** Chosen in the menu, on foot, in a car and on a motorcycle. Third person everywhere to begin with, and the launcher's **F7** keeps working. Nothing changes the view by itself.
- **Braking and motorcycles.** Under hard braking the view closes in and dips a little, as if you were thrown forward. On a motorcycle the horizon can stay level. All of it can be switched off.
- **Third person camera.** The camera can swing around the car to show you the corner from outside too, and come back behind the car by itself once you let go of the right stick or the mouse. After how long, and how fast, is up to you. Both are off by default. Under hard braking the view closes in there too, and it can dip as in first person.
- **Camera centring.** In some cars the game sits you a little to the side of the steering wheel. Move the first-person view left or right by hand, or let the mod measure it in each car. The view can also turn with the car, instead of a moment after it. Off by default.
- **Sun reflections (experimental).** Lower them in first person at the wheel to see the road better against the sun. It acts on every reflection, not only the windscreen. Off by default, and needs VISE.
- **Car.** Automatic indicators, brake lights when stopped and radio volume, on or off without leaving the game. These are [LoronsoDev's mods](#car).
- **One switch for everything.** Off gives you the game's own view, field of view and reflections at once, and keeps your settings. The three mods of the Car page have their own.
- **Light, Normal, Strong**, or your own settings.

## Requirements

- Windows 10 or 11, 64-bit
- GTA VI 1.0.2.1. With another version the menu opens, but the camera stays the game's
- A launcher with the VISE mod loader (Clancy, Tequila, VODKA, Vodka Continued, LarpMoreBetter) or with ViceHook (Victory Bogdy)

## Install

Close the game first.

**With VISE.** Extract the zip into the folder that contains `vise_core.dll`. The file must end up in `plugins\DriveView.asi`.

| Launcher | Folder |
|---|---|
| Clancy | `mods\vise` |
| Tequila, VODKA, Vodka Continued | the launcher's folder (where VISE is installed) |
| LarpMoreBetter | `bin`, or drop `DriveView.asi` on its **Mods** tab |

**With ViceHook only.** Put `DriveView.asi` in the `mods` folder, next to `ViceHook.dll`.

## Use

| | Keyboard | Controller |
|---|---|---|
| Open or close the menu | **F6** | hold **L1 + R1**, then **D-pad up** (LB + RB on Xbox) |
| Move, change | Arrows | D-pad or left stick |
| Select / back | Enter / Esc | A or Cross / B or Circle |

The first line, **DriveView**, switches the mod on and off. While it is off, the lines that do nothing are grey; you can still set them.

While the menu is open, nothing you press reaches the game. The key, the size and the language are in **Menu options**.

**Leave the launcher's own field of view on default**: DriveView adds to it, so the two would add up.

### Corners

![Corners](docs/corners-en.png)

If the view moves too much for you, raise **Smoothness** first, then lower **In a car**. **Dead zone** is how much you can steer before the view follows.

### Field of view

![Field of view](docs/fov-en.png)

### First or third person

![View](docs/view-en.png)

### Third person camera

![Third person camera](docs/third-en.png)

**Looking into corners** is how far the camera swings around the car, which stays where it is on the screen. Quickness, smoothness and dead zone are those of the Corners page. **Back behind the car** acts after you have moved the camera yourself: once you let go and drive, the game brings its own camera back, at the speed you choose. In a bend it waits for the end of it. Touch the stick again and it is yours. Standing still, aiming or flying, nothing moves.

**Narrower when braking** and **View dips when braking** are the same two effects as in first person, each on or off here. How strong they are is set on the Field of view and Corners pages.

### Camera centring

![Camera centring](docs/centre-en.png)

In first person at the wheel, if a car does not sit you right in front of it. **Move left or right** acts at once: keep the menu open and look at the wheel. It then stays the same in every car. **Automatic** measures each car instead, while you drive straight for a second or two; the two add up.

**View fixed to the car** is for those who find the view late: the game turns your head a few degrees behind the car in a corner, and this takes it away. It lets go while you look around, and does nothing on a motorcycle. It goes with **Looking into corners**, or without it: set **In a car** to 0 on that page for a view that only follows the car.

### Car

![Car](docs/car-en.png)

Behind this page are three mods made by [LoronsoDev](https://github.com/LoronsoDev/gta6-vise-mods), who is their original developer and deserves the credit and our thanks: Auto Indicators, Immersive Lights and Radio Volume. **They are not included here**: install them first. DriveView only writes the `Enabled` line of their own settings files, and they follow within two seconds.

- **Not installed**: that mod is not in this launcher.
- **Always on**: this version of the mod has no switch. That is the case of Radio Volume 1.0.1 and older. The one with the switch is in [our adapted version of LoronsoDev's mod](https://github.com/netscaper-74/gta6-vise-mods/releases) for VISE and ViceHook, 1.2.1-clancy.5 or newer.

## Settings file

`DriveView\DriveView.ini`, beside the plugin. `DriveView.log` in the same place says what the mod found and, while you drive, what the camera did. It never contains what you type.

## Uninstall

Delete `DriveView.asi` and the `DriveView` folder beside it.

## What has been tested

| | |
|---|---|
| Clancy 2.1.0, Tequila 0.7.2 | In the game, through VISE: menu, corners, field of view, first and third person, in a car |
| VODKA, Vodka Continued, LarpMoreBetter | Same mod loader, **not yet in the game** |
| Victory Bogdy | Started the way ViceHook does it, outside the game. **Not yet in the game** |
| VODKA RDNA | **Not tried** |
| Narrower view when braking, sun reflections | Added last: tested outside the game only, **not yet in the game** |
| Third person camera | In the game, by a player, who found hair coming loose in corners, then a jolt when the camera comes back. The fixes in 3.0.1 and 3.1.0 are tested outside the game only |
| Camera centring, view fixed to the car | Tested outside the game only, **not yet in the game** |
| Outside the game | The camera's arithmetic, every page of the menu, and the finished plugin in a pretend game that drives corners, brakes, pauses and gets out |

## Troubleshooting

- **The menu opens but nothing changes in the game.** The mod is off to begin with: set **DriveView**, the first line, to **On**.
- **F6 does nothing.** Look at `DriveView.log`. No file: the plugin is not loaded, check the folder. If another tool uses F6, change the key in Menu options.
- **The menu says "Camera not available" or "Game version not supported".** The game is not the version the mod knows. Nothing is changed in that case.
- **The view turns too much or too little.** Driving camera > Light or Strong, or Looking into corners for each value.
- **It makes you feel sick.** Raise Smoothness and Dead zone, and switch off the head movement and the narrower view when braking.
- **Something looks wrong.** Set **DriveView** to **Off**, then open an issue with `DriveView.log`.

## Antivirus warnings

DriveView runs inside the game's process, reads the keyboard and the controller there for its menu, and is not signed. An antivirus may therefore complain. The code is here, releases are built by GitHub from it, and `SHA256SUMS.txt` lets you check your download.

**Privacy.** No network access, no recording of keys.

## How it works

Once per frame the game makes its picture from its camera, with a single call. DriveView puts itself in front of that call, in memory only: it turns and widens the view for the picture, then puts everything back. The game's own camera does not move, so aiming and the right stick work as before. Only **Back behind the car** moves it, by asking the game to do so with one of its own functions, and that is why it keeps clear of walls. When a launcher already uses that call for its own field of view, DriveView calls it in turn.

The code around that call is compared byte by byte before anything is changed. If it is not what the mod knows, the mod leaves it alone. The sun reflections go through a function of VISE that holds two of the game's lighting values, and gives them back when you get out.

Hair and beards are the one thing the game does not place with that picture: it counts them from its own camera. One line of the game that reads the camera's place for them reads the place shown instead, again only if it is what the mod knows. Nothing else reads it.

No file of the game, the launcher or another mod is edited, except the `Enabled` line described above.

## Building from source

You need Windows and [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw) (ucrt, x86_64).

```powershell
.\build.ps1 -Toolchain C:\llvm-mingw\bin -Test
```

The result is in `dist`. Add `-Game <your game_scarlett_master.exe>` to also run the finished plugin in the pretend game: your file is read, never run. `tests\test_open.cpp` presses real keys in a window of its own and is started by hand.

## Open source, for everyone

DriveView is free and open. Use it, change it, build it into your own mod and share the result, without asking. The only condition is to keep the license text with the code. Ideas, fixes and reports are welcome: see [CONTRIBUTING.md](CONTRIBUTING.md).

**Made with an AI.** The code, the tests and this page were mostly written by [Claude](https://claude.com/claude-code), Anthropic's AI. The idea, the choices and the in-game testing come from a player who could not see into the corners. Anthropic took no part in this project and does not endorse it.

## Thanks

- **LoronsoDev**, for Auto Indicators, Immersive Lights and Radio Volume, which the Car page switches on and off
- **Benbass**, for the feedback that led to the third person camera
- **skully172**, for finding the hair that came loose in corners, and exactly when, then the jolt of the camera on its way back
- **Kainey**, for the idea of the view fixed to the car
- The authors of larp-more-better, whose notes say which function of the game draws hair
- **letilav0** for [VISE](https://github.com/letilav0/VISE), and **ViceHook**
- **benzobak83** for GTA6Wheel, **ACDevkit** for Kerosene and **ChuangHoward902** for first-person-native: their open work shows how the game's vehicle functions and its view are reached
- **Tsuda Kageyu** for [MinHook](https://github.com/TsudaKageyu/minhook)

## What is not in here

No game file, no launcher file, no picture taken from them. DriveView does not download or unlock the game. It is free, and meant for single-player only. Do not use it online.

## License

[MIT](LICENSE). It includes MinHook and VISE's plugin header: see [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

Unofficial fan project, not affiliated with Rockstar Games, Take-Two, Sony, Microsoft or the launchers named here.
