# GRIDLOCK '02

New York City, fall 2002. Skate through Hell’s Kitchen, take a cab through Midtown, or cross the bridge into New Jersey. There are twelve jobs to play through and a whole city to explore between them. And then there is zombie time.

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="49%" alt="Skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="49%" alt="Driving a yellow cab through Midtown at dusk"></a>
</p>

This is the game from Bijan Bowen’s Claude Opus 5.6 test. It began as a single C++ file; the code now lies in modules under [`src/`](src), see [how it is put together](docs/ARCHITECTURE.md). It generates the streets, vehicles, people, sound effects and music at startup.

## Zombie time

<p align="center"><img src="zombie-time.jpg" width="80%" alt="Zombie time: a hard-hat giant and his friends come down the street"></p>

Ordinary evenings stay ordinary. Zombie time comes only when you hold **Y** (or choose START ZOMBIE TIME in the pause menu), or when its timer runs out. The sun drops in a time lapse, the streets empty, and the dead come up out of the ground until the clock at the top is empty and it is morning again. The reason is THE BIJAN.

Before it gets dark, visit the **depots** (orange gun on the map) for weapons, ammunition, upgrades and armour, and the **clinics** (green cross) for wounds, bites and medkits. Both are shut in the dark. What you do out there raises your rank, and each rank opens better shelves. If you die, the night is lost: you keep your weapons and your rank, and lose half the ammunition, half the medkits, the armour and some cash.

## Windows

**Ready built:** download [gridlock-windows.zip](../../releases/latest/download/gridlock-windows.zip), unpack it and start the `gridlock.exe` inside. It needs nothing else beside it, only a graphics driver with OpenGL 4.1. The program is not signed, so Windows may warn before the first start: *More info*, then *Run anyway*. All versions are on the [releases page](../../releases).

**Visual Studio 2022:** install it with “Desktop development with C++” (CMake comes along), then in a *Developer PowerShell*:

```sh
cmake --preset windows-msvc
cmake --build --preset windows-msvc
build\windows-msvc\Release\gridlock.exe
```

**MinGW-w64:** from a MinGW shell with CMake and Ninja:

```sh
cmake -S . -B build/mingw -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/mingw
```

The same program can be cross-built on Linux with `cmake --preset windows-mingw && cmake --build --preset windows-mingw`.

Building needs CMake 3.21 or newer and a C++17 compiler on every system. The first run of CMake downloads SDL 3 and builds it in.

## Linux

**Ready built:** [gridlock-linux.tar.gz](../../releases/latest/download/gridlock-linux.tar.gz), built on Ubuntu 24.04 for x86-64. Unpack it and start `./gridlock`.

**From source:** a compiler, Ninja and the development files of X11 or Wayland, OpenGL, and ALSA or PulseAudio (the package list for Ubuntu is in [`build.yml`](.github/workflows/build.yml)):

```sh
cmake --preset linux && cmake --build --preset linux
./build/linux/gridlock
```

## macOS

There is no ready-built version, and nobody has tried this build yet. To compile it yourself you need Apple’s Command Line Tools (`xcode-select --install`) and CMake:

```sh
cmake --preset macos && cmake --build --preset macos
./build/macos/gridlock
```

## First ride

Press **G** to grab your skateboard, **W** to push and **Space** to ollie. Land a trick or wreck a car, then hit **Z** to watch the replay. **Tab** shows all controls for whatever you are doing at the moment.

Keys count by where they are, not by what is printed on them: the names here are those of a US keyboard. On a German one, for instance, **Y** and **Z** change places.

| Everywhere | Action |
| --- | --- |
| Mouse | Look around |
| M | City map |
| Tab | All controls |
| Esc or P | Pause, options |
| Z | Replay the last trick, stunt or crash |
| C | Camera |
| V | Look back |
| B | Music on / off; on wheels with a radio: next station |
| Y (hold) | Start zombie time |
| F11 or Alt+Enter (macOS: Cmd F) | Full screen |

