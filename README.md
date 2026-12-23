# GRIDLOCK '02

New York City, fall 2002. Skate through Hell’s Kitchen, take a cab through Midtown, or cross the bridge into New Jersey. There are twelve jobs to play through and a whole city to explore between them.

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="49%" alt="Skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="49%" alt="Driving a yellow cab through Midtown at dusk"></a>
</p>

This is the game from Bijan Bowen’s Claude Opus 5.6 test. It began as a single C++ file; the code now lies in modules under [`src/`](src), see [how it is put together](docs/ARCHITECTURE.md). It generates the streets, vehicles, people, sound effects and music at startup.

## Build it

You need CMake 3.21 or newer and a C++17 compiler. The first run of CMake downloads SDL 3 and builds it in; the finished program is a single file that needs nothing else beside it, only a graphics driver with OpenGL 4.1.

**Windows** – Visual Studio 2022 with “Desktop development with C++”, then in a *Developer PowerShell*:

```sh
cmake --preset windows-msvc
cmake --build --preset windows-msvc
build\windows-msvc\Release\gridlock.exe
```

**Linux** – a compiler, Ninja and the development files of X11 or Wayland, OpenGL, and ALSA or PulseAudio:

```sh
cmake --preset linux && cmake --build --preset linux
./build/linux/gridlock
```

`cmake --preset windows-mingw` builds the Windows program on Linux with MinGW-w64.

**macOS** – Apple’s Command Line Tools (`xcode-select --install`) and CMake:

```sh
cmake --preset macos && cmake --build --preset macos
./build/macos/gridlock
```

Progress is kept in `%APPDATA%\GRIDLOCK 02` on Windows, `~/.local/share/GRIDLOCK 02` on Linux and `~/Library/Application Support/GRIDLOCK 02` on macOS.

### Tests without a player

`gridlock --script tests/scripts/smoke.txt --out out --mute` plays a list of commands in even steps and writes pictures; the same script gives the same pictures. `--bench` measures. The commands are described in [`src/tools/script.h`](src/tools/script.h).

## First ride

Press **G** to grab your skateboard, **W** to push and **Space** to ollie. Land a trick or wreck a car, then hit **Z** to watch the replay.

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Look around |
| F | Get in or out of a vehicle |
| G | Get on or off the skateboard |
| Space | Jump, ollie, hop or use the handbrake |
| Shift | Sprint, manual or wheelie |
| E | Talk, buy something or answer the phone; clinics and depots |
| J, K, Q | Hit or fire, kick, aim |
| R | Reload |
| 1 to 8, mouse wheel | Weapon class, again: the next one in it |
| , | Throw a grenade or a molotov |
| H, 9 | Use a medkit (9 also works at the wheel) |
| Y (hold) | Start zombie time |
| M | Open the city map |
| Z | Replay the last trick, stunt or crash |
| Tab | Show all controls |
| Esc | Pause |

Keys are taken by their place on the keyboard, and the game shows what yours has printed there. On a German keyboard zombie time is therefore on the key marked Z, and the replay on the one marked Y.

### Zombie time

Ordinary evenings stay ordinary. Zombie time comes only when you hold Y (or choose START ZOMBIE TIME in the pause menu), or when its timer runs out: OPTIONS sets how often and how long. The sky goes black in the middle of the day, everybody runs, and the doors close. Hold out until the clock at the top is empty and the sun comes up.

Before it gets dark, visit the depots (orange gun on the map) for weapons, ammunition, upgrades and armour, and the clinics (green cross) for wounds, bites and medkits. What you do in the dark raises your rank, and each rank opens better shelves. If you die, the night is lost: you keep your weapons and your rank, and lose half the ammunition, the medkits and some cash.

Nobody talks about the reason.

Progress is saved in `~/Library/Application Support/GRIDLOCK 02/save.txt`.
