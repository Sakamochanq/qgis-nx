# Repository Guidelines

## Project Structure & Module Organization

This is a Nintendo Switch homebrew application written in C++ with libnx and Plutonium. `source/main.cpp` initializes the renderer. Application code, screens, controls, tabs, and map rendering live directly in `source/app/`; project persistence and device/network integrations live directly in `source/services/`. All project headers live directly in `include/`. Runtime assets bundled into the NRO belong in `romfs/`; the Homebrew Menu icon belongs in `assets/`. Plutonium is vendored under `lib/Plutonium/`. There is no test directory currently.

## Build, Test, and Development Commands

- `make` builds `qgis-nx/qgis-nx.nro` and packages `romfs/`. Requires devkitPro, devkitA64, libnx, Plutonium, and the Switch SDL2 dependencies configured by the Makefile.
- `make clean` removes generated build files and NRO/ELF outputs; run `make` afterward to rebuild.

No automated test framework is configured. For UI changes, build with `make`, copy `qgis-nx.nro` to the Switch SD card (for example, `sdmc:/switch/qgis-nx/`), and verify controller input, layout, and asset loading on hardware.

## Coding Style & Naming Conventions

Use C++17 and four spaces for indentation. Name classes in `PascalCase`; match implementation and header basenames. Put app-facing implementations directly in `source/app/`, services in `source/services/`, and headers directly in `include/`; include project headers by filename, such as `#include <MapCanvas.hpp>`. Follow the existing Plutonium API style. Store referenced runtime assets in `romfs/` and use `romfs:/filename` paths.

## Testing Guidelines

There are no unit tests or coverage requirements at this time. Every change should at least compile with `make`. Changes to rendering, input, or RomFS assets should also be checked on a Nintendo Switch because desktop builds do not verify the target display or controller behavior.

## Commit & Pull Request Guidelines

Recent commits use short imperative summaries with prefixes such as `feat:`, `fix:`, and `docs:`; Japanese summaries are also present. Keep commits focused and explain the user-visible effect. Pull requests should describe the change, include build results, link related GitHub issues, and provide Switch screenshots or a short recording for UI changes.
