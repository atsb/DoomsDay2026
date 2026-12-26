# DoomsDay 2000 (`DOOM v1.0c`)

[![Build Status](https://github.com/atsb/DoomsDay2026/actions/workflows/build.yml/badge.svg)](https://github.com/atsb/DoomsDay2026/actions/workflows/build.yml)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
[![Standard: ANSI C89](https://img.shields.io/badge/Standard-ANSI%20C89-brightgreen.svg)](#building)
[![Platforms: Windows | Linux | macOS | BSD](https://img.shields.io/badge/Platforms-Windows%20%7C%20Linux%20%7C%20macOS%20%7C%20BSD-lightgrey.svg)](#platform--compiler-matrix)

A portable, strict **ANSI C89** re-implementation of the classic terminal sci-fi roguelike **DoomsDay 2000 (`DOOM v1.0c`)**. Explore the underground MegaTech complex, survive alien and robotic creatures, recover the L.A.M.B, and defeat Queen Zytt!

---

## Highlights

- **Strict ANSI C89 Portability:** Compiles cleanly with zero warnings under `cl /TC /Za /W4 /WX /sdl` (MSVC) and `-std=c89 -pedantic-errors -Wall -Wextra -Werror -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wshadow -Wpointer-arith -Wcast-qual -Wwrite-strings -Wundef -Wredundant-decls -Wnested-externs -Wformat=2 -Wbad-function-cast` (GCC & Clang).
- **Authentic Terminal Layout (`80x24`):** 13-column status sidebar, `67x19` map viewport with raycast line-of-sight lighting, and 5-row scrolling message log.
- **Complete World & Content:**
  - **40 persistent region maps** + **6 special/detention complex floor plans**
  - **101 monster types** with distinct AI states, ranged shooters, special attacks, and dialogue
  - **138 item types** including energy weapons, gyrojet weapons, air gun & paint pellets, armor, suits, gadgets, containers, and powercells
  - **50 randomized pill colors** mapped across **39 effects** with identification
  - **Interactive facilities:** AutoDoc, First National Bank, Vending Machine, TransMat, Librarian, Power Generator, Wall Outlet, Command Center, Water Fountain, Warrens, and StarGate
  - **Full two-mission campaign:** Mission #1 (L.A.M.B. recovery) -> Mission #2 (Queen Zytt) with Detention Complex capture & escape

---

## Platform & Compiler Matrix

| OS | Architectures | Compiler / Toolchain | Build Command | Curses Library |
| :--- | :--- | :--- | :--- | :--- |
| **Windows** | `x64`, `x86`, `arm64` | MSVC (`cl` + `nmake`) | `build_nmake.bat x64` | PDCurses (`vcpkg`) |
| **Linux** | `x86_64`, `arm64` | GCC, Clang | `make` | `ncurses` |
| **macOS (Darwin)** | `arm64`, `x86_64` | Clang / Xcode | `make` or `DoomsDay2000.xcodeproj` | `ncurses` |
| **FreeBSD** | `amd64`, `arm64` | Clang / BSD `make` | `make` | `ncurses` |
| **OpenBSD** | `amd64`, `arm64` | Clang / BSD `make` | `make` | `curses` |
| **NetBSD** | `amd64`, `arm64` | GCC / BSD `make` | `make` | `curses` |

---

## Building

### Windows (MSVC `nmake` + PDCurses)
```cmd
build_nmake.bat x64
set PATH=C:\vcpkg\installed\x64-windows\bin;%PATH%
dd26.exe
```
Optional arguments: `build_nmake.bat [x64|x86|arm64] [all|clean]`.

### Linux / macOS / BSD / Unix (Universal POSIX `Makefile`)
```sh
make
./dd26
```
Optional overrides: `make CC=clang CFLAGS="-O2"`, `make install PREFIX=/usr/local`, `make clean`.

### macOS (Xcode)
Open `DoomsDay2000.xcodeproj` in Xcode and build the **`dd26`** target (Universal `arm64` + `x86_64`, strict C89, `libncurses.tbd`).

---

## Controls

| Key(s) | Action | Key(s) | Action |
| :--- | :--- | :--- | :--- |
| `h j k l y u b n` / Arrows / `1-9` | Move (uppercase to run) | `SPACE` / `5` | Stay / wait one turn |
| `<` / `>` | Climb stairs up / down | `a` / `f` / `t` / `T` | Attack / fire / throw / toss |
| `g` / `G` / `d` / `I` / `*` | Pick up / get from box / drop / inventory | `w` / `W` / `R` / `x` | Wield / wear / remove / swap weapons |
| `r` / `C` / `A` / `D` | Reload / recharge / activate / deactivate | `e` / `q` / `E` / `F` | Eat / quaff / examine / fix item |
| `o` / `c` / `s` / `S` | Open / close / search / toggle auto-search | `i` / `;` / `U` / `p` | Inspect / look / use facility / pause until healed |
| `/` / `m` / `z` / `v` | General health / message log / options / version | `O` / `X` / `?` / `Q` | Snapshot (`DOOM.LOG`) / checkpoint / help / save & quit |
| `<TAB>` + `d / j / l / n / p / s / b / t / ?` | Disable trap / jump / look / name / put in box / shove / break box / time / keymap | | |

---

## Auxiliary Files & Optional System Installation

By default (`make` or `build_nmake.bat`), `dd26` runs in **portable mode**: the binary and all data files (`DOOM.HLP`, `DOOM.OPT`, `DOOM.DAT`, `DOOM.LOG`, `DOOM.SCB`) live in the same directory.

To build for a system-wide installation on Linux, BSD, or macOS, pass `DATADIR` (optional):

```sh
make clean
make DATADIR=/usr/local/share/dd26
sudo make DATADIR=/usr/local/share/dd26 install
```

When compiled with `-DDOOM_DATADIR=...` (and no local `DOOM.HLP`/`DOOM.OPT` exists in the current directory), `dd26` automatically uses standard platform directories:

| Platform | Shared Data (`DOOM.HLP`, default `DOOM.OPT`) | User Config (`DOOM.OPT`) | User Saves / Logs / Scores (`DOOM.DAT`, `DOOM.LOG`, `DOOM.SCB`) |
| :--- | :--- | :--- | :--- |
| **Linux / BSD / Unix** | `$(DATADIR)` (e.g. `/usr/local/share/dd26`) | `$XDG_CONFIG_HOME/dd26` (`~/.config/dd26`) | `$XDG_DATA_HOME/dd26` (`~/.local/share/dd26`) |
| **macOS** | `$(DATADIR)` (e.g. `/usr/local/share/dd26`) | `~/Library/Application Support/dd26` | `~/Library/Application Support/dd26` |
| **Windows** | `$(DATADIR)` or current directory | `%APPDATA%\dd26` | `%APPDATA%\dd26` |

- `DOOM.OPT` — Startup display and gameplay options (`!introduction`, `scoreboard`, `bold-cursor`, `bold-objects`, `highlight-location`, `show-unexplored`, `log-messages`)
- `DOOM.SCB` — Sorted high-score table
- `DOOM.DAT` — Persistent multi-region save file
- `DOOM.LOG` — `80x24` screen snapshot log (`O` key)
- `DOOM.HLP` — In-game help text (`?` key; overridable via `DOOMHELP` environment variable)

---

## Project Layout

- `src/doom.h` — Core types, constants, and module interfaces
- `src/main.c` — Game loop, character creation, stats, vertical travel, timers, and victory
- `src/maze.c` & `src/plans.c` — Persistent 40-region world, procedural generator, and floor plans
- `src/bem.c` — Monster spawning, combat, AI state machine, ranged fire, and dialogue
- `src/things.c` & `src/data.c` — Item generation, pills, identification, and static data tables
- `src/actions.c` & `src/move.c` — Player commands, reloading, projectiles, containers, gadgets, movement, and searching
- `src/places.c` & `src/misc.c` — Facilities, warrens, traps, LOS lighting, explosions, and destructible terrain
- `src/curses_ui.c`, `src/help.c`, `src/help_data.c`, `src/score.c`, `src/check.c`, `src/math_util.c` — Curses UI, help, scoreboard, save/load, and RNG

---

## Code Style

Formatted to GNU/GCC C89 conventions via `.clang-format` (`BasedOnStyle: GNU`, 2-space indent, 80-column limit).

---

## License

This project is free software: you can redistribute it and/or modify it under the terms of the **GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version**.

See [LICENSE](LICENSE) for the full text.