| On foot | Action |
| --- | --- |
| WASD or arrows | Walk |
| Shift | Sprint |
| Space | Jump, climb, vault |
| X | Crouch, sneak |
| F | Get in, steal it |
| G | Skateboard |
| E | Talk, buy, answer, go in; clinics and depots |
| J or left mouse (or Ctrl) | Punch, swing, fire |
| K | Kick |
| Q or right mouse | Aim; tap for the next target |
| R | Reload |
| 1 to 8 | Weapon class; again: the next one in it |
| Mouse wheel | Cycle weapons |
| T | The weapon before |
| , (comma) | Grenade or molotov: hold, let go |
| H, 9 | Use a medkit (at the wheel only 9: there H is the horn) |

| On wheels | Skateboard | BMX | Motorcycle | Car |
| --- | --- | --- | --- | --- |
| W / S | Push / brake | Pedal / brake | Gas / brake | Gas / brake, reverse |
| A D | Steer, spin | Steer, spin | Lean | Steer |
| Space | Ollie (hold, let go) | Bunny hop | Rear brake | Handbrake |
| Shift | Manual | Manual | Wheelie | |
| Tricks | J K L U I O flips, N M grabs | J K L U I O N M | J K L U I O N M | |
| F | Take a ride | Get off | Get off | Get out, bail at speed |
| Other | G step off, E grab a bumper, R back to the block | H bell | H horn | H horn or siren, R back on the wheels |

## Weapons

The number in brackets is the rank from which a depot will sell it. You start with fists; rank runs from 0 to 12. Every weapon but the bare hands can be upgraded: hits harder, bigger magazine, faster hands (blades and clubs, the chainsaw aside, only hit harder).

| Key | Class | Weapons (rank) |
| --- | --- | --- |
| 1 | Hands & steel | Fists (0), baseball bat (0), fire axe (1), machete (2), chainsaw (5) |
| 2 | Sidearms | Pistol (0), .44 magnum (2) |
| 3 | Submachine guns | Submachine gun (1) |
| 4 | Shotguns | Pump shotgun (2), Streetsweeper (6) |
| 5 | Rifles | Assault rifle (4), hunting rifle (5) |
| 6 | Heavy | Minigun (9) |
| 7 | Explosives | Molotov (1), hand grenade (3), grenade launcher (7), rocket launcher (10) |
| 8 | Experimental | Nail gun (3), flamethrower (8), CON-ARC (11) |

## Options

In the pause menu or on the title screen: music, camera shake, invert look, mouse speed, time of day, weather, **zombie timer** (by hand only, or every 5, 10, 15, 20, 30, 45 or 60 minutes of ordinary play; 15 to begin with), **zombie time** (3, 5, 8, 12 or 15 minutes; 5 to begin with) and **blood** (dust and ash, some, all of it).

## Where progress is kept

The file `save.txt` in

| System | Folder |
| --- | --- |
| Windows | `%APPDATA%\GRIDLOCK 02` |
| Linux | `$XDG_DATA_HOME/GRIDLOCK 02`, or `~/.local/share/GRIDLOCK 02` |
| macOS | `~/Library/Application Support/GRIDLOCK 02` |

## Tests without a player

`gridlock --script tests/scripts/smoke.txt --out out --mute` plays a list of commands in even steps and writes pictures; the same script gives the same pictures. `--bench` measures. The commands are described in [`src/tools/script.h`](src/tools/script.h).

## Credits and licences

- [SDL 3](https://libsdl.org), zlib licence.
- [stb_truetype and stb_image_write](https://github.com/nothings/stb) by Sean Barrett and others, public domain or MIT, in [`third_party/`](third_party).
- Typefaces in [`assets/fonts/`](assets/fonts), each with its licence text beside it: Anton, Arimo, Barlow Condensed, Cabin Sketch, Cinzel, Kaushan Script, Passion One, Roboto Condensed and Rokkitt under the SIL Open Font License 1.1; Permanent Marker under the Apache License 2.0; DejaVu Sans Mono under the Bitstream Vera licence.
