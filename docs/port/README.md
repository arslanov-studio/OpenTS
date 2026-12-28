# OpenTS for Linux handhelds (R36S and similar) / OpenTS для Linux-консолей

**English** · [Русский](README.ru.md) · [PortMaster](PORTMASTER.md) · [Roadmap / План](ROADMAP.md) · [Guide for LLM agents / Руководство для LLM](LLM-GUIDE.md)

This fork ports [OpenTS](https://github.com/OpenTS-Developers/OpenTS), the open source engine for *Command & Conquer: Tiberian Sun*, to Linux on ARM handhelds and packages it for [PortMaster](https://portmaster.games/). Upstream supports only Windows with Visual Studio 2022; see [docs/BUILDING.md](../BUILDING.md). This fork is independent and not endorsed by upstream.

The game is playable on a handheld. You need your own copy of *Tiberian Sun*; the project does not include or distribute game files.

## Status

This table is the only place that says what works. Update it when a claim is tested, and say how it was tested.

| Item | State |
| --- | --- |
| Build for aarch64 (GitHub Actions, Ubuntu 22.04 container, clang) | Passes. Produces the PortMaster package. |
| Build for x86_64 Linux | Passes in CI. A desktop run under Xvfb with Mesa software rendering reaches the main menu. |
| Run on a handheld | Tested on a PowKiddy RGB20 Pro with a 1024x768 display and the Aurknix firmware (a ROCKNIX fork), with the Russian release of the game. It reaches the main menu, plays sound and movies, and the first GDI mission can be played to the score screen. |
| Speed | The tester reports it runs quickly at 640x480. No frame times were measured. |
| R36S and other devices | The R36S was the reference device for development. Hardware tests covered only the PowKiddy RGB20 Pro. |
| Pointer, clicks and map scrolling through gptokeyb | Work on the tested handheld. |
| Enter on the score screen's name entry | The key name for `Start` was wrong and is now `enter`. Not confirmed on a device. |
| Cyrillic | The main menu of the Russian release is readable. Text read from the game's INI files and bitmap fonts follows the launcher's *Game text* setting; this was added after garbled text was reported and is not confirmed on a device. |
| Launcher | Menus, saved settings and the generated `opents.gptk` were checked on a PC. D-pad pointer mode and button remapping are not confirmed on a device. |
| Multiplayer, save and load | Not tested. |

## What you need

- A copy of *Tiberian Sun* (the `.mix` archives and the other files of the game folder).
- A handheld with a Linux firmware that PortMaster supports. The package targets aarch64 and needs glibc 2.35 or newer.

To install, follow [PORTMASTER.md](PORTMASTER.md).

## Build

Requirements: clang 18, CMake 3.23 or newer, Ninja, Python 3, libstdc++ 13 or newer (the code uses `std::format` and chrono formatting), and the development packages for libdrm, gbm, EGL, GLES, udev and xkbcommon. A desktop build also needs the Wayland, X11 and ALSA development packages. `.github/workflows/linux.yml` lists the exact packages.

```bash
git clone --recurse-submodules https://github.com/arslanov-studio/OpenTS.git
cd OpenTS

# Handheld flavour (OpenGL ES, no X11):
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
      -DCMAKE_BUILD_TYPE=Release -DOPENTS_EXPERIMENTAL_LINUX=ON -DOPENTS_LINUX_GLES=ON -DSDL_X11=OFF
cmake --build build --target OpenTS OpenTSLauncher
```

The executables are `build/bin/Game` and `build/bin/OpenTSLauncher`. The `ui` folder next to `Game` must travel with it. Run the game with `-DATADIR=/path/to/tiberian-sun-files`.

Leave out `-DOPENTS_LINUX_GLES=ON -DSDL_X11=OFF` for a desktop build with desktop OpenGL.

On every push to `main` or a `port/**` branch the workflow builds the aarch64 package and uploads it as the `OpenTS-aarch64-portmaster` artifact. Download it from the Actions page of the repository.

## How the port works

| Piece | What it does |
| --- | --- |
| `code/platform/linux/` | Headers that stand in for `windows.h` and the other Win32 headers. Types keep their Win32 widths. |
| `code/win32_compat.cpp` | POSIX versions of the Win32 calls the engine uses: files, directory search, time, code page conversion, and a memory-backed copy of the GDI bitmap calls that the software frame buffer needs. |
| File names | The engine uses Windows paths with backslashes and ignores case. On Linux, `Host_Path` turns a path into the real one and matches names through a cached directory listing, so `TIBSUN.MIX` and `tibsun.mix` both work. |
| Window and graphics | SDL creates the window and its own OpenGL ES 3.1 context. bgfx draws into that context, and the frame is shown with `SDL_GL_SwapWindow`, which also works on KMSDRM. The patch `thirdparty/patches/bgfx-egl-external-no-swap.patch` stops bgfx from swapping buffers itself. |
| Frame size | The game draws a frame of the size set in `SUN.INI`. The presenter scales it to the display and keeps the frame's shape, with black bars where the shapes differ. |
| Input | gptokeyb turns the gamepad into mouse and keyboard events. The engine reads the cursor position and buttons from the SDL window state, because on Wayland the global query returns (0,0) when the window loses pointer focus. |
| Text code page | `[Language] TextCodePage` in `SUN.INI`, or the `OPENTS_TEXT_CODEPAGE` environment variable, sets the code page of INI text and bitmap fonts. The default is 1252. |
| `tools/port/long_to_int.py` | Rewrites `long` as `int`. Windows gives `long` 32 bits and Linux gives it 64, and saves and network packets store those widths. |
| `tools/port/gen_language_table.py` | Builds the interface string table from `language.rc`, so Linux needs no `Language.dll`. |
| `port/launcher/` | The launcher that sets pointer, buttons, text code page and screen size before the game starts. |
| `OPENTS_EXPERIMENTAL_LINUX` | CMake switch for the Linux build. Windows builds keep their settings. The `long` rewrite touches Windows sources too, but `long` and `int` are both 32 bits there, so no type changes width. |
| `OPENTS_LINUX_GLES` | Builds bgfx for OpenGL ES 3.1 and makes it the automatic renderer. |

## Known gaps

- With a game size larger than 640x480, the menus keep their original size and stay in the middle of the frame. Movies grow to fit the frame when the launcher sets the size.
- Text that the engine draws with Windows GDI fonts (for example the pause label) is not drawn.
- The single-instance check, the file version query and window-level mouse capture do nothing on Linux.
- A multiplayer match between Linux ARM and Windows has not been tried and may go out of sync because of floating-point differences. Single player is not affected by this.
- Saves written by a Linux build are expected to match Windows layouts but have not been compared.
- A tile file that is cut short, for example by an incomplete copy, is now reported in the log as `Tile file ... could not be read completely` and no longer crashes the game. One crash after raising the in-game game speed was reported; the cause was not found.

## Licence and attribution

OpenTS is licensed under GPL-3.0-or-later with additional terms for material derived from Electronic Arts source; see [LICENSE.md](../../LICENSE.md). The Linux changes in this fork use the same licence. This project is not affiliated with or endorsed by Electronic Arts.
