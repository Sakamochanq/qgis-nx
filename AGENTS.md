# Repository Guidelines

## Project Structure & Module Organization

This is a Nintendo Switch homebrew application written in C++ with libnx and Plutonium. `source/main.cpp` initializes the renderer and starts the application. Keep feature logic out of `main.cpp`: place screen and application classes in `gui/`, with matching `.hpp` and `.cpp` files (for example, `gui/SplashScreen.hpp` and `gui/SplashScreen.cpp`). Runtime files bundled into the NRO belong in `romfs/`; the Homebrew Menu icon belongs in `assets/`. Plutonium is vendored under `lib/Plutonium/`. There is no test directory currently.

## Build, Test, and Development Commands

- `make` builds `qgis-nx.nro` and packages `romfs/`. Requires devkitPro, devkitA64, libnx, Plutonium, and the Switch SDL2 dependencies configured by the Makefile.
- `make clean` removes generated build files and NRO/ELF outputs; run `make` afterward to rebuild.

No automated test framework is configured. For UI changes, build with `make`, copy `qgis-nx.nro` to the Switch SD card (for example, `sdmc:/switch/qgis-nx/`), and verify controller input, layout, and asset loading on hardware.

## Coding Style & Naming Conventions

Use C++17 and four spaces for indentation. Name classes in `PascalCase`; match class filenames, as in `HomeScreen.hpp` / `HomeScreen.cpp`. Keep declarations in headers and implementation in source files. Follow the existing Plutonium API style for methods and callbacks. Add new GUI source files under `gui/`, which is already included in the Makefile's source list. Store referenced runtime assets in `romfs/` and use `romfs:/filename` paths.

## Testing Guidelines

There are no unit tests or coverage requirements at this time. Every change should at least compile with `make`. Changes to rendering, input, or RomFS assets should also be checked on a Nintendo Switch because desktop builds do not verify the target display or controller behavior.

## Commit & Pull Request Guidelines

Recent commits use short imperative summaries with prefixes such as `feat:`, `fix:`, and `docs:`; Japanese summaries are also present. Keep commits focused and explain the user-visible effect. Pull requests should describe the change, include build results, link related GitHub issues, and provide Switch screenshots or a short recording for UI changes.
