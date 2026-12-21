# Wizardry 6 for Windows and Linux

*Wizardry: Bane of the Cosmic Forge* (Sir-Tech, 1990) as a native program, without DOS or an emulator.
It is made from [wiz6-decomp](https://github.com/Daemongar/wiz6-decomp), a decompilation that compiles to
exactly the files of the original. The game plays the same; bugs of the original are fixed.

**You need your own copy of the game**, for example from GOG or Steam. This repository has no pictures,
texts, sounds or levels of the game, and may not get any.

## Playing

There are builds for Linux and Windows (64-bit PCs) under
[Releases](https://github.com/Daemongar/wiz6-native/releases). The one for Linux needs SDL 2, which many systems
have already: `sudo apt install libsdl2-2.0-0` on Debian, Ubuntu and Mint.
It also needs glibc 2.34 or newer (Ubuntu 22.04, Debian 12); on older systems, build it yourself.

Start `wiz6`. It looks for the game in its own folder, in the current one, and where GOG and Steam put it.
If it isn't found, do one of these:

- put `wiz6` into the folder of the game,
- on Windows, drop the folder of the game on `wiz6.exe`,
- start `wiz6 --game FOLDER`.

The folder is remembered. The files of the original are only read: saved games, characters and settings go
to a folder of your own, `%APPDATA%\wiz6` on Windows and `~/.local/share/wiz6` on Linux (`--user FOLDER`
for another one). A game saved in DOS is found, too, until you save a new one.

| Key | |
|---|---|
| Arrows, Enter, Esc, letters | as in the original |
| Click on a portrait | that member's review screen, while exploring |
| F11 or Alt+Enter | full screen |
| F9, F10 | volume |

Other options: `--fullscreen`, `--window`, `--square` (square dots instead of the 4:3 of old screens) and
`--no-sound`.

## Building

It needs a C compiler (GCC or Clang), CMake and SDL 2.

    sudo apt install gcc cmake libsdl2-dev      # Debian, Ubuntu, Mint
    cmake -S . -B build
    cmake --build build -j
    build/wiz6

On Windows use [MSYS2](https://www.msys2.org) in its UCRT64 shell, with the packages
`mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,SDL2}`. `.github/workflows/build.yml` builds both.

## What is different

[CHANGES.md](CHANGES.md) lists all fixed bugs and everything else that isn't as in the original. Among the
bugs: forcing and picking locks running too fast on a fast computer, the weight that a character can carry
never going up with their strength, cursed items that don't stick, treasure that can't be taken or left
when everybody is full, the first member suddenly getting many conditions in a big fight, gifts of more than 32,767 gold, monsters wrongly marked as taken when
orders in combat are changed, "Block" without a shield, wrong percentages for high stamina, and several ways
for the game to hang.

## How it is made

| | |
|---|---|
| `src/game` | The game. The functions and their order are those of wiz6-decomp. |
| `src/port` | What was assembler: windows and fonts, pictures, keys, files, sound. `sdl.c` is the only part that knows about SDL. |
| `src/port/replay.c` | `wiz6-replay` plays a file of keys without a window. |
| `tools/compare.py` | Plays the same keys in the original (in dosbox-x) and in `wiz6-replay`, and compares every screen, the random numbers and the saved games. |
| `tools/protos.py` | Writes `src/game/funcs.h`. Run it after adding or changing a function. |

The random numbers of the game only step with the polls of the keyboard, so the same keys always give the
same game. `wiz6-replay` is compiled with `ORIGINAL_BUGS`, which puts back those bugs that can be seen; that
way every difference is one to look at.

    tools/compare.py quick          # 35 games, after the first time a few seconds
    tools/compare.py all            # 1,659 games, a minute
    cmake -S . -B build-asan -DSANITIZE=ON      # finds reads and writes outside of tables
    tools/compare.py all --alone --exe build-asan/wiz6-replay-fixed     # the fixed game, only for crashes

The files of the game are read as they are into structures, so this only works on little-endian computers
(all common ones).

## Rights

Wizardry and its texts, pictures and sounds belong to their owners, and so does the game's code that this is
derived from. This is a project for people who own the game, not connected with them in any way.
