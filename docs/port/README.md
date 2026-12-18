# OpenTS for Linux handhelds (R36S and similar) / OpenTS для Linux-консолей

**English** · [Русский](README.ru.md) · [Roadmap / План](ROADMAP.md) · [Guide for LLM agents / Руководство для LLM](LLM-GUIDE.md) · [PortMaster](PORTMASTER.md)

This fork ports [OpenTS](https://github.com/OpenTS-Developers/OpenTS), the open source engine for *Command & Conquer: Tiberian Sun*, to Linux on ARM handhelds such as the R36S, and packages it for [PortMaster](https://portmaster.games/). It is an independent experiment. Upstream supports only Windows with Visual Studio 2022; see [docs/BUILDING.md](../BUILDING.md).

## Status

| Item | State |
| --- | --- |
| Build on Linux x86_64 (clang) | Compiles and links. |
| Start on Linux x86_64 | Starts, opens a window, then stops at graphics start-up where the test machine had no GPU. |
| Play with the original game files | Not tested. |
| Build for aarch64 with OpenGL ES | Configured in CI; not yet run. |
| Run on a handheld | Not tested. |
| PortMaster package | Skeleton only (`port/portmaster/`). |
| Button-mapping launcher | Planned. |

The status table is the only place that claims what works. Update it when a claim is tested, and say how it was tested.

## What you need

- A copy of *Tiberian Sun* (the `.mix` files from the Steam or EA App release of *Command & Conquer The Ultimate Collection*). The project does not include or distribute game files.
- A handheld running a Linux firmware that PortMaster supports. The target firmwares are dArkOS and ROCKNIX on RK3326 devices such as the R36S.

## Build

Requirements: clang 16 or newer, CMake 3.23 or newer, Ninja, Python 3, a C++ standard library with `std::format` and chrono formatting (libstdc++ 13 or newer), and the development packages for libdrm, gbm, EGL, GLES, udev and xkbcommon (plus Wayland, X11 and ALSA on a desktop).

```bash
git clone --recurse-submodules https://github.com/arslanov-studio/opents
cd opents && git checkout port/linux-aarch64

# Desktop check (x86_64, desktop OpenGL):
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
      -DCMAKE_BUILD_TYPE=Release -DOPENTS_EXPERIMENTAL_LINUX=ON
cmake --build build --target OpenTS

# Handheld flavour (OpenGL ES, no X11):
cmake -S . -B build-gles -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
      -DCMAKE_BUILD_TYPE=Release -DOPENTS_EXPERIMENTAL_LINUX=ON -DOPENTS_LINUX_GLES=ON -DSDL_X11=OFF
cmake --build build-gles --target OpenTS
```

The executable is `build/bin/Game`; the `ui` folder beside it must travel with it. Run it with `-DATADIR=/path/to/tiberian-sun-files`.

The GitHub Actions workflow `.github/workflows/linux.yml` builds the aarch64 package on every push to a `port/**` branch and uploads it as an artifact.

## How the port works

| Piece | Purpose |
| --- | --- |
| `code/platform/linux/` | Headers that stand in for `windows.h` and the other Win32 headers. Types keep their Win32 widths. |
| `code/win32_compat.cpp` | POSIX versions of the Win32 calls the engine uses: files, directory search, time, and a memory-backed copy of the GDI bitmap calls that the software frame buffer needs. |
| `tools/port/long_to_int.py` | Rewrites `long` as `int`. Windows gives `long` 32 bits and Linux gives it 64, and saves and network packets store those widths. |
| `tools/port/gen_language_table.py` | Builds the interface string table from `language.rc`, so Linux needs no `Language.dll`. |
| `OPENTS_EXPERIMENTAL_LINUX` | CMake switch for the Linux build. Windows builds keep their settings. The `long` rewrite touches Windows sources too, but `long` and `int` are both 32 bits there, so no type changes width. |
| `OPENTS_LINUX_GLES` | Builds bgfx for OpenGL ES 3.1 and makes it the automatic renderer. |

## Known gaps

- Text that the engine draws with Windows GDI fonts (for example the pause label) is not drawn.
- Window-level mouse-capture cancellation, the single-instance check and the file version query do nothing on Linux.
- A multiplayer match between Linux ARM and Windows has not been tried and may go out of sync because of floating-point differences. Single player is not affected by this.
- Saves written by a Linux build are expected to match Windows layouts but have not been compared.

## Licence and attribution

OpenTS is licensed under GPL-3.0-or-later with additional terms for material derived from Electronic Arts source; see [LICENSE.md](../../LICENSE.md). The Linux changes in this fork use the same licence. This project is not affiliated with or endorsed by Electronic Arts.
