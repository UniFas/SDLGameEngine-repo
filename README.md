# SDLGameEngine and Xenon 2000 Shooter

This repository contains a small C++20 2D game engine and a playable Xenon 2000: Project PCF style vertical shooter. It is the shared project for Advanced Game Programming Topics (engine/toolchain architecture) and Computer Graphics (OpenGL rendering).

## Prerequisites

For the supported Windows build, install:

- Windows 10 or later
- Visual Studio 2022 with **Desktop development with C++**
- Git
- CMake 3.25 or newer
- vcpkg (manifest mode is configured by `vcpkg.json`)

Install a dedicated vcpkg checkout once from PowerShell, following the course toolchain reference:

```powershell
cd C:\
git clone https://github.com/microsoft/vcpkg.git
.\vcpkg\bootstrap-vcpkg.bat
setx VCPKG_ROOT "C:\vcpkg"
```

Close and reopen the terminal after `setx`. Keep using this one vcpkg installation; Visual Studio may also have a bundled copy. The first CMake configure is slow because vcpkg builds the pinned dependencies from source.

## Build and run

Clone this repository and configure/build the Debug version:

```powershell
git clone https://github.com/UniFas/SDLGameEngine-repo.git
cd SDLGameEngine-repo
cmake --preset default
cmake --build --preset debug
```

Run the game from any working directory:

```powershell
.\build\Shooter\Debug\Shooter.exe
```

The engine resolves assets relative to the executable. The window opens at a 640×480 logical resolution and keeps that aspect ratio when resized. Close the window or press Escape to exit.

To build the optimized configuration:

```powershell
cmake --build --preset release
```

In Visual Studio, use **File → Open → Folder** and choose the cloned repository. CMake reads the presets and makes Shooter the startup target.

## Controls

- Move: arrow keys or **WASD**
- Fire: hold **Space**; missiles repeat on a cooldown
- Gamepad movement: left stick or D-pad
- Gamepad fire: **South** face button (A on Xbox, X on PlayStation)
- Exit: Escape or close the window

## Project structure and architecture

- `SDLGameEngine/include/engine/` contains the public, platform-neutral engine interfaces.
- `SDLGameEngine/src/` contains SDL3, OpenGL/GLAD, Box2D, and GLM implementation details. The engine is a static library and links those dependencies privately.
- `SDLGameEngine/shaders/` contains GLSL shaders copied beside the game after a successful build.
- `Shooter/` is the only game target. It owns gameplay actors and copies the full `assets/` directory beside the executable.
- `.github/workflows/build.yml` builds Windows Release and performs an optional Ubuntu/GCC portability build.

The architecture rule is enforced by CMake: Shooter links only to `SDLGameEngine` and cannot include SDL, OpenGL, GLAD, Box2D, or GLM headers. Only `SDLGameEngine/include/engine/` is public. The engine owns `main()` in `SDLGameEngine/src/EntryPoint.cpp`; a game provides a `Game` subclass and `create_game()` factory instead of its own entry point.

## AddressSanitizer and memory checks

Use the ASan preset for testing only; do not submit or benchmark the ASan build:

```powershell
cmake --preset asan
cmake --build --preset asan
.\build-asan\Shooter\Debug\Shooter.exe
```

MSVC's `clang_rt.asan_dynamic-x86_64.dll` is copied beside `Shooter.exe` automatically for this preset. For a command-line run that exits cleanly after 60 seconds, allowing sanitizer diagnostics at shutdown:

```powershell
.\build-asan\Shooter\Debug\Shooter.exe --smoke-seconds 60
```

The normal MSVC Debug build enables the CRT debug heap leak report at process exit. AddressSanitizer and the CRT heap report complement each other; neither checks GPU/driver allocations made inside external libraries.

## Decisions

- Shooter is the only game. The Platformer shown in the course material is not part of this project.
- The logical render size is 640×480 to match `galaxy2.bmp`.
- The slow far parallax layer uses `galaxy2.bmp` with mirrored repeat because its top and bottom edges do not tile exactly. The faster star layer is composed from the GDust, MDust, and SDust BMPs in CPU memory at startup using a fixed seed; it uses alpha transparency and a seamless repeat tile. No generated star image is stored in the repository.
- Only the confirmed gameplay sprite layouts are used; other BMPs remain unused and their layouts are not assumed. The post-build step still copies the complete assets folder.
- `Thumbs.db` is ignored by Git.
- SDL3 comes from the pinned vcpkg baseline without an extra minimum-version requirement. The configured baseline resolved SDL3 3.4.18 in the development build.
- Box2D 3.2 uses post-step sensor event arrays for projectile and ship overlap handling. Gameplay bodies are kinematic to avoid collision response.
- There is no score, menu, or game-over state. The ship has three health points and respawns after a delay.

## Troubleshooting

- **`VCPKG_ROOT` or the toolchain file is missing:** verify it points to the vcpkg checkout, then open a new terminal after using `setx`.
- **The manifest baseline is not a valid commit:** update the vcpkg checkout, then retry:

  ```powershell
  git -C "$env:VCPKG_ROOT" pull
  ```

- **Dependencies are built twice:** more than one vcpkg installation may be in use. Choose one and point `VCPKG_ROOT` to it consistently.
- **A dependency cannot be found:** run CMake from the repository root and confirm `vcpkg.json` is present; do not install another copy of SDL or Box2D globally.
- **The executable cannot find assets or shaders:** run the executable from its output folder or rebuild so the post-build copy steps populate `assets/` and `shaders/` beside it.
- **The configure fails before reading the project:** CMake Presets version 6 requires CMake 3.25 or newer. Also confirm the Visual Studio C++ workload is installed.
